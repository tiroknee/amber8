# RNET bitmap transport sizing

This is a planning model. Amber8 has no radio dependency. Check the actual sender, repeater and receiver firmware before adopting this transport.

## Source and scope

[MeshCore revision 0ec9083](https://github.com/meshcore-dev/MeshCore/tree/0ec908371c9e3e6c9244edff323990cfcf794a88) implements companion command 62 (0x3E) for binary group datagrams. See docs/companion_protocol.md section 6, examples/companion_radio/MyMesh.cpp, src/helpers/BaseChatMesh.cpp, src/MeshCore.h and src/helpers/BaseSerialInterface.h.

- The group data ceiling is 165 bytes. The 176-byte host frame must also fit five command bytes and any explicit path. A route with P bytes permits min(165,171−P) bytes of application data.
- This model assumes a proposed 12-byte RNET header per packet. The example below uses four bytes each for sender and unique message ID plus format, width, height and bitmap tag. The sender field alone provides no authentication. Group datagrams have no automatic sender identity or timestamp. A unique message ID also helps repeated identical sends avoid duplicate suppression.
- A 144-byte image budget leaves nine bytes below the group limit after the header and fits direct paths up to 15 bytes. The calculator reduces the budget for longer paths. An opaque 20×20 three-bit image needs 150 bytes and could fit with a higher budget on short routes.
- On-air bytes for unscoped direct packets equal 5 + P + 16 × ceil((3 + application bytes) / 16). The fixed five are the header, path length, channel hash and two-byte MAC. Three bytes inside the padded region hold the group data type and length. See src/Packet.cpp, src/Mesh.cpp and src/Utils.cpp. Scoped packets can add four bytes. Floods may produce many copies and are excluded.

## Reproduce

    python3 examples/radio/mesh_budget.py
    python3 examples/radio/mesh_budget.py --sf 7 --bw 62.5 --cr 6
    python3 examples/radio/mesh_budget.py --relays 2 --path-bytes 2
    python3 examples/radio/mesh_budget.py --limit 153

The calculator uses the [RadioLib 7.8.1 SX126x equation](https://github.com/jgromes/RadioLib/blob/7.8.1/src/modules/SX126x/SX126x.cpp#L739-L767), explicit header, CRC, low-rate optimization for symbols at least 16 ms and MeshCore RadioLibWrappers.h preamble (32 symbols for SF7–8, 16 above). The example SF8, 62.5 kHz, 4/5 comes from platformio.ini and companion MyMesh.h. Check actual settings. Route totals sum the sender and each relay once as path entries are consumed. This is calculated transmission airtime. Scheduling, duty-cycle waits, collisions, losses, acknowledgments, retries and delivery latency require separate measurements.

## Proposed first release

Prefer a versioned shared catalog for standard symbols. For custom art, allow a 32×32 monochrome bitmap, 24×24 four-shade bitmap or 16×16 eight-shade sprite. Only the last of these sizes has space for a separate mask. A monochrome drawing can use one bit per pixel as an ink stencil, expanding to the selected shade on receipt. A stencil cannot independently express opaque black, colored ink and transparency. Consider 32×32 stencils only if there is demand. Keep fragmentation out of ordinary channel traffic. A command success response does not guarantee reception.

## Proposed RNET bitmap v1

examples/radio/rnet_bitmap.hpp is a standalone C++17 example for one binary MeshCore channel datagram. Its input and output are the application bytes inside a separately selected RNET data type. No radio transport or type registration is included.

| Zero-based offset | Contents |
|---|---|
| 0–3 | Sender ID, little-endian |
| 4–7 | Message ID, little-endian |
| 8 | Version 1 in high nibble, bit 3 reserved zero, bit 2 mask present, bits 1–0 depth 1, 2 or 3 |
| 9–10 | Width and height, one nonzero byte each |
| 11 | Bitmap tag 0x42 |
| 12 onward | Amber8 packed indices then optional opacity mask |

For a 24×24 opaque 2-bit image, bytes 8–11 are 12 18 18 42 in hex. The indices consume 144 bytes. With a mask they would consume 216 bytes together, beyond the v1 limit. The decoder checks the tag, version, flags and exact total length before copying. This detects structural mistakes, not intentional changes or corruption with a valid shape. Callers check the route budget before sending and choose a fresh message ID. Multi-packet rows in the calculator are hypothetical and v1 has no fragmentation.

    auto packet = rnet::encode(artwork::Packed<24,24,2>{}, 123, 456);
    auto image = rnet::Bitmap::decode(packet.data(), packet.size());
    artwork::Packed<24,24,2> sprite;
    if (image && image->unpack(sprite)) sprite.expand(shades).draw(screen, {0,0});
