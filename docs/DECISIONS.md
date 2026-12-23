# Amber8 1.0 decision record

The choices below were approved during design review. The [specification](SPECIFICATION.md) defines the target contracts. The [roadmap](ROADMAP.md) gives the delivery order. The [audit](API-AUDIT.md) records the earlier alternatives. Numbers follow the discussion so later reviews can refer to a decision directly.

## Public contract

| ID | Approved decision | Rationale |
|---|---|---|
| D01 | Stabilize drawing, typography, sprites, widget styling, widgets, menus, invalidation and animation timing. Keep adaptive rate, pixel editor and SDL3 experimental. Keep font tables, decoder and rendering helpers internal. | Applications need dependable drawing operations while tuning and storage can evolve. |
| D02 | Use strongly typed styling arguments and reusable `TextStyle`. | Catch swapped arguments and share styles across screens. |
| D03 | Measure and fit using the same style and width calculation. | Text that measures within a budget must fit it. |
| D04 | **Revised by D60.** Keep packed source pixels LSB-first outside the renderer. Migrate RNET assets and persisted icons during integration. | One encoding avoids ongoing conversion and preserves existing Amber8 assets. |
| D05 | Recommend `<amber8/amber8.hpp>` and support individual includes. | Make the supported surface discoverable while retaining selective use. |
| D06 | Adopt SemVer, `version.hpp`, a changelog and a `1.0.0-rc.1` target. Preserve stable 1.x source and asset compatibility, review visual changes and provide migration paths. | Consumers can pin releases and plan upgrades. |
| D07 | Replace legacy positional overloads before 1.0 and migrate in-tree callers. Retain default text drawing. | Legacy calls could bypass the new type checks. |
| D08 | Use `Point`, `Size` and `Rect` with typed styling. | Distinguish locations from dimensions without wrapping every coordinate. |
| D09 | Reject invalid constants where possible, assert in debug and clamp or safely ignore invalid runtime drawing values in release. | Catch mistakes early while allowing offscreen clipping. |
| D10 | Allocate at resource initialization. Guarantee allocation-free normal drawing. | Keep frame costs predictable on small devices. |

## Rendering and layout

| ID | Approved decision | Rationale |
|---|---|---|
| D11 | Support all nine text anchor combinations, default top-left. | One alignment model covers labels, headings and timestamps. |
| D12 | Provide wrapping, clipping, ellipsis, newlines, line spacing and wrapped measurement. | Share line layout while applications control history and scrolling. |
| D13 | Add nested, clipped `CanvasView` regions with local coordinates and shared pixels. | Panels can draw independently without extra framebuffers. |
| D14 | Combine automatic drawing bounds and explicit invalidation. Merge overlaps in bounded storage with full-frame fallback. | Avoid unnecessary uploads without missing application changes. |
| D15 | **RC1, superseded by D62.** Support typed RGB and indexed shades, built-in and custom palettes, and an RGB framebuffer. | Preserve direct colors and eight-shade styling. |
| D16 | Use standard opacity across primitives, text, sprites and widgets in 1.0. | Consistent compositing keeps the initial rendering path simple. |
| D17 | Add integer sprite scaling, axis flips and quarter turns. | Reuse artwork without interpolation. |
| D18 | Add outlines, circles, ellipses, triangles and rounded rectangles with fill and stroke support. | Cover common interface graphics with bounded drawing costs. |
| D19 | **RC1, superseded by D62.** Palette changes request a full application repaint. | Existing RGB pixels cannot reliably recover their original shade or blending history. |
| D20 | Keep immediate drawing with lightweight stateful components. | Applications control repainting without maintaining a full UI tree. |

## Interaction

| ID | Approved decision | Rationale |
|---|---|---|
| D21 | Unify keyboard, text, mouse, touch, drag, wheel and modifier events. Leave routing and focus to applications. | Share controls across hosts. |
| D22 | Add `TextInput`, `ScrollView`, `ListView` and `Scrollbar`. | Support command entry and long lists with a small component set. |
| D23 | Applications own data and buffers. Components own presentation state. | Avoid copying entire histories or contact lists. |
| D24 | Provide standard single-line editing, selection, clipboard integration, masking, filters and cursor behavior. | Give users familiar editing while hosts handle clipboard access. |
| D25 | Keep absolute positioning and add lightweight rectangle layout utilities. | Adapt panels to different sizes without an automatic layout engine. |

