"""Generate the compact C++ glyph tables and showroom search data."""
import ast
import json
import re
import unicodedata as ud
from pathlib import Path

root = Path(__file__).resolve().parents[1]
folder = root / 'include/amber8'
data = {}
def add(char, rows, width=8, name=''):
    assert char not in data and 0 < len(rows) <= 12 and 0 < max(rows) < 2**width, char
    data[char] = (category, name or ud.name(char).lower(), width, rows)

def tiles(source, width=8):
    for line in source.strip().splitlines():
        char, bits, *words = line.split()
        add(char, list(bytes.fromhex(bits)), width, ' '.join(words))

category = 'Faces'
# Twelve columns, with independent eyes and mouth masks.
rim = [0x1f8,0x606,0x402,0x801,0x801,0x801,0x801,0x801,0x801,0x402,0x606,0x1f8]
for ch, eyes, mouth, name in [
    ('😀',[0x090,0x090],[0x3fc,0x108,0x0f0],'grin'),
    ('🙂',[0x090,0x090],[0x108,0x090,0x060],'smile'),
    ('😁',[0x090,0x168],[0x3fc,0x204,0x1f8],'beaming'),
    ('😂',[0x090,0x168,0x204],[0x3fc,0x39c,0x1f8],'laugh tears'),
    ('🤣',[0x108,0x090,0x108],[0x3fc,0x1f8,0x070],'rofl'),
    ('🥰',[0x090,0x168],[0x108,0x090,0x060],'loved'),
    ('😍',[0x294,0x39c,0x108],[0x108,0x090,0x060],'heart eyes'),
    ('😘',[0x100,0x11c],[0x070,0x020,0x070],'kiss'),
    ('😉',[0x100,0x11c],[0x108,0x090,0x060],'wink'),
    ('😜',[0x00c,0x38c],[0x3fc,0x048,0x078],'tongue'),
    ('😎',[0x7fe,0x39c,0x198],[0x008,0x0f0],'cool shades'),
    ('🤓',[0x39c,0x2f4,0x39c],[0x1f8,0x060],'nerd'),
    ('😢',[0x090,0x090,0x010],[0x070,0x090],'sad tear'),
    ('😭',[0x39c,0x108,0x108],[0x168,0x198,0x168],'cry'),
    ('😡',[0x108,0x090,0x090],[0x060,0x090,0x108],'angry'),
    ('😬',[0x090,0x090],[0x1f8,0x168,0x1f8],'grimace'),
    ('😱',[0x198,0x198],[0x060,0x090,0x090,0x060],'scream'),
]:
    rows = rim.copy()
    for start, mask in [(3,eyes),(7,mouth)]:
        for i, value in enumerate(mask):
            rows[start+i] |= value
    if ch=='🥰':
        rows[:3]=[0x1fd,0x607,0x402]
        rows[-3:] = [0xe92,0xe66,0x5f8]
    if ch=='😂':
        rows[6]=0xa05
        rows[7]=0xfff
        rows[8]=0xd0b
    if ch=='😢':
        rows[6]|=0x010
    add(ch,rows,12,name)

