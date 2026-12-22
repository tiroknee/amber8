# Working on Amber8

Keep this repository independent. Obtain explicit approval before changing visibility or publishing a release. Keep machine-specific SSH destinations and identity paths out of tracked files. Treat Phosphor as read-only. Preserve reference/LICENSE and the revision with any derived code. Never edit the snapshot to fix a test. Review any future reference update separately with its manifest and pixel differences.

Keep shared drawing in portable C++17. Pass time, input and seeds explicitly and sequence random draws. Keep SDL3, browser and Pi APIs in host adapters. Use synthetic fixtures only.

Run make test and make benchmark before and after drawing changes. Keep generated files in build/. Never automatically refresh baseline/. Report skipped targets and distinguish render throughput, presentation and physical hardware results.

## Amber8 1.0 development

Read [decisions](docs/DECISIONS.md), [target contracts](docs/SPECIFICATION.md) and [milestones](docs/ROADMAP.md) together. The [audit](docs/API-AUDIT.md) preserves earlier proposals. The current [library guide](docs/API.md) describes implemented calls. Keep planned behavior separate from verified behavior.

The 1.0 feature set is frozen under D36. Fixes, performance work and API refinements remain in scope. Obtain explicit approval to add features and record deferred ideas in the [backlog](docs/BACKLOG.md). Keep RNET independent through the release candidate. Migrate its stored assets only during the separate integration phase.

Use typed geometry and styling, explicit ownership and allocation-free normal drawing. Keep platform APIs out of portable headers. Keep internal and experimental interfaces outside the stable umbrella. Preserve LSB-first assets. Validate external data before accessing it and use typed results for recoverable errors.

Update tests, examples, affected callers and Markdown documentation with each milestone. Verify standalone use and native/WASM parity where applicable. Preserve stable 1.x source and packed asset compatibility, document deprecations and review visual changes explicitly. Record performance differences without imposing unapproved thresholds. Follow the roadmap for packaging and platform validation.