## Verification and delivery

| ID | Approved decision | Rationale |
|---|---|---|
| D26 | Automate source, type, allocation, asset, example, standalone and cross-platform checks. Report performance regressions without hard limits. | Make compatibility measurable while hardware baselines mature. |
| D27 | Publish separate versioned core and optional backend packages through GitHub releases. | Keep consuming repositories independent and upgrades deliberate. RC1 was packaged privately. Publication requires separate approval. |
| D28 | Maintain structured Markdown guides and tested examples. | Make the reference portable, searchable and usable offline. |
| D29 | Complete the candidate first, validate it in RNET, then release stable 1.0. | Protect the existing RNET implementation while the API changes. |
| D30 | Make Zero 2 W primary. Support Zero W, macOS development, Linux desktop and WebAssembly officially after validation. | Tie support claims to platform evidence. |
| D31 | Default to 640×360, allow custom dimensions and preserve aspect ratio with nearest-neighbor scaling. | Keep logical drawing independent of panel resolution. |
| D32 | Offer optional, independently adjustable glow and scanlines, off by default. | Applications can opt into display effects and their costs. |
| D33 | Support compiled assets and validated zero-copy `.a8` views over caller memory. | Allow runtime artwork without embedding file or image decoders in the core. |
| D34 | Use an eight-byte little-endian header and also support explicitly described raw data. | Save metadata overhead when the receiver already knows the format. |
| D35 | Return allocation-free, typed `[[nodiscard]] Result<T>` for recoverable failures. | Distinguish malformed data from programming errors. |
| D36 | Freeze 1.0 features with explicit approval for additions. Allow fixes, performance work and API refinements. | Keep delivery predictable and revisit genuine integration gaps deliberately. |
| D37 | Record decisions, specification, milestones, backlog, audit outcomes and contributor rules before implementation. | Make the plan reviewable and usable across development sessions. |

## Geometry, ownership and rendering

