# Gatekeeper

<p>
  <img src="docs/images/pedal.png" width="180"
       alt="Gatekeeper in gate mode: the button opens the gate">
  <img src="docs/images/pedal-invert.png" width="180"
       alt="Gatekeeper in kill-switch mode, with INVERT engaged so the button mutes">
</p>

**A gate you drive yourself, for [MOD Desktop](https://mod.audio/desktop/),
[MOD Dwarf](https://mod.audio/dwarf/), and any VST3 / CLAP / LV2 host.** Closed by
default: nothing gets through. Press the button and the signal passes at unity,
untouched; press again and it goes silent. A footswitch you've assigned to it does the
same. Built with the [DISTRHO Plugin Framework (DPF)](https://github.com/DISTRHO/DPF)
as a mono-in / mono-out plugin in **LV2, VST3, and CLAP** formats.

**INVERT** reverses what the switch means, so the same pedal works as either kind of
footswitch. The button relabels itself, so a glance tells you what a press will do:

| Invert | At rest | While engaged | Button reads | You get |
|---|---|---|---|---|
| off (default) | silent | passes | OPEN | a gate: press to let sound out |
| on | passes | silent | MUTE | a kill switch: press to cut the sound |

Both switches latch (press on, press off), and every flip fades over 5 ms so nothing
ever clicks. Open, the output is exactly the input: no tone shaping, no level change,
no latency.

The fade time is adjustable from **0.1 ms to 1 s** (log scale) through a `fade` port.
It has no widget on the pedal face, so it shows up only in the host's generic view:
MOD's cogwheel settings, or the parameter list in a DAW. You set it once instead of
hunting for it with a foot mid-song. Wind it up and the gate becomes a swell.

**[Install](#install) · [Manual (PDF)](docs/manual/gatekeeper-manual.pdf) · [Releases](../../releases/latest) · [Building & contributing](DEVELOPERS.md)**

## Install

**MOD Dwarf, Duo and Duo X: install from the browser.** Connect the unit to your computer
over USB and open the **Install on a MOD unit** link in the notes of the
**[latest release](https://github.com/stefdoerr/gatekeeper/releases/latest)**. The page installs
the build for your unit. Chrome and Edge ask to access devices on your local network: allow it.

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

### MOD Dwarf, Duo and Duo X (hardware)

Take `dwarf-aarch64`, `duox-aarch64` or `duo-armhf` for your unit:

```bash
tar xf gatekeeper-vX.Y.Z-dwarf-aarch64.tar.gz
scp -O -r gatekeeper.lv2 root@192.168.51.1:/root/.lv2/
ssh root@192.168.51.1 'systemctl restart jack2 mod-ui'
```

The plugin then appears in the Dwarf's plugin store. Assign the **Open** control to a
hardware footswitch: it latches, so one press opens and the next one closes.

### Desktop DAWs: VST3 / CLAP (Linux · Windows · macOS)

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

The pedal graphics come out of the modgui itself:
`plugins/Gatekeeper/modgui/render_screenshot.py` renders the real HTML and CSS in
headless Chrome. It writes 4x masters to `docs/images/` for the README and the manual,
and a 2x screenshot plus thumbnail into the bundle, which is what MOD shows at natural
size in its plugin info dialog. Re-run it after any change to the pedal face.

## Manual

A beginner-friendly **PDF manual** covers both modes, the hidden Fade setting, and
installing on either platform, assuming no developer knowledge.
**[Read the manual](docs/manual/gatekeeper-manual.pdf).** On a MOD device it's the
*documentation* button in the plugin's info dialog.

## Acknowledgements

- [DISTRHO Plugin Framework (DPF)](https://github.com/DISTRHO/DPF), the LV2/VST/CLAP framework it's built on.
- [MOD Audio](https://mod.audio), for the Dwarf, MOD Desktop, mod-plugin-builder, and the modgui design.
- Built from [mod-plugin-template](https://github.com/stefdoerr/mod-plugin-template).

## License

Plugin code is ISC-licensed. DPF is ISC-licensed (see [`dpf/LICENSE`](dpf/LICENSE)).
