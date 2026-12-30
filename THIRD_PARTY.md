# Application inputs

The native application and the optional ESP-IDF comparison use
different build inputs. Review the notices for the selected profile
before distributing a built application.

## Optional SPD2010 panel data

The native display build reads
[esp_lcd_spd2010.c 1.0.2](https://github.com/espressif/esp-iot-solution/blob/1f855ac00e3fdb33773c8ba5893d4f98f1d9b576/components/display/lcd/esp_lcd_spd2010/esp_lcd_spd2010.c)
from a user-supplied local file. Copyright 2023 Espressif Systems
(Shanghai) CO LTD, [Apache-2.0](LICENSE-APACHE).

The generator repacks the initialization commands into 408 indexed
Blood records for RGB565. Neither the vendor file nor the generated
table ships in the source tree. The resulting display firmware does
contain the 2,856-byte stream. Include this attribution, the change
description, the [component license](https://github.com/espressif/esp-iot-solution/blob/1f855ac00e3fdb33773c8ba5893d4f98f1d9b576/components/display/lcd/esp_lcd_spd2010/license.txt)
and applicable notices with any distribution containing that data.

## ESP-IDF comparison

The comparison build stages selected headers, source files and display
defaults from the [CodeCraft Watcher BSP](https://github.com/Links17/codecraft-ai-hardware/tree/e9305c779f520c05e86f51ff16dcbaf0073dd83d/devices/sensecap-watcher/targets).
Copyright (c) 2026 CodeCraft AI Hardware contributors, Apache-2.0.
Preserve the original file notices, [license](https://github.com/Links17/codecraft-ai-hardware/blob/e9305c779f520c05e86f51ff16dcbaf0073dd83d/LICENSE)
and applicable [NOTICE](https://github.com/Links17/codecraft-ai-hardware/blob/e9305c779f520c05e86f51ff16dcbaf0073dd83d/NOTICE)
entries with redistributed material.

The comparison uses [ESP-IDF 6.0.2](https://github.com/espressif/esp-idf/tree/7101770dc6db2667b3c477cc31365dd1acd6db4e),
the Espressif SPD2010 component 1.0.2 and
[cmake_utilities 0.5.3](https://components.espressif.com/components/espressif/cmake_utilities/versions/0.5.3).
Both managed components carry [Apache-2.0](LICENSE-APACHE) license files.
Check the exact dependency lock and linked objects for each build.

## Build tools and firmware

The [Blood host compiler](https://github.com/anomalyco/blood/releases/tag/v0.0.27)
and [experimental target compiler](https://github.com/mutatrum/blood/tree/8521d2dbd97fa33a1e9e7880b8ab32edcc11819b)
are external inputs. Both carry the MIT notice of Anomaly, copyright
2026. Keep each tool's own license, third-party notices and Unicode
terms with any redistribution of that tool.

This source package excludes prebuilt tools, ROM files and firmware.
For a binary distribution, check the actual linked objects and embedded
data, including any compiler runtime, standard library and vendor code.
Keep the applicable license texts, modification notices and attribution.