| ID | Approved decision | Rationale |
|---|---|---|
| D38 | Use mutable public geometry fields with helpers such as `center()`, `inset()` and `movedBy()`. Validate geometry when consumed. | Keep common layout operations concise. |
| D39 | Adopt the [validation ranges](SPECIFICATION.md#validation-ranges) with signed 32-bit geometry and compact styling values. | Make invalid inputs predictable across build modes. |
| D40 | Make Canvas move-only with explicit `clone()`. Views are freely copyable and expire on owner destruction or ownership transfer. | Avoid accidental framebuffer copies and stale views. |
| D41 | Retain dirty regions until presentation succeeds. | A failed upload or present must leave the frame eligible for retry. |
| D42 | **RC1, superseded by D62.** Derive widget colors from palette shades and allow role overrides. | Custom palettes provide usable defaults while preserving application control. |
| D43 | Round fractional centered positions down to whole pixels. | Keep odd-sized elements consistently aligned. |
| D44 | Measure the full rendered bounds of Bold text. | Reserve space for expanded strokes. |
| D45 | Fall back to character wrapping for words wider than a line. | Long unbroken identifiers can span lines. |
| D46 | Render ellipses as three ASCII periods (`...`). | Use glyphs available in the built-in font. |

## Asset interpretation

| ID | Approved decision | Rationale |
|---|---|---|
| D47 | Start the `.a8` format at version 1, independent of library releases. | Library upgrades need not change asset files. |
| D48 | **Version 1 only.** Use flag bits 0–1 for depth and bit 2 for the transparency mask. Reserve bits 3–7. | Fit all current layouts in one byte. |
| D49 | Reject assets with any reserved flag set. | Avoid misinterpreting future encodings. |
| D50 | Reject unexpected trailing bytes. | The supplied extent must describe exactly one asset. |
| D51 | Rotate sprites clockwise. | Give positive angles one interpretation across hosts. |
| D52 | Flip first, rotate second and scale last. | Combined transforms have a predictable orientation. |

## Input, releases and migration

| ID | Approved decision | Rationale |
|---|---|---|
| D53 | Represent input events with `std::variant` over strongly typed payloads. | Each event carries the fields its handler needs. |
| D54 | Use a host-provided clipboard interface. | Keep platform APIs out of editing logic. |
| D55 | Support both byte and character limits in text input. | Storage capacity and user-facing limits can differ for UTF-8. |
| D56 | Borrow references to application-owned data providers. | Avoid duplicating data or transferring ownership. |
| D57 | Classify optional display effects as experimental for 1.0. | Allow tuning without committing to a stable effects interface. |
| D58 | Include headers, documentation, examples, license, version information and changelog in release packages. | Consumers can build and review a pinned version offline. |
| D59 | Identify RNET icon encoding by explicit storage format version and migrate legacy icons once. | Both encodings occupy the same space and repeated conversion corrupts pixel order. |
| D60 | Reopen D36 for RGB sprites in 1.0.0-rc.2. Keep RC1 as the baseline. Use 24-bit RGB with optional binary transparency as the only native sprite layout. Resolve theme colors and compact encodings in asset tools or loaders. RNET owns transfer budgets. | Accept three bytes per pixel to simplify drawing and remove color limits. D04 and D48 continue to describe packed source assets only. D59 stays in the separate integration phase. |
| D61 | Approve clipped source-rectangle blitting for RC2 under D36. Keep D40 ownership unchanged. Revisit caller-provided framebuffer storage during the 1.1 display investigation. | Share copying and update tracking for scenery, sprite sheets and offscreen canvases. Reading borrowed pixels does not require borrowing the display buffer. |
| D62 | Reopen D36 for application-owned themes in RC2. Use direct RGB and a per-group WidgetStyle. Keep ramp and blend utilities. Remove Theme, Palette, Shade, Paint and canvas palette state. | Applications select colors and schedule repaints. Different widget groups can share one canvas. Supersedes the color policies in D15, D19 and D42. |
| D63 | Retain AdaptiveRate as an experimental opt-in for RC2. Allow application CPU targets, FPS bounds and sampling intervals (default 2000 ms), runtime changes and recovery after temporary slowdowns. | Applications choose goals, hosts supply measurements and Amber8 recommends a rate without owning the event loop. |
| D64 | Add WidgetMetrics, size queries, explicit toggle rectangles, button text opacities and alignment, and label and button weight to RC2. Preserve existing default pixels and navigation. | Applications can size controls and calculate layouts. Drawing and hit testing share row geometry. |
| D65 | Approve direct Menu navigation for RC2 under D36. Add next(), previous(), first() and last(). Keep press() and handle() as keyboard conveniences. | Applications map their own controls. Amber8 shares wraparound and disabled-item handling across input sources. |
| D66 | Approve a 16-tone target for new themed interfaces, including a neutral white-to-black E Ink showroom theme. Retain the RGB framebuffer and application-owned theme policy (D60–D62). Keep the original eight-entry ramp and packed source assets for compatibility; full RGB/effects and legacy art are deliberate exceptions. | Make an interface designed for slow-refresh reflective displays as testable on LCD as on an E Ink panel, without changing existing sprite encodings or imposing a global render-time quantizer. |
| D67 | Select ANAKRON (native 8×12 monospace bitmap) for the normal RNET-style terminal face, and proportional Atkinson Hyperlegible Next Regular for sustained reading. Retain the original 5×7 Amber8 glyphs for dense status text and compatibility. Use integer-scale terminal strikes and offline-rasterized reading strikes with four-bit coverage; preserve native advances. Keep the existing public typography and widget contracts unchanged. The showroom specimens are the approved face choices, not yet a supported multi-font API. | Preserve the retro terminal character while improving text detail and offering a more comfortable reading face; keep runtime dependencies and display refresh minimal without assuming hardware energy gains. |

Record future approved changes against the affected IDs and reconcile the specification, roadmap and [backlog](BACKLOG.md) together.
