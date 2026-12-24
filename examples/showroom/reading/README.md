# Selected terminal and reading specimen fonts

**Development update** · The live comparison uses the compiled [TrueType renderer](../../../docs/api/typography.md). The historical glyph arrays below are retained as source and regression fixtures. See the [licensed inputs](../../../fonts/README.md).

ANAKRON is the selected terminal face and Atkinson Hyperlegible Next Regular is the selected proportional reading face (D67). The existing 5×7 font remains unchanged. These atlases are showroom specimens, not the stable typography API.

The glyph data in glyphs.hpp is derived from Atkinson Hyperlegible Next Regular,
copyright 2020–2024 The Atkinson Hyperlegible Next Project Authors.
Source: https://github.com/googlefonts/atkinson-hyperlegible-next/tree/7925f50f649b3813257faf2f4c0b381011f434f1
Regular TTF SHA-256: 88ed5c31a71584c7772963b02d04bef1eb7e3d2e9c8b9cb204339b1f82cf432c
The bitmap atlas is licensed under SIL Open Font License 1.1 (OFL.txt), not Amber8's MIT license. Include this license and attribution with redistributed showroom builds; the offline HTML embeds OFL.txt.
Generate offline with tools/generators/reading_font.py; the font file and Pillow
are development-only dependencies. No TTF or font engine is required to run the example.
The sample uses an experimental ASCII-only 19px proportional atlas with 4-bit
coverage, integer advances and no shaping/kerning.


## Terminal specimen

`terminal_glyphs.hpp` derives from the native ANAKRON 8×12 monospace BDF,
copyright The ANAKRON Project Authors; see ANAKRON-OFL.txt.
Source: https://github.com/molarmanful/ANAKRON/tree/6308ba734086d8e50780ce114cf17a718df0a2a7
BDF SHA-256: d792885acf2043beb7e16bd0a85fce498e3e072e2ce828c750d14b074474f119
The source is OFL-1.1. The bitmap subset retains that license; the offline HTML
embeds both font licenses. Generate with
`python3 tools/generators/terminal_font.py /path/to/ANAKRON.bdf`.
There are 95 ASCII cells, 12 rows of one byte each (1,140 bytes), with 8px
advance. The pixels are defined natively, not magnified from the 5×7 face.
Unsupported input falls back to '?' in this preview. Atkinson 19px and ANAKRON 2×
both have 10px lowercase x-height; the Atkinson face has variable advance.
