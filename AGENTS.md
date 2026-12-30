# Agent guide

This private checkout owns esp-blood demos and their hardware evidence. Treat other repositories as read-only
references. Begin with `git status --short --branch` and preserve unrelated edits.
Read [architecture](docs/architecture.md), [build steps](docs/build.md), and the
[hardware procedure](docs/hardware.md) before changing the demo. Update `sdk.rev`
only after reviewing the SDK change. Keep SDK sources in their own repository.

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

## Layer boundaries

- Keep product behavior in Blood. Keep C adapters narrow. Use generated headers,
  fixed-width values, explicit lifetimes, and tested error paths across the ABI.
- Source every hardware claim next to its use. Pin the vendor reference, board
  revision, or measured evidence. Preserve unknowns and investigate conflicts.
- Keep toolchains, SDK caches, generated libraries, images, private logs, and
  secrets outside version control. Review dependency locks before updating them.
- Use [build instructions](docs/build.md). For Blood behavior run host tests.
  For native changes compare the C baseline and Blood image from fresh builds.
  Verify the target and linked symbols. Report skipped or failed stages separately.
- A device write requires current authorization, board identity, revision, and
  confirmed port. Never infer identity from a serial path. Never erase by default.
  Record only sanitized observations with image and source identity.
- Notify the owner when the [release criteria](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/docs/roadmap.md) are met.
  Hardware evidence alone grants no publication rights. See [private terms](LICENSE.md).
