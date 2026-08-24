# Gatekeeper

<p>
  <img src="plugins/Gatekeeper/modgui/screenshot-gatekeeper.png" width="180"
       alt="Gatekeeper, gate mode — the button opens the gate">
  <img src="plugins/Gatekeeper/modgui/screenshot-gatekeeper-invert.png" width="180"
       alt="Gatekeeper, kill-switch mode — INVERT engaged, the button mutes">
</p>

**A gate you drive yourself, for [MOD Desktop](https://mod.audio/desktop/),
[MOD Dwarf](https://mod.audio/dwarf/), and any VST3 / CLAP / LV2 host.** Closed by
default: nothing gets through. Press the button — or a footswitch you've assigned to
it — and the signal passes at unity, untouched. Press again and it's silent. Built with
the [DISTRHO Plugin Framework (DPF)](https://github.com/DISTRHO/DPF) as a mono-in /
mono-out plugin in **LV2, VST3, and CLAP** formats.

**INVERT** reverses what the switch means, so the same pedal is either kind of
footswitch — and the button relabels itself so you always know what a press will do:

| Invert | At rest | While engaged | Button reads | You get |
|---|---|---|---|---|
| off (default) | silent | passes | OPEN | a gate — press to let sound out |
| on | passes | silent | MUTE | a kill switch — press to cut the sound |

Both switches latch (press on, press off), and every flip fades over 5 ms so nothing
ever clicks. Open, the output is exactly the input — no tone shaping, no level change,
no latency.

The fade time itself is adjustable — **0.1 ms to 1 s**, log scale — through a `fade`
port that has no widget on the pedal face: it lives in the host's generic view (MOD's
cogwheel settings, or the parameter list in a DAW), since it's a setup choice rather
than something to hunt for with a foot. Wind it up and the gate becomes a swell.

**[Install](#install) · [Manual (PDF)](docs/manual/gatekeeper-manual.pdf) · [Releases](../../releases/latest) · [Building & contributing](DEVELOPERS.md)**

## Install

Every release ships ready-to-run bundles. Grab the latest for your platform from the
**[Releases page](../../releases/latest)** and follow the matching steps below.

> Replace `X.Y.Z` below with the version you downloaded. The plugin always appears
> under brand **Stefan** as **Gatekeeper**.

### MOD Desktop (Linux)

```bash
tar xf gatekeeper-vX.Y.Z-linux-x86_64.tar.gz
cp -r gatekeeper.lv2 ~/"Documents/MOD Desktop/lv2/"
```

Restart MOD Desktop and the plugin shows up in the plugin store.

### MOD Dwarf (hardware)

```bash
tar xf gatekeeper-vX.Y.Z-dwarf-aarch64.tar.gz
scp -O -r gatekeeper.lv2 root@192.168.51.1:/root/.lv2/
ssh root@192.168.51.1 'systemctl restart jack2 mod-ui'
```

The plugin then appears in the Dwarf's plugin store. Assign the **Open** control to a
hardware footswitch: it latches, so one press opens and the next one closes.

### Desktop DAWs — VST3 / CLAP (Linux · Windows · macOS)

Download the VST3 + CLAP build for your OS from the Releases page and put the plugin
in your system plugin folder:

| OS | Get / install |
|---|---|
| **Linux** | unpack the VST3 + CLAP archives into `~/.vst3/` and `~/.clap/` |
| **Windows** | unpack into `%COMMONPROGRAMFILES%\VST3\` and `…\CLAP\` |
| **macOS** | run the **unsigned** `.pkg` installer (right-click → Open past Gatekeeper) |

Rescan plugins in your DAW afterwards.

## Build from source

```bash
git clone --recurse-submodules https://github.com/stefdoerr/gatekeeper.git
cd gatekeeper
make          # bin/gatekeeper.{lv2,vst3,clap}
make test     # DSP regression tests under AddressSanitizer
./install.sh  # install the LV2 into MOD Desktop's plugin dir
```

Cross-compiling for the Dwarf, publishing to Patchstorage, and the release flow live in
**[DEVELOPERS.md](DEVELOPERS.md)**; the build-system gotchas and modgui patterns are in
**[INSTRUCTIONS.md](INSTRUCTIONS.md)**.

The pedal graphics are generated, not drawn: `plugins/Gatekeeper/modgui/render_screenshot.py`
renders the real modgui HTML/CSS in headless Chrome at 4x and writes both screenshots
plus the thumbnail. Re-run it after any change to the pedal face.

## Manual

A beginner-friendly **PDF manual** covers both modes, the hidden Fade setting, and
installing on either platform — no developer knowledge needed.
**[Read the manual](docs/manual/gatekeeper-manual.pdf).** On a MOD device it is the
*documentation* button in the plugin's info dialog.

## Acknowledgements

- [DISTRHO Plugin Framework (DPF)](https://github.com/DISTRHO/DPF) — the LV2/VST/CLAP framework.
- [MOD Audio](https://mod.audio) — the Dwarf, MOD Desktop, mod-plugin-builder, and the modgui design.
- Built from [mod-plugin-template](https://github.com/stefdoerr/mod-plugin-template).

## License

Plugin code is ISC-licensed. DPF is ISC-licensed (see [`dpf/LICENSE`](dpf/LICENSE)).
