# SPDX-License-Identifier: GPL-3.0-only
# The page in a real browser: switch on, play, edit, crash, save and load. Pictures go to build/.
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright
at = Path(__file__).resolve().parent.parent / "build"
with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"]); g = b.new_page(viewport={"width": 1240, "height": 1500}); errs = []
    g.on("pageerror", lambda e: errs.append(str(e)))
    g.goto((at / "site/index.html").as_uri()); g.get_by_role("button", name="SWITCH ON").click(); assert g.evaluate("_pop.x.where()") == 2; g.keyboard.press("Space")
    start = g.evaluate("_pop.pack()"); assert start.startswith("POP1|WARNING!~YOUR PC~IS DOOMED~0...0...0...0...~0~0~7~5~0|"), start[:80]
    g.keyboard.press("Space"); g.wait_for_timeout(1500); g.screenshot(path=str(at / "page.png"))
    g.keyboard.press("h"); g.keyboard.press("Enter"); g.wait_for_timeout(200); assert g.evaluate("_pop.x.editing()") == 1
    g.keyboard.press("s"); g.keyboard.press("Backspace"); g.keyboard.press("Backspace"); g.wait_for_timeout(100)
    g.get_by_role("button", name="ARP").click(); g.wait_for_timeout(100); mine = g.evaluate("_pop.pack()"); assert mine != start
    g.screenshot(path=str(at / "page-edit.png")); g.wait_for_timeout(1000)
    g.reload(); g.wait_for_timeout(300); assert g.evaluate("_pop.pack()") == mine, "it did not remember"
    g.fill("#code", "POP1|half"); g.get_by_role("button", name="Load", exact=True).click(); assert "complete" in g.inner_text("#told"); assert g.evaluate("_pop.pack()") == mine
    g.fill("#code", start); g.get_by_role("button", name="Load", exact=True).click(); assert g.evaluate("_pop.pack()") == start; assert g.inner_text("#told") == "Loaded."
    g.get_by_role("button", name="SWITCH ON").click(); assert g.evaluate("_pop.x.where()") == 2; g.keyboard.press("Space"); g.get_by_role("button", name="REC").click(); g.wait_for_timeout(400); g.locator("canvas").screenshot(path=str(at / "page-crash.png"))
    g.keyboard.press("Space"); g.wait_for_timeout(100); assert g.evaluate("_pop.x.where()") == 1        # (nope!)
    g.evaluate("()=>{const x=_pop.x;for(let i=0;i<200&&x.where()===1;i++){x.key(i%5,1);x.key(i%5,0)}}"); g.keyboard.press("Space"); g.wait_for_timeout(100); assert g.evaluate("_pop.x.where()") == 3        # (bzzt!)
    g.get_by_role("button", name="Turn it off and on").click(); g.wait_for_timeout(800); assert g.evaluate("_pop.x.where()") == 2; g.screenshot(path=str(at / "page-start.png")); g.wait_for_timeout(5000); assert g.evaluate("_pop.x.where()") == 0; assert g.evaluate("_pop.pack()") == start; g.screenshot(path=str(at / "page-power.png")); g.keyboard.press("Space")
    # the sound that comes out: something, and never clipped
    lv = g.evaluate("()=>{const x=_pop.x;let m=0;for(let i=0;i<400;i++){x.render(1024);const f=new Float32Array(x.memory.buffer,x.left(),1024);for(const v of f)m=Math.max(m,Math.abs(v))}return m}"); assert .1 < lv <= 1, lv
    # a browser that remembers the old words shows the new ones
    old = start.replace("WARNING!~YOUR PC~IS DOOMED", "FREE CAKE~CLICK~NOW!!"); assert old != start    # (and this page stops saving, so that it stays there)
    n = g.evaluate("s=>{const k=Object.keys(localStorage).filter(k=>localStorage[k].startsWith('POP1|'));k.forEach(k=>localStorage.setItem(k,s));Storage.prototype.setItem=()=>{};return k.length}", old); assert n == 1, n
    g.reload(); g.wait_for_timeout(300); now = g.evaluate("_pop.pack()"); assert now == start, [(a, b) for a, b in zip(now.split("|"), start.split("|")) if a != b]; g.get_by_role("button", name="SWITCH ON").click(); assert g.evaluate("_pop.x.where()") == 2; g.keyboard.press("Space")
    # the secret, found with a real mouse wheel over a real knob, each way
    for dy in (100, -100):
        g.evaluate("()=>{const x=_pop.x;x.btn(11,1);x.btn(11,0);for(let i=0;i<200&&x.where()!==3;i++){x.key(i%5,1);x.key(i%5,0);x.render(1024)}}"); assert g.evaluate("_pop.x.where()") == 3, g.evaluate("_pop.x.where()")
        g.locator('[aria-label="PRESETS"]').hover(); g.mouse.wheel(0, dy); g.wait_for_timeout(300); assert g.evaluate("_pop.x.where()") == 9
        g.get_by_role("button", name="PLAY").click(); g.wait_for_timeout(100); assert g.evaluate("_pop.x.where()") == 9; g.get_by_role("button", name="Turn it off and on").click(); g.wait_for_timeout(100); g.keyboard.press("Space"); assert g.evaluate("_pop.x.where()") == 0
    ph = b.new_page(viewport={"width": 390, "height": 844}); ph.goto((at / "site/index.html").as_uri()); ph.wait_for_timeout(300); ph.get_by_role("button", name="SWITCH ON").click(); assert ph.evaluate("_pop.x.where()") == 2; ph.keyboard.press("Space"); ph.wait_for_timeout(300)
    assert ph.evaluate("document.documentElement.scrollWidth") <= 390; ph.screenshot(path=str(at / "phone.png")); b.close()
    assert not errs, errs; print("page: all good, peak %.2f" % lv)
