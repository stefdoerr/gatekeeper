/*
 * Gatekeeper — a latching pass-through gate. Mono in, mono out.
 *
 * Closed by default: the output is silent. Press the button (or assign the
 * "open" port to a hardware footswitch) and the input passes through at unity.
 * Press again to close. The only DSP is a short fade on the gain so opening
 * and closing don't click.
 */

#include "DistrhoPlugin.hpp"

#include <cmath>

START_NAMESPACE_DISTRHO

// Gate fade time. 5 ms is long enough to kill the click of a hard cut and
// short enough to still feel instant under the foot. Linear ramp, so this is
// the real settling time (a one-pole with the same constant takes ~3x longer).
static constexpr float kFadeSeconds = 0.005f;

class GatekeeperPlugin : public Plugin
{
public:
    enum ParamIndex {
        kParamOpen = 0,
        kNumParams
    };

    GatekeeperPlugin()
        : Plugin(kNumParams, 0, 0)
    {
        setFadeStep(getSampleRate());
    }

protected:
    // ---------------- Information ----------------

    const char* getLabel()       const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker()       const override { return DISTRHO_PLUGIN_BRAND; }
    const char* getHomePage()    const override { return PLUGIN_HOMEPAGE; }
    const char* getLicense()     const override { return "ISC"; }
    uint32_t    getVersion()     const override
    {
        // Injected by the Makefile from the top-level VERSION file, which
        // `make release` keeps in sync with the release tag. The fallback
        // marks builds outside the Makefile as 0.0.0.
#ifdef PLUGIN_VERSION_MAJOR
        return d_version(PLUGIN_VERSION_MAJOR, PLUGIN_VERSION_MINOR, PLUGIN_VERSION_MICRO);
#else
        return d_version(0, 0, 0);
#endif
    }
    const char* getDescription() const override
    {
        return "A gate you drive by hand. Silent until you press the button, "
               "then the signal passes through untouched. Press again to close. "
               "Mono in/out.";
    }

    int64_t getUniqueId() const override
    {
        // Must match the 4-char DISTRHO_PLUGIN_UNIQUE_ID in DistrhoPluginInfo.h.
#ifdef GATEKEEPER_BETA
        return d_cconst('d', 'G', 'a', 'B');
#else
        return d_cconst('d', 'G', 'a', 't');
#endif
    }

    // ---------------- Init ----------------

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        port.groupId = kPortGroupMono;
        Plugin::initAudioPort(input, index, port);
    }

    void initParameter(uint32_t index, Parameter& parameter) override
    {
        switch (index)
        {
        case kParamOpen:
            // Latching toggle: lv2:toggled (from kParameterIsBoolean), no
            // pprops:trigger and no mod:preferMomentaryOnByDefault, so a
            // hardware footswitch flips it and holds. Default 0 = closed.
            parameter.hints      = kParameterIsAutomatable | kParameterIsBoolean | kParameterIsInteger;
            parameter.name       = "Open";
            parameter.symbol     = "open";
            parameter.ranges.min = 0.0f;
            parameter.ranges.max = 1.0f;
            parameter.ranges.def = 0.0f;
            break;
        }
    }

    // ---------------- State access ----------------

    float getParameterValue(uint32_t index) const override
    {
        switch (index)
        {
        case kParamOpen: return fOpen;
        }
        return 0.0f;
    }

    void setParameterValue(uint32_t index, float value) override
    {
        switch (index)
        {
        case kParamOpen:
            fOpen = value > 0.5f ? 1.0f : 0.0f;
            break;
        }
    }

    // ---------------- Lifecycle ----------------

    void activate() override
    {
        // Start at the gate's current position rather than fading in from
        // silence, so a pedalboard loaded with the gate open plays at once.
        fGain = fOpen;
    }

    void sampleRateChanged(double newSampleRate) override
    {
        setFadeStep(newSampleRate);
    }

    // ---------------- DSP ----------------

    void run(const float** inputs, float** outputs, uint32_t frames) override
    {
        const float* const in  = inputs[0];
        /* */ float* const out = outputs[0];

        const float target = fOpen;
        const float step   = fFadeStep;
        float gain = fGain;

        for (uint32_t f = 0; f < frames; ++f)
        {
            // Linear ramp towards 0 or 1 — the fade that hides the click.
            // It lands exactly on the target, so the gate is truly silent
            // when closed (an exponential glide only ever approaches it,
            // and the tail denormalises).
            if (gain < target)
                gain = std::fmin(target, gain + step);
            else if (gain > target)
                gain = std::fmax(target, gain - step);

            out[f] = in[f] * gain;
        }

        fGain = gain;
    }

private:
    void setFadeStep(double sampleRate)
    {
        fFadeStep = 1.0f / (kFadeSeconds * static_cast<float>(sampleRate));
    }

    float fOpen     = 0.0f;   // gate position from the host (0 or 1)
    float fGain     = 0.0f;   // ramped gain actually applied
    float fFadeStep = 0.0f;   // gain change per sample during a fade

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GatekeeperPlugin)
};

// ---------------------------------------------------------------------------

Plugin* createPlugin()
{
    return new GatekeeperPlugin();
}

END_NAMESPACE_DISTRHO
