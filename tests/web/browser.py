"""Offline integration check using system Chromium and Python Playwright."""
from pathlib import Path
import shutil
import base64
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport={"width":1280,"height":850}, offline=True)
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.set_default_timeout(5000)
    page.set_content(Path("build/web/index.html").read_text())
    page.wait_for_selector(".ready")
    page.wait_for_function("frames === 1")
    assert page.evaluate("""() => {
        const box=canvas.getBoundingClientRect(), outer=stage.getBoundingClientRect();
        const hit=(x,y,type='pointerdown')=>position({type,clientX:box.left+x,
            clientY:box.top+y,pointerType:'touch',pointerId:12,button:0,buttons:1});
        return box.width===640 && box.height===360 && outer.width>box.width &&
            !hit(-.25,0) && !hit(640,0) && !hit(0,360) && !hit(1,1,'pointercancel') &&
            hit(0,0).join()==='0,0' && hit(639.9,359.9,'pointermove').join()==='639,359' &&
            hit(4,8,'wheel').join()==='4,8' &&
            navigation({key:'ArrowLeft',type:'keyup'})===-1;
    }""")
    page.screenshot(path="build/web/showroom.png", full_page=True)
    def color():
        page.wait_for_function("!pending")
        return page.evaluate("Array.from(ctx.getImageData(0,0,1,1).data)")
    assert color() == [2,12,9,255]
    page.keyboard.press("Home")
    assert page.evaluate("renders") == 1
    page.keyboard.press("ArrowRight")
    page.keyboard.press("Enter")
    assert page.evaluate("engine._selected()") == 1
    page.get_by_text("Amber", exact=True).click()
    assert color() == [19,14,9,255]
    page.get_by_text("Ice", exact=True).click()
    assert color() == [8,19,35,255]
    page.get_by_text("E Ink", exact=True).click()
    assert color() == [255,255,255,255]
    assert page.evaluate("""() => {
        const d=ctx.getImageData(0,0,640,360).data;
        for(let i=0;i<d.length;i+=4)
            if(d[i]!==d[i+1] || d[i]!==d[i+2] || d[i]%17!==0) return false;
        return true;
    }""")
    page.get_by_text("Ice", exact=True).click()
    page.get_by_text("Widgets", exact=True).click()
    page.keyboard.press("Space")
    page.wait_for_function("!pending")
    assert page.evaluate("ctx.getImageData(220,105,1,1).data[0]") == 25
    page.get_by_text("Reference", exact=True).click()
    assert color() == [2,12,9,255]
    rgb = base64.b64encode(Path("baseline/text.ppm").read_bytes()[-640*360*3:]).decode()
    assert page.evaluate("""encoded => {
        const data = ctx.getImageData(0,0,640,360).data, expected = atob(encoded);
        return data.every((v,i) => i%4 === 3 ? v === 255 : v === expected.charCodeAt(i-(i>>2)));
    }""", rgb)
    page.locator(".device canvas").hover()
    assert "#" in page.locator("#pixel").inner_text()
    with page.expect_download() as download:
        page.locator("#save").click()
    assert download.value.path().read_bytes().startswith(b"\x89PNG")
    page.set_viewport_size({"width":375,"height":800})
    page.get_by_text("Bitmap text", exact=True).click()
    assert color() == [8,19,35,255]
    page.locator("#sample").fill("aAzZ 1Il 0O !@#$%^&*")
    page.locator("#size").press("Home")
    page.wait_for_function("!pending")
    assert page.locator("#factor").inner_text() == "1×"
    assert page.evaluate("ctx.getImageData(25,22,1,1).data[0]") == 104
    # The 1x 'a' has a shaded pixel just inside its right stroke in Bold.
    assert page.evaluate("ctx.getImageData(27,23,1,1).data[0]") == 8
    assert page.evaluate("ctx.getImageData(27,95,1,1).data[0]") == 45
    page.locator("#size").press("End")
    assert page.locator("#factor").inner_text() == "4×"
    page.get_by_text("Receiver", exact=True).click()
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    box = page.locator(".device canvas").bounding_box()
    # The receiver cycles from Ice through E Ink before returning to Green.
    for expected in ([255,255,255,255], [2,12,9,255]):
        page.mouse.click(box["x"]+box["width"]*400/640,box["y"]+box["height"]*276/360)
        assert color() == expected
    page.get_by_role("button",name="Symbols",exact=True).click()
    page.wait_for_selector("#grid button")
    assert page.locator("#grid button").count()==165
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    page.locator("#query").fill("copyright")
    assert page.locator("#grid button:visible").count()==1
    page.locator("#grid button:visible").click()
    page.wait_for_selector("#copied input")
    assert page.locator("#copied input").input_value()=="©"
    page.locator("#query").fill("")
    for group, count in [("Faces",12), ("Reactions",4), ("Devices",8), ("Symbols",42),
                         ("Terminal",36), ("Latin",63)]:
        page.locator("#group").select_option(group)
        assert page.locator("#grid button:visible").count()==count
    page.get_by_text("Bitmap text",exact=True).click()
    page.locator("#sample").fill("Café © 😁 ❤️")
    page.wait_for_function("!pending")
    assert page.evaluate("ctx.getImageData(24+4*45+4*4,20,1,1).data[0]")==137
    page.get_by_text('Pixel Art',exact=True).click()
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    page.set_viewport_size({"width":1200,"height":1100})
    page.get_by_text('Amber',exact=True).click()
    page.wait_for_function("!pending")
    page.screenshot(path="build/web/art.png",full_page=True)
    assert page.evaluate("engine._swatch(7)") == 0xffb43e
    for x, y, shades in [(12,30,2),(324,30,4),(12,208,8),(324,208,16)]:
        assert page.evaluate("""([x,y])=>new Set(Array.from({length:304},(_,i)=>
            ctx.getImageData(x+i,y,1,1).data[0])).size""",[x,y])==shades
    page.locator('#clear').click()
    page.locator('#ramp button').nth(0).click()
    page.locator('#pad').click(position={'x':10,'y':10})
    page.locator('#ramp button').nth(7).click()
    page.locator('#pad').click(position={'x':30,'y':10})
    page.wait_for_function("!pending")
    # Second pixel of the custom star in the 4-bit panel at 2x scale.
    assert page.evaluate('ctx.getImageData(575,309,1,1).data[0]')==255
    page.locator('#undo').click()
    assert page.evaluate('sprite[1]')==-1
    page.locator('#restore').click()
    for bits in (1,2,3):
        page.locator('#depth').select_option(str(bits))
        with page.expect_download() as file:
            page.locator('#export').click()
        file.value.save_as(f'build/web/art{bits}.hpp')
        assert 'Sprite<16,16,amber8::Mask::Binary>' in Path(f'build/web/art{bits}.hpp').read_text()
    with page.expect_download() as png:
        page.locator('#spritePNG').click()
    assert png.value.path().read_bytes()[16:24]==bytes.fromhex('0000001000000010')
    page.get_by_text("Spectrum", exact=True).click()
    first = page.evaluate("frames")
    page.wait_for_function(f"frames > {first+2}")
    page.keyboard.press("ArrowLeft")
    assert page.evaluate("rate === 1")
    page.keyboard.press("Space")
    page.wait_for_function("engine._scanWait(performance.now()) < 0 && !pending", timeout=18000)
    page.screenshot(path="build/web/spectrum.png", full_page=True)
    idle = page.evaluate("renders")
    page.wait_for_timeout(250)
    assert page.evaluate("renders") == idle
    page.keyboard.press("Space")
    assert page.evaluate("engine._scanWait(performance.now()) >= 0")
    page.get_by_text("Receiver",exact=True).click()
    assert page.evaluate("engine._scanWait(performance.now()) < 0")
    page.get_by_text("Directory",exact=True).click()
    page.wait_for_function("scene === 7 && !pending")
    def directory_frame():
        page.wait_for_function("!pending")
        return page.evaluate("canvas.toDataURL()")
    initial = directory_frame()
    page.locator(".device canvas").screenshot(path="build/web/directory.png")
    page.keyboard.press("End")
    last = directory_frame()
    assert last != initial
    page.keyboard.press("PageDown")
    assert directory_frame() != last
    page.keyboard.press("Enter")
    page.keyboard.type("lake")
    filtered = directory_frame()
    page.locator(".device canvas").screenshot(path="build/web/directory-filter.png")
    page.keyboard.type("x")
    assert directory_frame() != filtered
    page.keyboard.press("Backspace")
    assert directory_frame() == filtered
    page.keyboard.press("Control+a")
    page.keyboard.press("Delete")
    page.keyboard.press("Escape")
    assert directory_frame() == initial
    page.get_by_text("Reading",exact=True).click()
    page.get_by_text("E Ink",exact=True).click()
    page.wait_for_function("scene === 8 && !pending")
    assert color()==[255,255,255,255]
    page.locator(".device canvas").screenshot(path="build/web/reading.png")
    assert page.locator('#readingControls').is_visible()
    before=page.evaluate('canvas.toDataURL()')
    page.locator('#readingSample').fill('Café 12:30 / K7MTR')
    page.locator('#readingWeight').select_option('650')
    page.locator('#readingSize').press('End')
    page.locator('#readingLeading').press('End')
    page.wait_for_function("!pending")
    assert page.locator('#readingPx').inner_text()=='32'
    assert page.locator('#leadingPx').inner_text()=='12'
    assert before!=page.evaluate('canvas.toDataURL()')
    assert not errors, errors
    browser.close()
    print("Offline Chromium, keyboard, palettes, inspector, mobile tap and PNG passed")