category='Reactions'
tiles("""
❤ 0066ffff7e3c1800 heart love
👍 1010305f5fdede7c thumbs up like
👎 7cdede5f5f301010 thumbs down
👏 4402102854aa7438 clap
🙏 18183c3c7e7eff99 pray thanks
💪 700850403c7eff7e flex strength
🔥 1030185c7e766c38 fire
💯 4a55d5554a003f7e hundred
🎉 49022a507078fc00 party
⭐ 1818ff7e3c246600 star
✨ 4008201c3e1c0820 sparkles
💀 3c7eff9999ff5a7e skull
💩 1030183c7edbff7e poop
🤖 187e81a581bd817e robot
👻 3c7edbff7effdb99 ghost
""")
category='Devices'
tiles("""
📻 020c307e425e627e radio
📡 02054926741e1c22 satellite dish
📶 0101050515155555 signal bars
🎙 183c3ca5997e183c microphone
🔊 042552d2d2522504 speaker
🔇 002052cdcd522000 mute
✉ 007e665a42427e00 mail envelope
💬 007e425a427e2040 chat
🔔 183c242466ff0018 bell
📞 60e0e07038370706 phone
⚙ 185a7ee7e77e5a18 gear settings
🔒 1824247e7e66667e lock
🔓 0c12107e7e66667e unlock
🔋 007e424b4b427e00 battery
⚡ 040c183e0c183020 power
🏠 183c7eff66766666 home
🔍 3844444438140a01 search
📁 00607e427e42427e folder
💾 7e52527e425a5a7e save
▶ 4060707870604000 play
⏸ 0066666666666600 pause
⏹ 007e7e7e7e7e7e00 stop
⏮ 00464e7e4e460000 previous
⏭ 0062727e72620000 next
⏺ 003c7e7e7e7e3c00 record
☀ 18993c7e7e3c9918 sun
☁ 0010387cfefe7c00 cloud
☂ 10387cfe10105020 rain
❄ 105438fe38541000 snow
☾ 1e30604060301e00 moon
🕐 3c42858d81423c00 clock
⏰ 66423c525a423c42 alarm
📅 247e427e425a427e calendar
📍 3c7e66667e3c1818 location
🌐 3c5aa5ffa55a3c00 globe
🧭 3c42858d91a1423c compass
""")
category='Symbols'
tiles("""
© 3c429da1a19d423c copyright
® 3c42b9a9b1a9423c registered
™ ea4e4a4a00000000 trademark
℗ 3c42b9a9b1a1423c sound recording
℃ 60966c08080c0600 celsius
℉ 609e681c08080800 fahrenheit
⚠ 18183c24667eff00 warning
ⓘ 3c4299819999423c information
♠ 183c7effdb183c00 spade
♣ 183c18ff66183c00 club
♥ 0066ff7e3c180000 heart suit
♦ 183c7eff7e3c1800 diamond suit
¼ 408244081a2a4f02
½ 408244081e21461f
¾ c204c408da2a4f02
∞ 0000669999660000
""")
tiles("""
€ 06091e081e0906 euro
£ 0609081c08081f pound
¥ 110a1f041f0404 yen
¢ 040e1510150e04 cent
₿ 0a1e111e111e0a bitcoin
± 00040e0400000e
× 00110a040a1100
÷ 0004001f000400
≠ 01021f041f0810
≈ 00091600091600
≤ 0102040804021f
≥ 1008040204081f
√ 01010111090503
• 0000040e040000
… 00000000000015
— 0000001f00000000 em dash
– 0000000e000000 en dash
“ 050a0a00000000
” 0a0a1400000000
‘ 02040400000000
’ 04040200000000
° 0e0a0e00000000 degree
µ 00001111131d10 micro
Ω 0e1111110a0a1b ohm omega
¹ 040c040e000000
² 0c02040e000000
³ 0e0206020e0000
← 0004081f080400
→ 0004021f020400
↑ 040e1504040404
↓ 04040404150e04
↔ 00000a1f0a0000
↕ 040e0404040e04
↗ 001f0305091100
↘ 00110905031f00
✓ 00000102140c04 check
✗ 001b0e040e1b00 cross
■ 001f1f1f1f1f00
□ 001f1111111f00
● 000e1f1f1f0e00
○ 000e1111110e00
▲ 0004040e1f1f00
▼ 001f1f0e040400
◆ 00040e1f0e0400
◇ 00040a110a0400
""",5)
category='Terminal'
for chars, double in [('─│┌┐└┘├┤┬┴┼',False),('═║╔╗╚╝╠╣╦╩╬',True)]:
    for ch, arms in zip(chars,'lr ud rd ld ru lu rud lud lrd lru lrud'.split()):
        rows=[0]*8
        for x,y in ([(2,2),(4,4)] if double else [(3,3)]):
            for arm in arms:
                # Extend corners until both pairs of strokes meet.
                xx = 6-x if double and arms in ('ld','ru') else x
                for j in range(8):
                    for i in range(6):
                        if ((j==y and (arm=='l' and i<=xx or arm=='r' and i>=xx)) or
                            (i==xx and (arm=='u' and j<=y or arm=='d' and j>=y))):
                            rows[j] |= 32>>i
        if ch in '╠╣╦╩╬':
            # Keep the central channels clear at double-line junctions.
            rows = {
                '╠':[10,10,11,8,11,10,10,10],
                '╣':[10,10,58,2,58,10,10,10],
                '╦':[0,0,63,0,59,10,10,10],
                '╩':[10,10,59,0,63,0,0,0],
                '╬':[10,10,59,0,59,10,10,10],
            }[ch]
        add(ch,rows,6)
