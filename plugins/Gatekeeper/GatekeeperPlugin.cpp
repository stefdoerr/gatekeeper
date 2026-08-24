/*
 * Gatekeeper — a latching pass-through gate. Mono in, mono out.
 *
 * Two boolean ports: the switch ("open") and what the switch means ("invert").
 * With invert off — the default — the gate is shut and pressing the switch
 * passes the input through at unity. With invert on, the gate is open at rest
 * and pressing the switch mutes: a kill switch. The only DSP is a short fade
 * on the gain so neither transition clicks — 5 ms by default, adjustable via a
 * third port that deliberately has no widget on the pedal face (it is a setup
 * detail, not something to hunt for with a foot mid-song), so it appears only
 * in the host's generic view: MOD's cogwheel settings dialog.
 */

#include "DistrhoPlugin.hpp"

#include <cmath>

START_NAMESPACE_DISTRHO

// Gate fade time, in milliseconds. The 5 ms default is long enough to kill the
// click of a hard cut and short enough to still feel instant under the foot.
// Linear ramp, so these are real settling times (a one-pole with the same
// constant takes ~3x longer). The floor is a few samples rather than zero, and
// the ceiling is long enough for the gate to work as a slow swell.
static constexpr float kFadeMinMs = 0.1f;
static constexpr float kFadeMaxMs = 1000.0f;
static constexpr float kFadeDefMs = 5.0f;

class GatekeeperPlugin : public Plugin
{
public:
    enum ParamIndex {
        kParamOpen = 0,
        kParamInvert,
        kParamFade,
        kNumParams
    };

    GatekeeperPlugin()
        : Plugin(kNumParams, 0, 0)
    {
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
               "Flip Invert and it works the other way round — open at rest, "
               "muted while pressed, i.e. a kill switch. Mono in/out.";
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
            // lv2:shortName is what MOD puts on a hardware footswitch when you
            // address this port (mod-ui pre-fills the addressing label from it,
            // and the cogwheel settings title the control with it). "Gate"
            // rather than "Open" because Invert flips which press opens: the
            // label is baked in at scan time and can't follow the mode. Capped
            // at 16 chars by mod-ui, which truncates without an ellipsis.
            parameter.shortName  = "Gate";
            parameter.symbol     = "open";
            parameter.ranges.min = 0.0f;
            parameter.ranges.max = 1.0f;
            parameter.ranges.def = 0.0f;
            break;
        case kParamInvert:
            // What the switch means. Off: pressed = pass (a gate). On: pressed
            // = mute, so the plugin passes audio at rest (a kill switch).
            // Latching like Open, and just as automatable — but it is a setup
            // choice, not a performance control.
            parameter.hints      = kParameterIsAutomatable | kParameterIsBoolean | kParameterIsInteger;
            parameter.name       = "Invert";
            parameter.symbol     = "invert";
            parameter.ranges.min = 0.0f;
            parameter.ranges.max = 1.0f;
            parameter.ranges.def = 0.0f;
            break;
        case kParamFade:
            // How long the gate takes to open or close. Not listed in
            // modgui.ttl's modgui:port, so it gets no widget on the pedal face
            // and shows up only in the generic host view (MOD's cogwheel
            // settings, a VST3/CLAP parameter list). Logarithmic: the musically
            // interesting end is the first few milliseconds.
            parameter.hints      = kParameterIsAutomatable | kParameterIsLogarithmic;
            parameter.name       = "Fade";
            parameter.symbol     = "fade";
            parameter.unit       = "ms";
            parameter.ranges.min = kFadeMinMs;
            parameter.ranges.max = kFadeMaxMs;
            parameter.ranges.def = kFadeDefMs;
            break;
        }
    }

    // ---------------- State access ----------------

    float getParameterValue(uint32_t index) const override
    {
        switch (index)
        {
        case kParamOpen:   return fOpen;
        case kParamInvert: return fInvert;
        case kParamFade:   return fFadeMs;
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
        case kParamInvert:
            fInvert = value > 0.5f ? 1.0f : 0.0f;
            break;
        case kParamFade:
            if (value < kFadeMinMs) value = kFadeMinMs;
            if (value > kFadeMaxMs) value = kFadeMaxMs;
            fFadeMs = value;
            break;
        }
    }

    // ---------------- Lifecycle ----------------

    void activate() override
    {
        // Start at the gate's current position rather than fading in from
        // silence, so a pedalboard loaded with the gate open plays at once.
        fGain = gateTarget();
    }

    // ---------------- DSP ----------------

    void run(const float** inputs, float** outputs, uint32_t frames) override
    {
        const float* const in  = inputs[0];
        /* */ float* const out = outputs[0];

        const float target = gateTarget();
        // Recomputed per block rather than cached on parameter / sample-rate
        // changes: one division per block is cheaper than the bookkeeping.
        const float step   = 1.0f / (fFadeMs * 0.001f * static_cast<float>(getSampleRate()));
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
    // The gate is open when exactly one of the two switches is on: Invert
    // swaps which position of Open passes audio.
    float gateTarget() const
    {
        return (fOpen > 0.5f) != (fInvert > 0.5f) ? 1.0f : 0.0f;
    }

    float fOpen   = 0.0f;          // switch position from the host (0 or 1)
    float fInvert = 0.0f;          // what the switch means (0 or 1)
    float fGain   = 0.0f;          // ramped gain actually applied
    float fFadeMs = kFadeDefMs;    // fade time in ms

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GatekeeperPlugin)
};

// ---------------------------------------------------------------------------

Plugin* createPlugin()
{
    return new GatekeeperPlugin();
}

END_NAMESPACE_DISTRHO
