# Contributing to Amber8

Amber8 is stabilizing the 1.0 API. Bug fixes, performance improvements and documentation corrections are welcome. Discuss new features before implementing them. Check the [roadmap](docs/ROADMAP.md) and [backlog](docs/BACKLOG.md) first.

Keep shared code portable C++17 and platform calls in host adapters. Use synthetic fixtures and keep generated output under `build/`. Leave the pinned Phosphor snapshot and reviewed baselines unchanged.

Run `make test` for native checks and `make test-api` for the standalone consumer. For drawing changes, run `make test` and `make benchmark` before and after the change. Follow the [testing guide](docs/TESTING.md) for browser and device checks.

In your pull request, describe the change, include a regression test where applicable and identify any visual differences. List the checks you ran and any you skipped. Report emulator results separately from physical hardware measurements.
