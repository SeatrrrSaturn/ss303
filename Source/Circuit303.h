#pragma once

#include <array>
#include <cstddef>

// TB-303 style 4-pole diode ladder, solved as a real MNA system.
//
// Every ladder device is modelled as an exponential junction running at a
// standing current If, so the stage resistance is rd = Vt / If and the corner
// follows the bias current:
//     fc = If / (2 * pi * Vt * C)
//
// Solver strategy:
//   * the linear part (capacitor companions, feedback conductance) is
//     stamped once per sample-rate / parameter change,
//   * the junction conductances are stamped on top and the resulting matrix is
//     factorised only when the conductance set actually changed (Jacobian cache),
//   * full Newton runs only when at least one junction conducts (|id| above
//     the conduction floor); otherwise the cached factorisation degenerates to
//     a single back substitution on the linear system,
//   * a converged solution that did not move the junction states at all is a
//     pure linear solve and reuses the cached LU for the next sample.
class DiodeLadder303
{
public:
    struct Stats
    {
        int newtonIterations = 0;   // junction solves with Newton
        int linearSolves = 0;       // samples that used the cached LU only
        int refactors = 0;          // LU factorisations
        int expClamps = 0;          // junction argument clamps
        float maxNewtonStep = 0.0f; // largest |dv| seen this block
    };

    void prepare (double sampleRate);
    void reset();

    void setCutoffHz (float hz);
    void setResonance (float r01);
    void setDrive (float drive);
    void setFeedbackTransconductance (double g); // offline calibration hook
    void setForceLinear (bool on) { forceLinear = on; }

    float process (float in);

    const Stats& getStats() const { return stats; }
    void clearStats() { stats = {}; }

    // exposed for the offline test harness
    float stageCap (int stage) const { return caps[(size_t) stage]; }
    float biasCurrent() const { return If; }
    float feedbackGain() const { return fbGain; }
    float nodeVoltage (int n) const { return (float) v[(size_t) n]; }

private:
    enum { NumNodes = 4, Dim = NumNodes };
    using Mat = std::array<std::array<double, Dim>, Dim>;
    using Vec = std::array<double, Dim>;

    void buildLinear (double h);
    bool factorise();
    void solve (Vec& out, const Vec& rhs) const;
    void stampJunctions (Mat& a, Vec& rhs, bool useGuess);
    bool allJunctionsOff();

    double sr = 44100.0;
    double Vt = 25.85e-3;
    double kHpCoeff = 0.9988;  // output coupling high-pass
    double dcX1 = 0.0, dcY1 = 0.0;
    double fbX1 = 0.0, fbY = 0.0;   // resonance send, coupling-cap high-pass

    std::array<float, NumNodes> caps { { 15.0e-9f, 18.0e-9f, 18.0e-9f, 18.0e-9f } };
    std::array<double, NumNodes> capG {};     // 2C / h (trapezoidal)
    std::array<double, NumNodes> capI {};     // branch current history
    std::array<double, NumNodes> capRh {};    // companion right-hand side

    float If = 1.0e-6f;      // standing junction current
    float fbGain = 0.0f;     // inverting feedback gain into stage 1
    float fbMix = 0.0f;      // injection conductance as a fraction of 1/kRin
    float fbAmp = 1.0f;      // inverting stage gain
    float driveScale = 1.0f;
    double gfb = 1.0 / 4700.0; // feedback transconductance
    double fbScale = 0.35;      // offline calibration trim

    std::array<double, NumNodes> v { {} };    // node voltages (solution)
    std::array<double, NumNodes> vPrev {};
    std::array<double, NumNodes> junctionV {}; // junction voltage guess

    Mat linA {};          // linear part only
    Mat a {};             // stamped matrix
    Mat lu {};            // factors
    Vec rhs {};
    std::array<int, Dim> piv {};

    bool luValid = false;
    bool linearMode = false;
    bool forceLinear = false;
    double lastIf = 0.0, lastFb = 0.0;
    std::array<double, NumNodes> lastG { {} };
    bool haveLastG = false;

    Stats stats;
};


















