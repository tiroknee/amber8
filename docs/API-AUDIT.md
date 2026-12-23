# Amber8 public API audit

**Original source review · Amber8 revision `05aa67f` · Outcomes recorded**

## Review outcomes

The [decision record](DECISIONS.md) and [1.0 specification](SPECIFICATION.md) supersede the original recommendations below. The inventory describes the audited revision. The [current guide](API.md) describes today's usage.

| Audit topic | Outcome |
|---|---|
| Supported surface | Accepted in D01. The later decisions expand the portable features. Experimental and internal boundaries remain. |
| Text signatures | Replaced by D02, D07 and D08. Use strong types, geometry and reusable `TextStyle`. Migrate existing callers before 1.0. |
| Fitting | Replaced by D03 and D12. An exact measured width must fit. Use the 11-pixel example below as a regression case. |
| Icon conversion | Replaced by D04 and D34. Migrate RNET to LSB-first once after the candidate. Keep the visual checks below. |
| Includes | Accepted in D05. Recommend the umbrella header and retain individual headers. |
| Verification and sequencing | Expanded in D26–D30. Follow the [roadmap](ROADMAP.md) for milestone order and platform evidence. |

---

## Original audit and recommendations

**Historical material below.** Read “keep” and “proposed” as the initial reviewer's suggestions. Several were superseded during review.

Amber8 can support an RNET display prototype with its existing drawing API. I recommend keeping the current call signatures, documenting a smaller supported surface and proving it with one standalone consumer before committing to 1.0. The main integration risks are icon encoding and text layout.

At the time of this source review, all recommendations were pending. The [library guide](API.md) describes current usage. The [roadmap](ROADMAP.md) tracks packaging and hardware work separately.

## Decisions for review

| Decision | Recommendation | Why |
|---|---|---|
| What should 1.0 support? | Drawing, text measurement, sprites, themes, widgets, fixed menus, invalidation and animation timing | These work independently of a host or application. |
| Should we redesign text calls? | Keep both overloads. Defer a named `TextStyle` until a real screen shows repeated long calls. | Existing calls stay valid. A third overload adds another way to express the same layout. |
| How should text fit? | Keep today's full-cell fit. Document it and test exact boundaries before adding another mode. | Changing it silently could alter button labels and Bold clipping. |
| Who converts station icons? | RNET should adapt its stored format at the display boundary. Keep Amber8 packing unchanged. | Existing RNET data and generated Amber8 assets each have established layouts. |
| Which parts can still change? | Keep adaptive rate control, the pixel editor and SDL3 experimental. Treat the browser showroom as an example. | The first two encode specific workload and editor choices. Host APIs need independent validation. |
| How should applications include Amber8? | Add an optional `<amber8/amber8.hpp>` for supported portable features. Keep individual includes. | A single entry point makes the supported set easy to discover without pulling in SDL3 or the editor. |

## Two cases to settle before RNET integration

### 1. Identical icon sizes can hide different pixels

RNET's `src/icons.js` reads the first pixel from the **high** two bits. [Sprite](../include/amber8/sprite.hpp) reads it from the **low** two bits. Both unmasked 16×16 two-bit images occupy 64 bytes. Copying those bytes directly reverses each group of four pixels.

| Synthetic row fragment, left to right | RNET byte | Amber8 byte |
|---|---|---|
| 0, 1, 2, 3 | `00 01 10 11` = `0x1B` | `11 10 01 00` = `0xE4` |

**Proposed check.** Convert once when loading or changing an icon. Verify all 256 possible byte values round-trip and draw an asymmetric fixture in both themes. Preserve the saved bytes. Keep transport and identity rules in RNET.

Check appearance separately. RNET skips level zero and uses 33%, 66% and 100% opacity for the other levels. Amber8's unmasked sprite paints level zero black and selects ramp entries 0, 2, 5 and 7. For fidelity on a uniform background, use a derived mask for zero and a custom ramp blended against that background. Test selected and inverted icons too. A varying background needs per-pixel blending for exact parity.

The [pixel editor](../examples/pixelart/pixel_editor.hpp) uses a masked three-bit icon occupying 128 bytes. Defer generalizing the editor until RNET needs shared editing. Displaying station icons requires no editor changes.

