# Working on Amber8

Keep this repository independent and private. Treat Phosphor as read-only. Preserve reference/LICENSE and the revision with any derived code. Never edit the snapshot to fix a test. Review any future reference update separately with its manifest and pixel differences.

Keep shared drawing in portable C++17. Pass time, input and seeds explicitly and sequence random draws. Keep SDL3, browser and Pi APIs in host adapters. Use synthetic fixtures only.

Run make test and make benchmark before and after drawing changes. Keep generated files in build/. Never automatically refresh baseline/. Report skipped targets and distinguish render throughput, presentation and physical hardware results.
