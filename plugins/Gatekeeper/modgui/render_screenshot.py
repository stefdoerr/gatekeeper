#!/usr/bin/env python3
"""
Render screenshot-gatekeeper.png via headless Chrome so it matches MOD-UI's
actual rendering of the pedal (real fonts, real CSS gradients). Ported from
the sitar repo's render_screenshot.py.

Pipeline: resolve the Mustache tokens MOD-UI fills at runtime, drop the
audio/MIDI/CV port loops (the jacks sit outside the frame and are cropped
away), then screenshot at WIDTH x HEIGHT.

Update the constants below (ICON/STYLE/OUT names, SUBSTITUTIONS to match
modgui.ttl, WIDTH/HEIGHT to the pedal size) whenever the pedal changes.

Also writes the thumbnail (a downscale of the same render) that mod-ui shows
in the plugin list.

Needs headless Google Chrome (same dependency as `make manual`) and Pillow:
    python3 render_screenshot.py
"""

import os
import re
import shutil
import subprocess
import tempfile

from PIL import Image

HERE   = os.path.dirname(os.path.abspath(__file__))
ICON   = os.path.join(HERE, "icon-gatekeeper.html")
STYLE  = os.path.join(HERE, "stylesheet-gatekeeper.css")
OUT    = os.path.join(HERE, "screenshot-gatekeeper.png")
THUMB  = os.path.join(HERE, "thumbnail-gatekeeper.png")
THUMB_WIDTH = 128         # mod-ui's plugin-list thumbnail; height follows the aspect
CHROME = os.environ.get("CHROME", "google-chrome")

# The second render documents the inverted mode (see the manual): same pedal,
# INVERT engaged and the button caption swapped, which is what script-*.js does
# at runtime. Keyed by output file -> literal substitutions on the icon HTML.
INVERT_OUT = os.path.join(HERE, "screenshot-gatekeeper-invert.png")
INVERT_STATE = {
    "gatekeeper-invert off": "gatekeeper-invert on",
    ">OPEN<": ">MUTE<",
}

WIDTH  = 140
HEIGHT = 160
# Device pixel ratio for the render. 4x keeps the same CSS layout but outputs at
# four times the resolution — crisp on HiDPI screens, in the README, and in the
# printed manual, where the pedal is reproduced far larger than 140 px.
SCALE  = 4

# Same values you put in modgui.ttl.
SUBSTITUTIONS = {
    "{{brand}}":   "Stefan",
    "{{label}}":   "Gatekeeper",
    "{{color}}":   "metal2",
    "{{{cns}}}":   "",   # cache-bust class suffix; harmless to drop
    "{{{ns}}}":    "",   # cache-bust query string; not needed for local files
    "{{instancename}}": "gatekeeper-render",
}


def render_template(html: str) -> str:
    # Drop HTML comments first: a doc comment may mention Mustache tokens (e.g.
    # the icon's "{{#effect.ports.audio.input}}" example), which the port-loop
    # regex below would otherwise match across, deleting real markup.
    html = re.sub(r"<!--.*?-->", "", html, flags=re.DOTALL)
    for k, v in SUBSTITUTIONS.items():
        html = html.replace(k, v)
    # Drop the audio/midi/cv port iteration blocks. The jacks are positioned
    # outside the pedal frame and cropped by overflow:hidden, so the screenshot
    # doesn't need them (and their Mustache loops can't render statically).
    for kind in ("audio", "midi", "cv"):
        for direction in ("input", "output"):
            html = re.sub(
                r"\{\{#effect\.ports\." + kind + r"\." + direction + r"\}\}.*?\{\{/effect\.ports\." + kind + r"\." + direction + r"\}\}",
                "", html, flags=re.DOTALL,
            )
    return html


def render_stylesheet(css: str) -> str:
    for k, v in SUBSTITUTIONS.items():
        css = css.replace(k, v)
    return css


def build_page(pedal_html: str, css: str) -> str:
    return f"""<!doctype html>
<html><head>
<meta charset="utf-8">
<style>
  html, body {{
    margin: 0; padding: 0;
    width: {WIDTH}px; height: {HEIGHT}px;
    overflow: hidden;
    background: transparent;
  }}
  .pedal-host {{ position: relative; width: {WIDTH}px; height: {HEIGHT}px; }}
{css}
</style></head>
<body><div class="pedal-host">{pedal_html}</div></body></html>"""


def shoot(page: str, out_path: str, tmp: str) -> None:
    page_path = os.path.join(tmp, os.path.basename(out_path) + ".html")
    with open(page_path, "w", encoding="utf-8") as f:
        f.write(page)

    tmp_out = os.path.join(tmp, os.path.basename(out_path))
    subprocess.run([
        CHROME, "--headless", "--disable-gpu", "--hide-scrollbars",
        "--default-background-color=00000000",
        f"--force-device-scale-factor={SCALE}",
        f"--window-size={WIDTH},{HEIGHT}",
        f"--screenshot={tmp_out}",
        "file://" + page_path,
    ], check=True, capture_output=True)
    shutil.copyfile(tmp_out, out_path)


def main():
    with open(ICON,  "r", encoding="utf-8") as f: icon_html = f.read()
    with open(STYLE, "r", encoding="utf-8") as f: css       = f.read()

    css        = render_stylesheet(css)
    pedal_html = render_template(icon_html)

    inverted_html = pedal_html
    for k, v in INVERT_STATE.items():
        inverted_html = inverted_html.replace(k, v)
    if inverted_html == pedal_html:
        raise SystemExit("INVERT_STATE matched nothing — has the icon markup changed?")

    with tempfile.TemporaryDirectory(prefix="gatekeeper-render-") as tmp:
        shoot(build_page(pedal_html,    css), OUT,        tmp)
        shoot(build_page(inverted_html, css), INVERT_OUT, tmp)

        img = Image.open(OUT)
        img.resize((THUMB_WIDTH, round(THUMB_WIDTH * HEIGHT / WIDTH)), Image.LANCZOS).save(THUMB)

    print(f"Wrote {OUT} and {INVERT_OUT} ({img.width}x{img.height} @ {SCALE}x, "
          f"headless Chrome), plus {THUMB}")


if __name__ == "__main__":
    main()
