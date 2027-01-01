# SPDX-License-Identifier: GPL-3.0-only
# The site's own simulator: a file saved and loaded, and a film. python3 tests/sim_test.py build/out-site
import sys, tempfile
from pathlib import Path
from playwright.sync_api import sync_playwright
at = Path(sys.argv[1]).resolve()
with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"]); g = b.new_page(viewport={"width": 1240, "height": 900}, accept_downloads=True); errs = []
    g.on("pageerror", lambda e: errs.append(str(e))); g.goto((at / "sim/index.html").as_uri()); g.get_by_role("button", name="SWITCH ON").click(); assert g.evaluate("_pop.x.where()") == 2; g.keyboard.press("Space")
    g.keyboard.press("h"); g.keyboard.press("Enter"); g.get_by_role("button", name="ARP").click(); g.wait_for_timeout(100); mine = g.evaluate("_pop.pack()")
    with g.expect_download() as d: g.click("#fsave")
    f = Path(tempfile.mkdtemp()) / d.value.suggested_filename; d.value.save_as(f); assert f.suffix == ".pop" and f.read_text() == mine
    g.click("#factory"); g.click("#factory"); assert g.evaluate("_pop.pack()") != mine
    g.set_input_files("#ffile", str(f)); g.wait_for_timeout(200); assert g.evaluate("_pop.pack()") == mine
    g.click("#record"); g.wait_for_timeout(1500)
    with g.expect_download() as d: g.click("#record")
    f = f.with_name(d.value.suggested_filename); d.value.save_as(f); assert f.stat().st_size > 5000, f.stat().st_size
    b.close(); assert not errs, errs; print("simulator: all good, film", f.name, f.stat().st_size, "B")
