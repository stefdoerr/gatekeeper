/*
 * Gatekeeper DSP regression test — closed means silent, open means unity,
 * both transitions are a smooth fade (no hard step = no click), Invert swaps
 * which switch position passes audio, and Fade sets how long the ramp takes.
 *
 * Driven through DPF's PluginExporter, no host required. `make test` builds
 * every tests/test_*.cpp under AddressSanitizer. See "Testing the DSP" in
 * INSTRUCTIONS.md. Parameter indices are the plugin-side enum values, not
 * the LV2 port numbers.
 */

#include "src/DistrhoPluginInternal.hpp"

#include <cmath>
#include <cstdio>

USE_NAMESPACE_DISTRHO

static bool requestStub(void*, uint32_t, float) { return true; }

static int gFailures = 0;

static void expectNear(const char* what, float actual, float expected, float tol)
{
    if (std::fabs(actual - expected) > tol)
    {
        std::printf("FAIL: %s — expected %.6f, got %.6f\n", what, expected, actual);
        ++gFailures;
    }
}

static void expectTrue(const char* what, bool cond)
{
    if (! cond)
    {
        std::printf("FAIL: %s\n", what);
        ++gFailures;
    }
}

int main()
{
    d_nextBufferSize = 512;
    d_nextSampleRate = 48000.0;
    d_nextCanRequestParameterValueChanges = true;

    PluginExporter plugin(nullptr, nullptr, requestStub, nullptr);
    plugin.activate();

    const uint32_t kBlock       = 512;   // ~10.7 ms at 48 kHz, > the 5 ms fade
    const uint32_t kParamOpen   = 0;
    const uint32_t kParamInvert = 1;
    const uint32_t kParamFade   = 2;

    float inBuf[kBlock], outBuf[kBlock];
    const float* inputs[1]  = { inBuf };
    float*       outputs[1] = { outBuf };

    // DC probe: any gain change shows up directly in the output samples.
    for (uint32_t i = 0; i < kBlock; ++i)
        inBuf[i] = 1.0f;

    // Closed by default — dead silent, from the very first sample.
    plugin.run(inputs, outputs, kBlock);
    expectNear("first sample silent when closed", outBuf[0], 0.0f, 0.0f);
    expectNear("last sample silent when closed", outBuf[kBlock - 1], 0.0f, 0.0f);

    // Open: fades up and settles at unity within the block.
    plugin.setParameterValue(kParamOpen, 1.0f);
    plugin.run(inputs, outputs, kBlock);
    expectTrue("open fades in, no instant jump to unity", outBuf[0] < 0.05f);
    expectNear("open settles at exact unity", outBuf[kBlock - 1], 1.0f, 0.0f);
    bool monotonic = true;
    for (uint32_t i = 1; i < kBlock; ++i)
        if (outBuf[i] < outBuf[i - 1])
            monotonic = false;
    expectTrue("fade-in is monotonic", monotonic);

    // Still open on the next block: unity from the first sample.
    plugin.run(inputs, outputs, kBlock);
    expectNear("stays open across blocks", outBuf[0], 1.0f, 0.0f);

    // Close: fades down to silence, and snaps exactly to zero (denormal guard).
    plugin.setParameterValue(kParamOpen, 0.0f);
    plugin.run(inputs, outputs, kBlock);
    expectTrue("close fades out, no instant jump to zero", outBuf[0] > 0.9f);
    expectNear("close reaches exact silence", outBuf[kBlock - 1], 0.0f, 0.0f);

    // Booleans: any nonzero host write means open, and reads round-trip.
    plugin.setParameterValue(kParamOpen, 0.7f);
    expectNear("0.7 reads back as open", plugin.getParameterValue(kParamOpen), 1.0f, 0.0f);
    plugin.setParameterValue(kParamOpen, 0.2f);
    expectNear("0.2 reads back as closed", plugin.getParameterValue(kParamOpen), 0.0f, 0.0f);

    // Invert swaps the meaning of the switch: closed now passes, ...
    plugin.setParameterValue(kParamInvert, 1.0f);
    plugin.run(inputs, outputs, kBlock);
    expectNear("inverted + switch closed passes", outBuf[kBlock - 1], 1.0f, 0.0f);

    // ... and pressing the switch mutes (a kill switch).
    plugin.setParameterValue(kParamOpen, 1.0f);
    plugin.run(inputs, outputs, kBlock);
    expectNear("inverted + switch open mutes", outBuf[kBlock - 1], 0.0f, 0.0f);

    // Both on cancel out; back to the plain gate with the switch pressed.
    plugin.setParameterValue(kParamInvert, 0.0f);
    plugin.run(inputs, outputs, kBlock);
    expectNear("un-inverting with the switch on re-opens", outBuf[kBlock - 1], 1.0f, 0.0f);

    // Flipping Invert fades like any other gate move — no instant jump.
    plugin.setParameterValue(kParamInvert, 1.0f);
    plugin.run(inputs, outputs, kBlock);
    expectTrue("invert flip fades, no instant jump", outBuf[0] > 0.9f);
    expectNear("invert flip reaches silence", outBuf[kBlock - 1], 0.0f, 0.0f);

    // Fade time: 100 ms is 4800 samples at 48 kHz, so one 512-sample block gets
    // roughly a tenth of the way there — nowhere near settled.
    plugin.setParameterValue(kParamInvert, 0.0f);
    plugin.setParameterValue(kParamOpen, 0.0f);
    plugin.run(inputs, outputs, kBlock);            // back to silence, settled
    plugin.setParameterValue(kParamFade, 100.0f);
    plugin.setParameterValue(kParamOpen, 1.0f);
    plugin.run(inputs, outputs, kBlock);
    expectNear("100 ms fade is ~1/10 open after one block", outBuf[kBlock - 1], 512.0f / 4800.0f, 0.01f);

    // The shortest fade settles inside a block whatever the block size.
    plugin.setParameterValue(kParamFade, 0.1f);
    plugin.run(inputs, outputs, kBlock);
    expectNear("0.1 ms fade settles within a block", outBuf[kBlock - 1], 1.0f, 0.0f);

    // Out-of-range host writes clamp to the declared range (0 would divide by zero).
    plugin.setParameterValue(kParamFade, 0.0f);
    expectNear("fade clamps to its minimum", plugin.getParameterValue(kParamFade), 0.1f, 0.0f);
    plugin.setParameterValue(kParamFade, 9999.0f);
    expectNear("fade clamps to its maximum", plugin.getParameterValue(kParamFade), 1000.0f, 0.0f);

    if (gFailures != 0)
    {
        std::printf("%d failure(s)\n", gFailures);
        return 1;
    }

    std::printf("ok: gate is silent closed, unity open, inverts, and fades at the set speed\n");
    return 0;
}
