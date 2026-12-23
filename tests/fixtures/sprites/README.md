# Synthetic 3×2 sprite fixtures

## RGB v2

The [opaque](rgb.a8) and [masked](rgb-mask.a8) files have flags 00 and 04. Their [opaque](rgb.raw) and [masked](rgb-mask.raw) payloads contain black, 123456, white, green, red and blue in RGB order. Mask byte 3B hides white and leaves black opaque. These bytes are independent of the writer.

## RC1 v1 conversion inputs

These hand-specified bytes are independent of the encoder. Each pair contains a raw payload and the same bytes preceded by an eight-byte v1 header. Rows run together. Read index groups from the low bits first.

| Pair | Depth | Top row | Bottom row | Flags | Payload (hex) |
|---|---|---|---|---|---|
| [mono.a8](mono.a8) / [raw](mono.raw) | 1 | 0 1 1 | 0 0 1 | 01 | 26 |
| [four.a8](four.a8) / [raw](four.raw) | 2 | 0 1 2 | 3 2 1 | 02 | E4 06 |
| [masked.a8](masked.a8) / [raw](masked.raw) | 3 | 0 1 2 | 3 4 7 | 07 | 88 C6 03 3B |

In the last pair, index 2 at (2, 0) is transparent. The zero at (0, 0) is opaque. Both the hidden pixel and the final visible pixel straddle byte boundaries.
