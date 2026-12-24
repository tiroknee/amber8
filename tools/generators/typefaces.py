"""Generate the runtime TrueType resources from the licensed source masters."""
from pathlib import Path
import re
import sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
names = []

def embed(name, font):
    font.recalcTimestamp = False
    path = out / (name + '.ttf')
    font.save(path)
    data = path.read_bytes()
    names.append(name)
    with (out / (name + '.inc')).open('w') as f:
        f.write('alignas(8) static constexpr unsigned char ' + name + '[] = {\n')
        for i in range(0, len(data), 32):
            f.write(','.join(map(str, data[i:i+32])) + ',\n')
        f.write('};\n')

def outlines(name, height, ascent, cells, copyright):
    # Each source row becomes horizontal outline contours. Integer ppem
    # multiples land exactly on the original ink boundaries without hinting.
    builder = FontBuilder(height * 128, isTTF=True)
    mapping = {cp: 'u%04X' % cp for cp in cells}
    order = ['.notdef', *mapping.values()]
    builder.setupGlyphOrder(order)
    builder.setupCharacterMap(mapping)
    glyphs, metrics = {}, {}
    for key, (width, advance, rows) in zip(order, [cells.get(63, next(iter(cells.values()))), *cells.values()]):
        pen = TTGlyphPen(None)
        left = width
        for y, row in enumerate(rows):
            assert row < 1 << width and y < height
            for run in re.finditer('1+', format(row, '0%db' % width)):
                a, b = run.span()
                left = min(left, a)
                x, end, top = a*128, b*128, (ascent-y)*128
                pen.moveTo((x, top-128))
                pen.lineTo((x, top))
                pen.lineTo((end, top))
                pen.lineTo((end, top-128))
                pen.closePath()
        glyphs[key] = pen.glyph()
        metrics[key] = (advance*128, (left % width)*128)
    builder.setupGlyf(glyphs)
    builder.setupHorizontalMetrics(metrics)
    builder.setupHorizontalHeader(ascent=ascent*128, descent=(ascent-height)*128, lineGap=0)
    builder.setupNameTable(dict(familyName=name, styleName='Regular', psName=name+'-Regular',
                                fullName=name+' Regular', copyright=copyright))
    builder.setupOS2(sTypoAscender=ascent*128, sTypoDescender=(ascent-height)*128,
                     usWinAscent=ascent*128, usWinDescent=(height-ascent)*128)
    builder.setupPost(isFixedPitch=int(name != 'AmberSymbols'))
    builder.setupMaxp()
    builder.font['head'].created = builder.font['head'].modified = 3800000000
    embed(name, builder.font)

pixel, symbols, terminal = {}, {}, {}
for row in Path(sys.argv[2]).read_text().splitlines():
    kind, cp, w, advance, *bits = map(int, row.split())
    (pixel, symbols, terminal)[kind][cp] = (w, advance, bits)
assert (len(pixel),len(symbols),len(terminal)) == (95,165,95)
credit = 'Phosphor a2bdb4f, copyright 2026 tiroknee (MIT)'
outlines('AmberPixel',8,7,pixel,credit)
outlines('AmberSymbols',12,10,symbols,credit)
outlines('AmberTerminal',12,10,terminal,'The ANAKRON Project Authors (SIL OFL 1.1)')
for family, weights in [('Next',[400,450,650]),('Mono',[520,700])]:
    for weight in weights:
        source = TTFont('fonts/AtkinsonHyperlegible'+family+'.ttf', recalcTimestamp=False)
        embed(family+str(weight), instantiateVariableFont(source, {'wght':weight}, inplace=True))
(out/'faces.inc').write_text(''.join(f'#include "{n}.inc"\n' for n in names))
