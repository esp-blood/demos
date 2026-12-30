# Agent guide

This checkout owns application examples and their validation records.
Begin with `git status --short --branch` and preserve unrelated edits.

## Scope and validation

Read [architecture](docs/architecture.md), [build steps](docs/build.md)
and the [hardware procedure](docs/hardware.md). Pin esp-hal in `sdk.rev`,
esp-bsp in `bsp.rev` and the optional adapter in `idf.rev`. Test the shared
SDK revision against the BSP pin. Keep reusable drivers upstream.
Use host Blood 0.0.27 and the esp-tools revision selected by the pinned
SDK's `tools.rev` as shown in the [README](README.md). Run
`esp run tools/ci/check`, `esp deps test`, `esp run tools/uart test`
and the relevant [native checks](docs/ci.md).
For ESP-IDF control changes, rebuild both variants, inspect the target and
linked symbols, then run the comparison fixtures.

## Work in small verified steps

Follow the [pstack feature playbook](https://github.com/cursor/plugins/blob/af458a9b16b38f5777f6961c27cd628910380dfa/pstack/skills/poteto-mode/playbooks/feature.md)
within the owner's authorization.

1. Write the acceptance check first. Identify prerequisites, independent tasks,
   shared writes, and the smallest change each reviewer can verify.
2. Separate compiler, SDK, board, application, and test changes. Assign a
   single owner to shared build configuration and dependency locks.
3. Run the smallest relevant checks. Review the actual product of each stage.
   Record design decisions and their evidence in `docs/decisions.tsv`.
4. Review staged changes. Use the [commit rules](CONTRIBUTING.md). Use English
   for all commit messages, source, and engineering documents. Keep the two
   README files in sync. Only commit authorized work.
5. Stop at local review while private. Never push, post an issue, open a public
   PR, change visibility, or publish without explicit authorization.

Keep private logs, toolchains, binaries and device identifiers out of Git.
Separate host, build, emulation and physical observations. Device operations
need explicit current authorization and a confirmed target and interface.
Never erase by default. Follow the [private terms](LICENSE.md).
