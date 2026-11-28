#include "Circuit303.h"

#include <cmath>
#include <algorithm>

namespace
{
    constexpr double kCondEps   = 1.0e-12; // junction counted as conducting below this
    constexpr double kResTol    = 1.0e-10; // residual tolerance (amps)
    constexpr double kStepTol   = 1.0e-7;  // Newton convergence (volts)
    constexpr int    kMaxNewton = 16;
    constexpr double kExpClamp  = 40.0;
    constexpr double kMaxStep   = 0.05;   // volts per Newton update
    constexpr double kNodeClamp = 2.0;
    constexpr double kRin       = 1000.0; // ladder input series resistor
    constexpr double kInScale   = 0.02;   // front divider ahead of the ladder
    constexpr double kOutGain   = 210.0;  // ladder make-up (passband ~ unity at high cutoff)
    constexpr double kFcCal     = 2.30;   // four poles: -3 dB point ~ 0.435 * pole

    inline double safeExp (double x, int& clamps)
    {
        if (x > kExpClamp)  { clamps++; return std::exp (kExpClamp); }
        if (x < -kExpClamp) { clamps++; return std::exp (-kExpClamp); }
        return std::exp (x);
    }
}

void DiodeLadder303::prepare (double sampleRate)
{
    sr = sampleRate;
    kHpCoeff = 1.0 - 2.0 * 3.14159265358979323846 * 8.0 / sr;
    reset();
}

void DiodeLadder303::reset()
{
    v.fill (0.0);
    vPrev.fill (0.0);
    junctionV.fill (0.0);
    capI.fill (0.0);
    capRh.fill (0.0);
    dcX1 = 0.0;
    dcY1 = 0.0;
    luValid = false;
    linearMode = false;
    haveLastG = false;
    lastG.fill (0.0);
}

void DiodeLadder303::setCutoffHz (float hz)
{
    hz = std::clamp (hz, 20.0f, (float) (sr * 0.35));
    // rd = Vt / If  and  pole = 1 / (2 pi rd C)  =>  If = 2 pi fc Vt C
    const double c = caps[0];
    If = (float) (kFcCal * 2.0 * 3.14159265358979323846 * hz * Vt * c);
    If = std::clamp (If, 1.0e-9f, 2.0e-3f);
}

void DiodeLadder303::setResonance (float r01)
{
    r01 = std::clamp (r01, 0.0f, 1.0f);
    // the 303 takes the last stage through a coupling cap into an inverting
    // stage and drives the first base through R109; both the injection
    // conductance and the amp gain climb with the resonance pot
    fbMix = 0.03f + 0.62f * r01 * r01;
    fbAmp = 1.0f + 1.35f * r01;
    fbGain = r01 * 18.0f;
}

void DiodeLadder303::setDrive (float drive)
{
    driveScale = std::clamp (drive, 0.0f, 8.0f);
}

void DiodeLadder303::setFeedbackTransconductance (double g)
{
    fbScale = g;
}

void DiodeLadder303::buildLinear (double h)
{
    linA = {};
    for (int k = 0; k < NumNodes; ++k)
    {
        capG[(size_t) k] = 2.0 * caps[(size_t) k] / h; // trapezoidal companion
        linA[(size_t) k][(size_t) k] += capG[(size_t) k];
    }
}

bool DiodeLadder303::factorise()
{
    lu = a;
    for (int i = 0; i < Dim; ++i) piv[(size_t) i] = i;

    for (int col = 0; col < Dim; ++col)
    {
        int best = col;
        double bv = std::fabs (lu[(size_t) col][(size_t) col]);
        for (int r = col + 1; r < Dim; ++r)
        {
            const double av = std::fabs (lu[(size_t) r][(size_t) col]);
            if (av > bv) { bv = av; best = r; }
        }
        if (bv < 1.0e-18)
            return false;

        if (best != col)
        {
            std::swap (lu[(size_t) best], lu[(size_t) col]);
            std::swap (piv[(size_t) best], piv[(size_t) col]);
        }

        const double d = lu[(size_t) col][(size_t) col];
        for (int r = col + 1; r < Dim; ++r)
        {
            const double f = lu[(size_t) r][(size_t) col] / d;
            lu[(size_t) r][(size_t) col] = f;
            if (f == 0.0) continue;
            for (int c2 = col + 1; c2 < Dim; ++c2)
                lu[(size_t) r][(size_t) c2] -= f * lu[(size_t) col][(size_t) c2];
        }
    }
    stats.refactors++;
    luValid = true;
    return true;
}