### 2. Measured width and fitting answer different questions

At 1× with default spacing, [font::width](../include/amber8/utf8.hpp) drops the last ASCII spacing column. `fit` reserves it. These examples follow from the source.

| Expression | Current result | Implication |
|---|---|---|
| `font::width("AB")` | 11 | Centering uses this width. |
| `font::fit("AB", 11)` | `"A"` | Only one complete six-column cell fits. |
| `font::fit("AB", 12)` | `"AB"` | Both cells fit. |

**Recommendation.** Document `fit` as a borrowed UTF-8 prefix measured in unscaled cells with default spacing. Specify the available budget in unscaled pixels. For a 2× label, divide the pixel budget by two first. Reserve full cells when clearing Bold text. Keep line wrapping and chat layout in RNET. If custom spacing is needed, extend fitting and measurement together.

## Interface inventory

The following tables cover the 13 library headers and two SDL3 headers. Names are in `amber8` unless qualified. Entries list current members, with proposed support in the last column. **Keep** means a candidate for source compatibility in 1.x. **Experimental** permits revision. **Internal** means applications should avoid depending on it even when visible from a header.

### Drawing and text

| Header | Current surface | Proposed treatment |
|---|---|---|
| [color.hpp](../include/amber8/color.hpp) | `Color`, `ink`, `background`, `Ramp`, `ramp`, `blend` | **Keep.** Specify 0x00RRGGBB, eight ramp entries, rounding and opacity endpoints. |
| [canvas.hpp](../include/amber8/canvas.hpp) | `Canvas(width, height)`, `width`, `height`, mutable and const `data` | **Keep.** Document contiguous row-major storage, default 640×360, allocation at construction and full-buffer copies. Treat the pointer as borrowed. Reacquire after assignment or move. |
| [canvas.hpp](../include/amber8/canvas.hpp) | `clear`, `pixel`, `rect`, `line`, both `text` overloads | **Keep.** Preserve clipping, inclusive line endpoints, label-first arguments, Regular default and explicit weight. Document no-op cases and the units of spacing and scale. |
| [bold.hpp](../include/amber8/bold.hpp) | `font::Weight::{Regular, Bold}` | **Keep** the enum. **Internal** for all of `font::detail`, including stroke generation. |
| [utf8.hpp](../include/amber8/utf8.hpp) | `font::width`, `height`, `fit` | **Keep.** Document the distinction above, the seven-row minimum height, descenders, mixed glyph heights, fallback and ignored presentation selectors. |
| [utf8.hpp](../include/amber8/utf8.hpp) | `font::decode`, `lookup`, `selector`, `advance`, `units` | **Internal.** Keep decoding behavior testable through rendered text. Avoid exposing table pointers as an application dependency. |
| [font.hpp](../include/amber8/font.hpp) and [symbols.hpp](../include/amber8/symbols.hpp) | `font::chars`, `glyph`, `Symbol{code, offset, width, height}`, `rows`, `symbols`, `catalog` | **Internal.** Preserve the finalized font. The showroom and tests inspect these tables. Their order, offsets and storage should remain changeable. |

### Graphics and controls

| Header | Current surface | Proposed treatment |
|---|---|---|
| [sprite.hpp](../include/amber8/sprite.hpp) | `Sprite<W,H,Bits,Masked>`, `depth`, `count`, `bytes`, `data`, `at`, `shade`, `draw` | **Keep.** Preserve packed data and generated headers. `bytes` counts only the color plane. Use `data.size()` for total storage. Document the optional mask and the −1 result for transparent or out-of-bounds reads. |
| [widgets.hpp](../include/amber8/widgets.hpp) | `Theme{paper, text, accent, muted, track}`, `phosphor`, `amber`, `ice` | **Keep.** Preserve aggregate field order for custom themes. |
| [widgets.hpp](../include/amber8/widgets.hpp) | `Widgets{canvas, theme}`, `label`, `button`, `meter`, `toggle` | **Keep.** Canvas is borrowed and theme copied. Document coordinates-first calls, fixed dimensions, disabled focus behavior and meter clamping. Avoid renaming to match Canvas. |
| [menu.hpp](../include/amber8/menu.hpp) | `Key`, `Action`, `Item{title, enabled}`, `Menu<N>(items)`, `selected`, `press`, `row`, `list` | **Keep.** Preserve wraparound, disabled-item skipping and sentinel N for no selection. Titles borrow storage even after items are copied. Use fixed menus for commands. Keep changing conversation lists in RNET. |
| [pixel_editor.hpp](../examples/pixelart/pixel_editor.hpp) | `PixelEditor(initial)`, `Icon`, `Command`, `left`, `top`, `cell`, `sprite`, `canUndo`, `endStroke`, `replace`, `apply`, `press`, `drag`, `draw` | **Experimental.** Keep its 640×360 layout and commands opt-in. The host owns save, load and export. |

