# Amber8 1.0 decision record

The choices below were approved during design review. The [specification](SPECIFICATION.md) defines the target contracts. The [roadmap](ROADMAP.md) gives the delivery order. The [audit](API-AUDIT.md) records the earlier alternatives. Numbers follow the discussion so later reviews can refer to a decision directly.

## Public contract

| ID | Approved decision | Rationale |
|---|---|---|
| D01 | Stabilize drawing, typography, sprites, widget styling, widgets, menus, invalidation and animation timing. Support SDL3 Display and input translation under D74. Keep adaptive rate, pixel editor, Effects, its Display overload and event waiting experimental. Keep font tables, decoder and rendering helpers internal. | Applications need dependable drawing operations while tuning and storage can evolve. |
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

## RC4 rendering and display

Discussion decisions 1–22 map to D68–D89 in order. See the [consolidated API review](RC4-API.md) for approved target declarations and the [milestones](ROADMAP.md#rc4-milestones) for validation. Approval of scope does not establish implementation or graduation.

| ID | Review | Area | Approved decision |
|---|---|---|---|
| D68 | 1 | Scope | Reopen D36 for RC4 rendering performance, SDL3 display ownership and external consumer validation. Keep GPU layers, alternate backends and borrowed framebuffer storage for 1.1 investigation. |
| D69 | 2 | Canvas | Automatically accelerate large clipped translucent fills with exact channel tables. Measure both table sizes and crossover costs. Preserve public calls, pixels, dirty bounds and allocation behavior. |
| D70 | 3 | Renderer | Offer Automatic with validated platform preferences and SDL fallback, SystemDefault and explicit OpenGLES2, OpenGL or Software. Report actual selection and fail unsupported explicit choices. |
| D71 | 4 | Textures | Internally tune format and access independently. Preserve nearest sampling, disabled blending, partial updates and full recovery. No public texture knobs. |
| D72 | 5 | Scaling | Keep integer fit and logical minimum defaults. Allow proportional fit and independent downscaling. Share the viewport with input. |
| D73 | 6 | Ownership | Display manages window, renderer, texture and presentation. Support Canvas and opt-in Effects. Preserve manual calls. Applications own events, clocks and pacing. |
| D74 | 7 | Stability | Approved at [M7](RC4-VALIDATION.md) after Sound Rescue integration. Display and SDL3 input translation have 1.x source compatibility in the optional SDL3 package. Keep event waiting, AdaptiveRate and Effects experimental. |
| D75 | 8 | Consumer | Require independent Sound Rescue migration against the package for RC4. Target 30 FPS without quality or gameplay cuts. Review shortfalls individually. |
| D76 | 9 | Blend experiments | Investigate equal-color reuse and combined blending separately. Preserve each rounding step. Require approval for new APIs. Keep weather in Sound Rescue. |
| D77 | 10 | Benchmarks | Adopt repeated isolated and combined trials for RC4 and future releases. Preserve raw results and investigate regressions without arbitrary cutoffs. |
| D78 | 11 | Events | Cooperatively process display events, exposure, minimization, restore and reset. Applications retain raw events and decide when to redraw. |
| D79 | 12 | Failures | Bound recovery, retain pending changes on failure and use typed errors for new recoverable operations. Preserve existing throwing calls. |
| D80 | 13 | VSync | Support disabled, enabled and adaptive requests at startup and runtime. Default new options to disabled. Report actual state and unsupported modes. |
| D81 | 14 | Effects | Present optional portable effects with correct damage expansion. No filtering or extra effects buffer when disabled. Retain D57. |
| D82 | 15 | Diagnostics | Expose read-only configuration and counters. Opt into detailed timings. No mandatory logging or overlays. |
| D83 | 16 | Uploads | Choose partial, merged or full uploads by measured cost. Reuse valid textures on exposure. Keep manual uploads. |
| D84 | 17 | Density | Separate logical, initial window and physical output sizes. Default high DPI on with opt-out. Update scaling and coordinates across displays. |
| D85 | 18 | Fullscreen | Use desktop borderless fullscreen at startup or runtime. Preserve desktop mode and restore window geometry where possible. Defer exclusive modes. |
| D86 | 19 | SDL lifetime | Balance each Display's video reference across success and failure. Support multiple windows and application initialization. Never globally shut down SDL. |
| D87 | 20 | Input | Offer Display-aware event translation. Preserve keyboard semantics, outside release cancellation, raw events and standalone helpers. |
| D88 | 21 | Headers | Add optional amber8/sdl3.hpp for the supported SDL3 surface. Preserve old paths, standalone C++17 headers and SDL-free Core. |
| D89 | 22 | Delivery | Follow M1–M8 with consolidated contract review before implementation, benchmark reviews, separate API approvals, graduation review and separate publication approval. |

### Final RC4 API review

| ID | Refines | Approved contract |
|---|---|---|
| D90 | D79 | Direct construction throws. New recoverable operations return DisplayResult. Only Failed evaluates false. Applied, Presented, Unchanged and Deferred are distinct successful outcomes. |
| D91 | D70, D72, D80, D84 | New defaults use logical window size, integer fit, no optional downscaling, high DPI, windowed mode, Automatic, disabled VSync and no timings. Legacy construction retains SystemDefault. |
| D92 | D73, D74, D81 | One active automatic presenter per Canvas. Explicitly invalidate on handoff. Independent pairs can coexist. Canvas and Effects remain caller-owned. The Effects overload stays experimental. |
| D93 | D82 | Read-only configuration and statistics snapshots. Enable 64-bit cumulative counters by default. Opt into cumulative nanoseconds with collectTimings. Otherwise report unavailable durations without clock calls. Keep no sample history. |

Record future approved changes against the affected IDs and reconcile the specification, roadmap and [backlog](BACKLOG.md) together.

## 1.0 typography revision (D94–D100)

The owner approved reopening D36 for typography, one TrueType solution, required SDL3 and SDL3_ttf, runtime sizes, curated weights and configurable fallback. The remaining choices below were delegated. These supersede conflicting D01, D02, D67 and packaging assumptions for the next build. Historical RC results still describe their original binaries.

| ID | Decision |
|---|---|
| D94 | Use SDL3_ttf 3.2.2 or newer with FreeType and HarfBuzz. Keep SDL declarations in compiled code. Preserve C++17 drawing calls and separate display ownership. No parallel bitmap font engine. |
| D95 | Convert Amber8 Pixel, Symbols and ANAKRON to outlines. Cache native Pixel and Symbol coverage from SDL3_ttf once for exact integer scaling, original spacing, descenders and the existing bold filter. Use Atkinson Next 400, 450 and 650 and Mono 520 and 700 as the initial curated set. RNET still owns its roles. |
| D96 | Faces own their resources. Styles borrow a face. Explicit layouts own cached coverage and positions. Setup, shaping and editing can allocate. Repainting prepared labels and ordinary Pixel drawing after warm-up must not allocate. No unbounded global label cache. |
| D97 | Use SDL3_ttf measurements, shaping, wrapping and cluster positions. Keep UTF-8 byte offsets. Amber8 owns alignment, clipping, overflow, selection, mixed runs and palette treatment. Use native advances and kerning for reading. Keep the Pixel compatibility grid and whole-pixel positioning. |
| D98 | Use a common baseline for mixed runs. Preserve the existing top anchor. Use full alpha by default, with opt-in 16-tone output. Preserve user text. Offer explicit font fallback and a visible replacement. No claim of complete bidi editing. |
| D99 | Widgets inherit a face from their style, with local overrides. Preserve old dimensions and pixels by default. Prefer cached labels in games. Keep RNET adoption independent. |
| D100 | Validate native, browser and Pi builds separately. Compare pixels and performance to unchanged fixtures. Keep ARM32 support. Physical readability, cold starts and presentation remain release checks. Publication requires separate approval. |

The owner designated the validated typography work as 1.0.0-rc.5. The shared runtime investigation remains separate.