void DiodeLadder303::solve (Vec& out, const Vec& r) const
{
    Vec y {};
    for (int i = 0; i < Dim; ++i) y[(size_t) i] = r[(size_t) piv[(size_t) i]];
    for (int i = 0; i < Dim; ++i)
    {
        double s = y[(size_t) i];
        for (int j = 0; j < i; ++j)
            s -= lu[(size_t) i][(size_t) j] * y[(size_t) j];
        y[(size_t) i] = s;
    }
    for (int i = Dim - 1; i >= 0; --i)
    {
        double s = y[(size_t) i];
        for (int j = i + 1; j < Dim; ++j)
            s -= lu[(size_t) i][(size_t) j] * out[(size_t) j];
        out[(size_t) i] = s / lu[(size_t) i][(size_t) i];
    }
}

void DiodeLadder303::stampJunctions (Mat& am, Vec& r, bool useGuess)
{
    for (int k = 0; k < NumNodes; ++k)
    {
        const double vd = useGuess ? junctionV[(size_t) k] : (v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0));
        const double g0 = (double) If / Vt;
        const double id  = forceLinear ? g0 * vd : (double) If * safeExp (vd / Vt, stats.expClamps);
        const double g   = forceLinear ? g0 : id / Vt;
        const double ieq = forceLinear ? 0.0 : id - g * vd;

        am[(size_t) k][(size_t) k] += g;
        if (k + 1 < NumNodes)
        {
            am[(size_t) k][(size_t) k + 1] -= g;
            am[(size_t) k + 1][(size_t) k] -= g;
            am[(size_t) k + 1][(size_t) k + 1] += g;
        }
        r[(size_t) k] -= ieq;
        if (k + 1 < NumNodes)
            r[(size_t) k + 1] += ieq;
    }
}

bool DiodeLadder303::allJunctionsOff()
{
    for (int k = 0; k < NumNodes; ++k)
    {
        const double vd = v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0);
        if ((double) If * std::exp (vd / Vt) > kCondEps)
            return false;
    }
    return true;
}