### Timing and presentation

| Header | Current surface | Proposed treatment |
|---|---|---|
| [invalidation.hpp](../include/amber8/invalidation.hpp) | `Invalidation`, `invalidate`, `consume` | **Keep.** Initially dirty, repeated requests coalesce, same-thread use. The host dispatches incoming events to that thread. |
| [animation.hpp](../include/amber8/animation.hpp) | `Animation`, `start`, `setRate`, `stop`, `running`, `waitMs`, `tick` | **Keep.** Host supplies monotonic milliseconds. Specify 1–1000 FPS clamping, −1 for no deadline, zero for due, skipped stale samples and one final sample on completion. |
| [adaptive.hpp](../include/amber8/adaptive.hpp) | `AdaptiveRate(budgetPct, refreshHz)`, `fps`, `budget`, `observe` | **Experimental.** Keep host-supplied wall time, CPU time and frame counts. Leave calibration thresholds and the current 60 FPS ceiling open to tuning. |
| [display.hpp](../backends/sdl3/display.hpp) | `sdl::translate`, `viewport`, `Display(name,w,h,scale,fullscreen,sync)`, `handle`, `output`, `reset`, `upload`, `clear`, `compose`, `present` | **Experimental.** Document borrowed SDL handles and exceptions. A partial upload expects a full-frame pointer and an in-bounds rectangle. Validate bounds before pointer arithmetic before promising a stable adapter. |
| [display.hpp](../backends/sdl3/display.hpp) | `sdl::require`, public `Display` counters `uploads`, `uploadedPixels`, `presents` | **Internal** error helper. **Experimental** counters. Prefer read-only statistics if promoted. Present calls count submissions and cannot establish physical refresh. |
| [input_wait.hpp](../backends/sdl3/input_wait.hpp) | `sdl::InputWait(enabled)`, `next` | **Experimental.** Linux KMSDRM optimization with SDL fallback. Keep device handling out of the core. |

The [web showroom](../examples/showroom/web/) is an application using WebAssembly. Its JavaScript and exports carry no proposed compatibility promise. RNET can keep its existing browser-facing functions and implement them using the portable core.

## Proposed verification before a release candidate

1. **Prove independence.** Copy only the supported distribution with its license and revision attribution into a clean directory under `build/`. Compile each public header alone under C++17, link two translation units and compile each guide example with its stated setup. Exclude the reference snapshot, showroom and SDL3 from this consumer.
2. **Exercise one synthetic RNET screen.** Render a menu, a mixed-case Bold label and an asymmetric station icon. Change focus and theme, then verify an idle cycle does no painting. Compare native and WASM pixels. Keep the existing reference and baselines frozen.
3. **Check contracts.** Cover the fit boundaries and icon conversion above, clipped drawing, zero scale, masked sprite sizes, all-disabled menus and late animation ticks. Reuse existing tests where they already cover a case. Keep RNET conversion tests in RNET.
4. **Check regressions.** Run `make test` and `make benchmark` before and after drawing changes. Run the relevant [platform checks](TESTING.md) and record skips. Report headless throughput, SDL submissions and physical display evidence separately.
5. **Publish the support list internally.** Update the guide, add version information and a changelog, then trial a pinned release candidate in RNET. For 1.x, preserve documented source calls and packed asset formats. Review pixel changes explicitly. Exclude binary ABI, internal tables, experimental features and host timing from that promise.

**Suggested first implementation after review:** add the standalone consumer checks against the existing headers. That establishes a baseline before introducing the convenience header or changing any interfaces.
