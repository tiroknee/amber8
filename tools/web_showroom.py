"""Assemble one offline showroom including redistribution notices."""
from pathlib import Path
import sys

target, engine, ttf, ports, ft, hb = map(Path, sys.argv[1:])
web = Path('examples/showroom/web')
sources = [
    Path('include/amber8/LICENSE'), Path('reference/LICENSE'), Path('reference/REVISION'),
    Path('fonts/AtkinsonHyperlegibleNext.txt'), Path('fonts/AtkinsonHyperlegibleMono.txt'),
    Path('fonts/ANAKRON-OFL.txt'), ttf/'LICENSE.txt', ft/'docs/FTL.TXT', hb/'COPYING',
    next((ports/'sdl3').glob('SDL-*/LICENSE.txt')), next((ports/'zlib').glob('zlib-*/LICENSE'))
]
notices = ['This software uses the FreeType project (www.freetype.org).']
for source in sources:
    notices.append(source.name+'\n'+source.read_text())
text = (web/'index.html').read_text()
text = text.replace('GLYPH_EIGHT', Path('build/web/logo.path').read_text())
text = text.replace('/*CATALOG*/', (web/'symbols.json').read_text())
text = text.replace('/*ENGINE*/', engine.read_text())
text = text.replace('<!--LICENSE-->', '<!--\n'+'\n\n'.join(notices).replace('-->', '-- >')+'\n-->')
target.write_text(text)