float DiodeLadder303::process (float in)
{
    const double h = 1.0 / sr;

    buildLinear (h);

    // the cached factorisation is only trustworthy while the linear matrix is
    // unchanged: any bias or resonance move invalidates it
    if (luValid && (std::fabs ((double) If - lastIf) > 1.0e-6 * (double) If
                    || std::fabs ((double) fbMix + (double) fbAmp - lastFb) > 1.0e-7))
        luValid = false;

    // resonance: sense the last stage through the coupling cap, run it through
    // the inverting stage and drive the first base through its series resistor
    const double fbSig  = fbY;
    const double gIn    = 1.0 / kRin;
    const double gFb    = gIn * (double) fbMix;
    const double vFb    = -(double) fbAmp * fbSig;

    Vec linRhs = capRh;

    // DC bias: one standing current into the top of the ladder sets every
    // junction at vd = 0, so the exponential stays centred and the stage
    // resistance is exactly Vt / If.
    linRhs[0] += (double) If;

    // input: VCO through the ladder's series resistor, summed with the
    // resonance return at the same node
    linA[0][0] += gIn + gFb;
    linRhs[0] += (double) in * driveScale * kInScale * gIn + gFb * vFb;

    // ---- cached-Jacobian path: one back substitution, then a residual test
    bool needNewton = true;
    if (luValid && !forceLinear)
    {
        solve (v, linRhs);

        double scale = (double) If;
        double res = 0.0;
        for (int k = 0; k < NumNodes; ++k)
        {
            const double vd = v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0);
            const double id  = (double) If * safeExp (vd / Vt, stats.expClamps);
            const double g   = id / Vt;
            const double ieq = id - g * vd;
            const double ic  = capG[(size_t) k] * v[(size_t) k] - capRh[(size_t) k];

            double row = ic + g * vd + ieq;
            if (k == 0)
            {
                row += (gIn + gFb) * v[0] - (double) in * driveScale * kInScale * gIn - gFb * vFb;
                row -= (double) If;
            }
            scale = std::max (scale, std::fabs (ic));
            res = std::max (res, std::fabs (row));
        }

        // a junction well inside the linear band around the bias point does
        // not justify a full Newton pass
        bool nearLinear = true;
        for (int k = 0; k < NumNodes; ++k)
        {
            const double vd = v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0);
            if (std::fabs (vd) > 0.5 * Vt) { nearLinear = false; break; }
        }

        if (res < kResTol * scale || nearLinear)
            needNewton = false;
    }

    if (needNewton || forceLinear)
    {
        a = linA;
        rhs = linRhs;
        stampJunctions (a, rhs, true);
        if (!factorise())
            return 0.0f;

        Vec nv {};
        solve (nv, rhs);
        for (int k = 0; k < NumNodes; ++k)
            nv[(size_t) k] = std::clamp (nv[(size_t) k], -kNodeClamp, kNodeClamp);

        double step = 0.0;
        for (int k = 0; k < NumNodes; ++k)
            step = std::max (step, std::fabs (nv[(size_t) k] - v[(size_t) k]));
        v = nv;

        if (!forceLinear && step >= kStepTol)
        {
            stats.newtonIterations++;
            for (int k = 0; k < NumNodes; ++k)
                junctionV[(size_t) k] = v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0);

            for (int iter = 1; iter < kMaxNewton; ++iter)
            {
                a = linA;
                rhs = linRhs;
                stampJunctions (a, rhs, true);
                if (!factorise())
                    break;

                Vec n2 {};
                solve (n2, rhs);

                double st = 0.0;
                for (int k = 0; k < NumNodes; ++k)
                {
                    n2[(size_t) k] = std::clamp (n2[(size_t) k], -kNodeClamp, kNodeClamp);
                    st = std::max (st, std::fabs (n2[(size_t) k] - v[(size_t) k]));
                }

                if (st > kMaxStep)
                {
                    const double s = kMaxStep / st;
                    for (int k = 0; k < NumNodes; ++k)
                        v[(size_t) k] += (n2[(size_t) k] - v[(size_t) k]) * s;
                }
                else
                {
                    v = n2;
                }

                for (int k = 0; k < NumNodes; ++k)
                    junctionV[(size_t) k] = v[(size_t) k] - (k + 1 < NumNodes ? v[(size_t) k + 1] : 0.0);
                stats.maxNewtonStep = std::max (stats.maxNewtonStep, (float) st);

                if (st < kStepTol)
                    break;
            }
        }
        else
        {
            stats.linearSolves++;
        }
    }
    else
    {
        stats.linearSolves++;
    }

    linearMode = allJunctionsOff();

    for (int k = 0; k < NumNodes; ++k)
    {
        capI[(size_t) k] = capG[(size_t) k] * (v[(size_t) k] - vPrev[(size_t) k]) - capI[(size_t) k];
        capRh[(size_t) k] = capG[(size_t) k] * v[(size_t) k] + capI[(size_t) k];
        vPrev[(size_t) k] = v[(size_t) k];
    }

    // output coupling (C21/R121): blocks the ladder's standing offset
    const double raw = v[3] * kOutGain;
    const double out = raw - dcX1 + kHpCoeff * dcY1;
    dcX1 = raw;
    dcY1 = out;

    // resonance send is taken at the (unscaled) last stage voltage
    const double send = v[3];
    fbY = send - fbX1 + kHpCoeff * fbY;
    fbX1 = send;
    lastIf = If;
    lastFb = (double) fbMix + (double) fbAmp;
    return (float) out;
}





