import asyncio
import pathlib
from playwright.async_api import async_playwright
PAGE=(pathlib.Path(__file__).resolve().parents[1]/'web/index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b=await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); 
        for name,w,h in(('phone',390,844),('wide',1180,900)):
            c=await b.new_context(viewport={'width':w,'height':h},has_touch=name=='phone'); g=await c.new_page(); errs=[]; g.on('pageerror',lambda e:errs.append(str(e))); g.on('console',lambda m:errs.append(m.text) if m.type=='error' else None)
            await g.goto(PAGE); await g.wait_for_timeout(300); await g.screenshot(path=f'/tmp/s-{name}-0.png')
            say=lambda:g.inner_text('#say')
            print(name,'|',await say())
            for i in(0,2,4,2): 
                k=g.locator('#keys i:not(.b)').nth(i); bb=await k.bounding_box(); await g.mouse.move(bb['x']+bb['width']/2,bb['y']+bb['height']-15); await g.mouse.down(); await g.wait_for_timeout(260); await g.mouse.up(); await g.wait_for_timeout(120)
            print('  after keys:',await say()); await g.click('#add'); await g.wait_for_timeout(1200); print('  after add:',await say(),'|',await g.inner_text('#play'))
            await g.select_option('#samp','1'); await g.wait_for_timeout(600); print('  sample:',await say()); await g.click('#grow'); await g.click('#grow'); await g.wait_for_timeout(5300); print('  later:',await say())
            await g.screenshot(path=f'/tmp/s-{name}-1.png'); await g.click('#shapes button:nth-child(2)'); await g.wait_for_timeout(1500); print('  song:',await g.inner_text('#chw'),'|',await g.inner_text('#chain')); await g.screenshot(path=f'/tmp/s-{name}-2.png',full_page=True)
            await g.click('#keepit'); print('  save:',await say(),'|',await g.inner_text('#slots button:nth-child(1)'))
            async with g.expect_download() as dl: await g.click('#outf')
            await (await dl.value).save_as('/tmp/strofa-songs.syx'); await g.click('#slots button:nth-child(2)'); print('  place 2:',await say()); await g.click('#undo'); await g.click('#keepit'); await g.click('#clearit'); await g.click('#clearit'); print('  clear:',await say(),'|',await g.inner_text('#slots button:nth-child(1)')); await g.set_input_files('#inf','/tmp/strofa-songs.syx'); await g.wait_for_timeout(300); print('  file:',await say(),'|',await g.inner_text('#slots button:nth-child(1)')); await g.set_input_files('#inf',str(pathlib.Path(__file__))); await g.wait_for_timeout(300); print('  not one:',await say())
            async with g.expect_download() as dl: await g.click('#mfile')
            await (await dl.value).save_as('/tmp/strofa.mid'); print('  midi:',await say(),pathlib.Path('/tmp/strofa.mid').read_bytes()[:4])
            await g.click('#parts button:nth-child(3)'); print('  sounds:',await g.locator('#sound option').count(),await g.inner_text('#sound option:nth-child(9)')); await g.select_option('#sound','8'); await g.click('#parts button:nth-child(4)'); await g.click('#ans'); await g.click('#keys i:nth-child(3)'); await g.wait_for_timeout(1500); print('  answer:',await say()); await g.click('#akeep'); print('  kept:',await say()); await g.click('#undo'); await g.click('#ans')
            await g.click('#tracks button:nth-child(2)'); await g.wait_for_timeout(900); print('  track:',await say(),'|',await g.inner_text('#chw'),'| chords',await g.input_value('#loop')); await g.click('#chain button:nth-child(5)'); await g.select_option('#bhow','8'); print('  block 5:',await g.inner_text('#chain button:nth-child(5)')); await g.click('#undo'); print('  undone:',await g.inner_text('#chain button:nth-child(5)')); await g.click('#badd'); print('  added:',await g.locator('#chain button').count()); await g.click('#bout'); print('  taken out:',await g.locator('#chain button').count()); await g.screenshot(path=f'/tmp/s-{name}-4.png',full_page=True)
            await g.click('#parts button:nth-child(1)'); await g.wait_for_timeout(200); await g.screenshot(path=f'/tmp/s-{name}-3.png')
            print('  overflow',await g.evaluate('document.documentElement.scrollWidth-innerWidth')); await g.reload(); await g.wait_for_timeout(300); print('  reload:',await say(),'| errors',errs); await c.close()
        await b.close()
asyncio.run(main())