for i,ch in enumerate('▁▂▃▄▅▆▇█',1):
    add(ch,[0]*(8-i)+[63]*i,6)
tiles("""
░ 2208220822082208
▒ 152a152a152a152a
▓ 1d371d371d371d37
▀ 3f3f3f3f00000000
▌ 3838383838383838
▐ 0707070707070707
""",6)

category='Latin'
# Derive accents from Phosphor (MIT, copyright 2026 tiroknee) and Amber8.
source=(folder/'font.hpp').read_text()
chars=ast.literal_eval('('+source.split('chars=')[1].split(';\n')[0]+')')
values=[int(v,16) for v in re.findall(r'0x([0-9a-f]+)ULL',source)]
base=dict(zip(chars,values))
marks={'̀':[8,4],'́':[2,4],'̂':[4,10],'̃':[9,22],'̈':[10,0],'̊':[14,10]}
for ch in 'ÀÁÂÃÄÅÇÈÉÊËÌÍÎÏÑÒÓÔÕÖÙÚÛÜÝŸàáâãäåçèéêëìíîïñòóôõöùúûüýÿ':
    letter,mark=ud.normalize('NFD',ch)
    rows=list(base[letter].to_bytes(7,'big'))
    if mark=='̧':
        rows=rows[:6]+[14,4] if letter=='C' else rows+[4]
    elif letter=='I':
        rows=marks[mark]+[14,4,4,4,14]
    elif letter.isupper():
        rows=marks[mark]+[rows[i] for i in [0,1,3,5,6]]
        if letter=='A': rows=marks[mark]+[14,17,31,17,17]
        if letter=='N': rows=marks[mark]+[17,25,21,19,17]
    elif letter=='y':
        rows=marks[mark]+rows[1:]
    else:
        rows=marks[mark]+rows[2:]
    add(ch,rows,5)
tiles("""
ß 0c12121c12121c
Ø 0f13151515191e
ø 00000f1315191e
Æ 0f14141f141417
æ 00001e051f141f
Œ 0f14141714140f
œ 00000e1517150e
Ł 1012141810101f
ł 0c04060c14040e
""",5)
assert len(data)<=240
lines=['// Generated by tools/symbols.py. See LICENSE for Phosphor attribution.',
       '#pragma once','#include <cstdint>','namespace amber8::font {',
       'struct Symbol { char32_t code; unsigned short offset; unsigned char width, height; };',
       'inline constexpr std::uint16_t rows[] = {']
offsets={}
offset=0
for char,(_,_,width,rows) in data.items():
    offsets[char]=offset
    lines.append('    '+','.join(map(str,rows))+', // '+char)
    offset+=len(rows)
lines+=['};','inline constexpr Symbol symbols[] = {']
for char,(_,_,w,rows) in sorted(data.items()):
    lines.append("    {U'%s',%d,%d,%d},"%(char,offsets[char],w,len(rows)))
lines+=['};','inline constexpr const char* catalog[] = {']
lines+=['    "'+char+'",' for char in sorted(data)]
lines+=['};','}']
(folder/'symbols.hpp').write_text('\n'.join(lines)+'\n')
(root/'backends/wasm/symbols.json').write_text(json.dumps([[c,*v[:2]] for c,v in sorted(data.items())],ensure_ascii=False,indent=1)+'\n')
print(len(data), 'symbols')
