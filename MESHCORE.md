# RNET bitmap transport sizing

This is a planning model. Amber8 has no radio dependency. Check the actual sender, repeater and receiver firmware before adopting this transport.

## Source and scope

[MeshCore revision 0ec9083](https://github.com/meshcore-dev/MeshCore/tree/0ec908371c9e3e6c9244edff323990cfcf794a88) implements companion command 62 (0x3E) for binary group datagrams. See docs/companion_protocol.md section 6, examples/companion_radio/MyMesh.cpp, src/helpers/BaseChatMesh.cpp, src/MeshCore.h and src/helpers/BaseSerialInterface.h.

- The group data ceiling is 165 bytes. The 176-byte host frame must also fit five command bytes and any explicit path. A route with P bytes permits min(165,171−P) bytes of application data.
- This model assumes a proposed 12-byte RNET header per packet. For example, four bytes each for sender and unique message ID plus format, width, height and fragment index. The sender field alone provides no authentication. Group datagrams have no automatic sender identity or timestamp. A unique message ID also helps repeated identical sends avoid duplicate suppression.
- A 144-byte image budget leaves nine bytes below the group limit after the header and fits direct paths up to 15 bytes. The calculator reduces the budget for longer paths. An opaque 20×20 three-bit image needs 150 bytes and could fit with a higher budget on short routes.
- On-air bytes for unscoped direct packets equal 5 + P + 16 × ceil((3 + application bytes) / 16). The fixed five are the header, path length, channel hash and two-byte MAC. Three bytes inside the padded region hold the group data type and length. See src/Packet.cpp, src/Mesh.cpp and src/Utils.cpp. Scoped packets can add four bytes. Floods may produce many copies and are excluded.

## Reproduce

    python3 tools/mesh_budget.py
    python3 tools/mesh_budget.py --sf 7 --bw 62.5 --cr 6
    python3 tools/mesh_budget.py --relays 2 --path-bytes 2
    python3 tools/mesh_budget.py --limit 153

The calculator uses the [RadioLib 7.8.1 SX126x equation](https://github.com/jgromes/RadioLib/blob/7.8.1/src/modules/SX126x/SX126x.cpp#L739-L767), explicit header, CRC, low-rate optimization for symbols at least 16 ms and MeshCore RadioLibWrappers.h preamble (32 symbols for SF7–8, 16 above). The example SF8, 62.5 kHz, 4/5 comes from platformio.ini and companion MyMesh.h. Check actual settings. Route totals sum the sender and each relay once as path entries are consumed. This is calculated transmission airtime. Scheduling, duty-cycle waits, collisions, losses, acknowledgments, retries and delivery latency require separate measurements.

## Proposed first release

Prefer a versioned shared catalog for standard symbols. For custom art, allow one uncompressed 16×16 eight-shade sprite with optional mask. A monochrome drawing can use one bit per pixel as an ink stencil, expanding to the selected shade on receipt. A stencil cannot independently express opaque black, colored ink and transparency. Consider 32×32 stencils only if there is demand. Keep fragmentation out of ordinary channel traffic. A command success response does not guarantee reception.
