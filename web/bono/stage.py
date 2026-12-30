"""Stage the current FM-1 release. The pinned emulator still owns sound and saves."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

engine, wasm, site = (Path(a).resolve() for a in sys.argv[1:4])
version = sys.argv[4]
kit = Path(sys.argv[5]).resolve()
here = Path(__file__).resolve().parent
app = here.name
assert app in ('tono', 'bono')
name = app.capitalize()
peer = 'bono' if app == 'tono' else 'tono'
web = engine / 'web'
site.mkdir(exist_ok=True)
for file in ('persistence.js', 'tryout.js', 'worklet.js', 'jit.js', 'fwsc.js'):
    shutil.copy2(web/file, site/file)
shutil.copy2(wasm, site/'fm1_web.wasm')
shutil.copy2(engine/'LICENSE', site/'EMULATOR_LICENSE')
for file in ('play.css', f'{app}-icon.svg', f'{app}.svg'):
    shutil.copy2(here/file, site/file)
subprocess.run(['node', str(here/'bundle.mjs'), str(kit), str(site)], check=True)
for path, data in [('smk37/firmwares.json', {'firmwares': []}), ('shots/shots.json', {})]:
    (site/path).parent.mkdir(exist_ok=True)
    (site/path).write_text(json.dumps(data))
# Keep the catalog ID stable. It is part of the key for browser flash.
identifier = f'{app}-{version}'
about = 'Generative ambient firmware.' if app == 'tono' else 'Dub, ambient techno and breaks.'
(site/'firmwares.json').write_text(json.dumps({'default': identifier, 'firmwares': [{
    'id': identifier, 'name': name, 'version': version, 'author': 'pietrobolcato',
    'license': 'GPL-3.0-only', 'about': about,
    'repo': 'https://github.com/pietrobolcato/' + app, 'package': app + '.fwsc'
}]}))
upstream = (web/'index.html').read_text()
def fragment(start, end):
    i = upstream.index(start)
    return upstream[i:upstream.index(end, i)]
settings = fragment('<aside class="side bar"', '</aside>')+'</aside>'
settings = settings.replace('More: versions, updates, reset','Versions, updates and reset')
settings = settings.replace('Start to restore saved settings and patches', 'Start the instrument to restore your saved settings.')
page = (here/'index.html').read_text()
for key, value in {
    'SETTINGS': settings, 'WARNING': fragment('<div id="perfwarn"', '<div class="view"'),
    'APP': app, 'NAME': name, 'VERSION': version, 'PEER': peer, 'OTHER':peer.capitalize(),
    'SONG': 'Garden' if app=='tono' else 'Silt Return', 'ABOUT':about,
    'TYPE': 'Ambient synthesizer' if app=='tono' else 'Dub &amp; breaks',
    'ROUTE':'Turn <b>ALGORITHM</b> on Home to move along the Journey compass.' if app=='tono' else 'Turn <b>ALGORITHM</b> on Home to change the mix. Press <b>GLO</b> for Flow.',
}.items():
    page = page.replace('__'+key+'__',value)


# Narrow adapter on the display side of fm1-emu. Fail on upstream changes.
script = (web/'main.js').read_text()
def change(a,b):
    global script
    if script.count(a)!=1:
        raise ValueError('Review fm1-emu integration at '+a)
    script=script.replace(a,b)
def splice(start,end,text):
    global script
    i=script.index(start)
    script=script[:i]+text+script[script.index(end,i):]
splice('let hubWait;', 'const byId', 'const newcomers = [];\n')
# Start the browser pot at the firmware's startup cap, instead of 88%.
change('const POT_REST = 900;', 'const POT_REST = 165;')
change('stored("fm1.mhz")) ?? 100','stored("fm1.mhz")) ?? 240')
change('["uc25hq80", "new"].includes','["p25q80"].includes')
change('? "uc25hq80" : "p25q80";','? "p25q80" : "uc25hq80";')
# Use the live 240 x 240 frame directly, including the accessible colour map.
# panel_lcd / panel_leds lazily allocate WASM storage on their first call.
# Read memory.buffer *after* allocation, and skip this duplicate copy for FM-1.
change('new Uint16Array(ui.memory.buffer, ui.panel_lcd(), 240 * 240).set(out);',
       'if(board!==0){const addr=ui.panel_lcd();new Uint16Array(ui.memory.buffer,addr,out.length).set(out);}')
change('new Float32Array(mem(), ui.panel_leds(), 41).set(frame.leds);',
       'if(board!==0){const addr=ui.panel_leds();new Float32Array(mem(),addr,41).set(frame.leds);}')
change('  big.hidden = !on;', '''  big.hidden = !on;
  bigBtn.querySelector("span").textContent = on ? "Fit screen" : "Big screen";''')
change('As the firmware draws it','Original')
change('if (big.hidden) return;', 'if (big.hidden && board !== 0) return;')
change('big.getContext("2d").putImageData(bigImg, 0, 0);',
       'if (board!==0 && !big.hidden) big.getContext("2d").putImageData(bigImg,0,0);\n  if(board===0) surface.lcd(bigImg);')
change('  for (let i = 0; i < 64; i++) ui.panel_set',
       '  if(board===0){requestAnimationFrame(draw);return;}\n  for (let i = 0; i < 64; i++) ui.panel_set')
change('  frame = m;', '  frame = m;\n  surface.frame(m,board);')
change('  node.connect(ac.destination);', '  surface.connect(ac,node);')
change('  setBoard(session.board);', '  setBoard(session.board);\n  surface.reset();')
change('if (e.metaKey || e.ctrlKey || e.target instanceof HTMLSelectElement) return;',
       'if (board===0 || document.querySelector("dialog[open]") || e.metaKey || e.ctrlKey || e.target instanceof HTMLSelectElement) return;')
change('addEventListener("keyup", (e) => {','addEventListener("keyup", (e) => {\n  if (board===0) return;')
change('startBtn.addEventListener("click", () => tryStart());','''surface.bind({
  start: tryStart, turn, setKey, setPot, keyId, encKeys: ENC_KEYS,
  resume:()=>{if(ac?.state==="suspended" || ac?.state==="interrupted")ac.resume().catch(()=>{});},
  live:()=>!!running && !booting, board:()=>board, pot:()=>pot,
});''')
# Permit an alternate firmware or restore in settings without hiding what booted.
change('  heroPlay.textContent = ', '  surface.firmware(fw.id === catalog.default);\n  heroPlay.textContent = ')
worklet = (site/'worklet.js').read_text()
marker = '    this.x = x;'
assert worklet.count(marker)==1
(site/'worklet.js').write_text(worklet.replace(marker, '    x.fm1_pot(165);\n'+marker))
# Change all browser adapter URLs together when a deploy changes the panel.
build_id = hashlib.sha256()
for file in ('panel.js', 'synthkit.css', 'play.css', 'worklet.js', f'{app}.svg'):
    build_id.update((site/file).read_bytes())
build_id.update(script.encode())
cache = build_id.hexdigest()[:12]
change('addModule("worklet.js")', f'addModule("worklet.js?v={cache}")')
(site/'main.js').write_text('import {surface} from "./panel.js?v='+cache+'";\n'+script)
(site/'index.html').write_text(page.replace('__CACHE__',cache).replace(f'{app}.svg', f'{app}.svg?v={cache}'))
