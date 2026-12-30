# Release license review

[Current terms](../LICENSE.md) apply during development. This list records upstream
inputs and work required for a public release. A tool's license alone cannot
establish which runtime code or data appears in firmware.

| Input | Use and review |
| --- | --- |
| [esp-rs](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/docs/parity.md) | Design and capability reference. Track files and authors individually if a later change imports code. |
| [Blood host](https://github.com/anomalyco/blood/releases/tag/v0.0.27) and [experimental compiler](https://github.com/mutatrum/blood/tree/8521d2dbd97fa33a1e9e7880b8ab32edcc11819b) | Inspect MIT terms, embedded runtime, standard library, THIRD-PARTY-NOTICES and Unicode data for the exact build. Retain applicable notices. |
| [CodeCraft Watcher](https://github.com/Links17/codecraft-ai-hardware/tree/e9305c779f520c05e86f51ff16dcbaf0073dd83d/devices/sensecap-watcher/targets) | External Apache-2.0 BSP and defaults. Preserve file headers, the source LICENSE and applicable NOTICE entries including adapted hardware references. Record modifications. |
| [ESP-IDF](https://github.com/espressif/esp-idf/tree/v6.0.2) | Review each linked SDK component, submodule, managed component and any vendor binary separately. Use the dependency lock and linker map. |
| [Espressif LLVM](https://github.com/espressif/llvm-project/releases/tag/esp-20.1.1_20250829) and GNU tools | External build tools. Identify linked runtime objects, exceptions, C library terms, and any obligations before distributing binaries. |
| [pstack](https://github.com/cursor/plugins/tree/af458a9b16b38f5777f6961c27cd628910380dfa/pstack) | Process reference. No plugin files bundled. |

## Checked inputs for the Watcher build

The [component lock](../examples/watcher/dependencies.lock) identifies
[esp_lcd_spd2010 1.0.2](https://github.com/espressif/esp-iot-solution/tree/1f855ac00e3fdb33773c8ba5893d4f98f1d9b576/components/display/lcd/esp_lcd_spd2010)
and [cmake_utilities 0.5.3](https://components.espressif.com/components/espressif/cmake_utilities/versions/0.5.3).
Both installed packages contain an Apache-2.0 `license.txt` with SHA-256
`cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30`.
The Watcher sources retain their upstream notices in the external checkout.
Check runtime objects and all remaining dependencies before distribution.

The [native build](native.md) stages a table from the exact Espressif panel
source. Review the embedded data, credits and changes before redistribution.
The repository excludes vendor source, generated tables and firmware images.

## Before a public license change

1. Map each distributed file to its origin, version, hash, copyright holders,
   license, notices, and changes. Include generated inputs, assets, and binaries.
2. Review source and firmware separately. Exclude unresolved inputs. Ensure a
   fresh checkout can obtain permitted external dependencies independently.
3. Check contributor rights and record written approval from the project owner.
4. Only after approval, replace the private notice with a dual-license statement,
   add complete [MIT](https://spdx.org/licenses/MIT.html) and
   [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0.txt) texts, set the
   correct copyright holder, and identify original files with SPDX expressions.
   Keep third-party identifiers and notices intact.
5. Rebuild, audit history and archives for private material, then ask the owner
   for an explicit publication action. A successful audit leaves visibility unchanged.
