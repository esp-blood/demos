# esp-blood demos · ESP32-S3 SenseCAP Watcher 示例

[English](README.md) · [版本说明](RELEASE_NOTES.md) · [架构设计](docs/architecture.md) · [CI](docs/ci.md)

[原生 Blood 示例](examples/watcher-native/main.blood)从 SPI 闪存直接启动，在 ESP32-S3 CPU0 上运行，无需 ESP-IDF。
转动滚轮或拖动滑块可调节屏幕亮度。短按滚轮可恢复到 50% 亮度。点按红色水滴可听到两个音符。

> **v0.1.0-alpha · 仅发布源码。** [操作员实测](docs/watcher-validation.md#operator-check-after-the-tool-migration)
> 在一台 PCB 版本未知的标准版 Watcher 上确认了上述交互。Watcher Plus、其他 PCB 版本和全天稳定性尚未验证。

## 无需硬件，先运行示例测试

在 Apple Silicon Mac 上准备 Bash、Git 和 Xcode 命令行工具。
首次配置时，请在空目录中克隆以下仓库的发布版本。示例将[芯片 HAL](https://github.com/esp-blood/esp-hal)
版本锁定在 [sdk.rev](sdk.rev)，将[板级驱动](https://github.com/esp-blood/esp-bsp)版本锁定在 [bsp.rev](bsp.rev)。
该 SDK 的 `tools.rev` 指定 [esp-tools](https://github.com/esp-blood/esp-tools) 版本。

```bash
set -eo pipefail
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-hal.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-bsp.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-tools.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/demos.git
cd demos
git -C ../esp-hal switch --detach "$(cat sdk.rev)"
git -C ../esp-bsp switch --detach "$(cat bsp.rev)"
git -C ../esp-tools switch --detach "$(cat ../esp-hal/tools.rev)"
```

在 SDK 根目录下安装[主机版 Blood 0.0.27](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/build.md#prepare-a-clean-cache)。
若安装在 SDK 缓存之外，请将 `BLOOD` 设为可执行文件的绝对路径。
若复用现有仓库，请确保 esp-tools 工作区干净且版本与指定提交一致。
每次打开终端后，在 demos 根目录执行以下命令。

```bash
set -eo pipefail
export ESP_BLOOD_CACHE="${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}"
export BLOOD="${BLOOD:-$ESP_BLOOD_CACHE/blood-host/blood}"
export ESP_BLOOD_ROOT="$PWD/../esp-hal"
export ESP_BLOOD_BSP_ROOT="$PWD/../esp-bsp"
tools_rev=$(git -C "$ESP_BLOOD_ROOT" show "$(cat sdk.rev):tools.rev")
test "$(git -C ../esp-tools rev-parse HEAD)" = "$tools_rev"
export ESP="$PWD/../esp-tools/bin/esp"
export PATH="${ESP%/*}:$PATH"
esp deps test
./tests/watcher-native/run.sh
```

第一项测试用模拟的 Git 归档检查依赖选择。[应用测试](tests/watcher-native/run.sh)覆盖 24 组场景，
并将 102 帧 RGB565 图像的摘要与基准值比对。这些图像覆盖主屏幕和从 0% 到 100% 的每一级亮度。

## 构建独立启动的 Watcher 镜像

[原生构建工具](docs/native.md#build)从本地 Git 仓库导出锁定的 SDK 和 BSP 提交。
两个仓库都必须包含相应的提交，且 BSP 与示例锁定的 SDK 必须一致。
若仓库位于其他位置，请调整上面的环境变量。

1. [安装独立工具链](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/standalone.md#prepare-the-tools)。
   若缓存中已有主机版 Blood，请从安装乐鑫 LLVM 的步骤继续手动配置。自动安装工具需要全新的缓存目录。
2. 将 [`PANEL_SOURCE`](https://github.com/esp-blood/esp-bsp/blob/v0.1.0-alpha/docs/watcher-panel.md#optional-startup-input-and-host-replay)
   设为指定版本的乐鑫 SPD2010 文件的绝对路径。构建工具仅提取初始化数据，不编译厂商的 C 驱动。
3. 在同一终端中返回 demos 根目录，使用空目录存放构建结果。

```bash
out=$(mktemp -d)
esp run tools/native --panel-source "$PANEL_SOURCE" "$out"
```

构建工具离线核对 `watcher.elf` 和 `watcher.bin`，并输出两个文件的 SHA-256 摘要。
这些命令均不会访问设备。

**写入偏移零处会覆盖引导程序，原有 OTA 流程将失效。** 真机镜像面向 ESP32-S3 芯片版本 v0.2、32 MiB 闪存。
尚未验证恢复出厂固件的流程。写入前请阅读[镜像与恢复限制](docs/native.md#image-and-recovery)，
确认目标设备、串口和写入授权。
请勿将 QEMU 镜像写入真机。

## 继续探索

| 目标 | 指南 |
| --- | --- |
| 体验触控、电池供电保持、调光和提示音 | [交互说明](docs/native.md#what-to-try) |
| 用独立 RAM 程序检查 PSRAM 或麦克风音量 | [诊断程序](docs/native.md#standalone-diagnostics) |
| 在 CPU0 上运行两个协作式任务 | [运行时与内存分配器](docs/watcher-runtime.md) |
| 在 ESP-IDF 下对比 Blood 与 C | [可选构建](docs/build.md)和[历史结果](docs/verification.md) |

只有可选的 Blood 对照固件需要 [esp-idf 适配器](https://github.com/esp-blood/esp-idf)，版本由 [idf.rev](idf.rev) 指定。
若适配器不在 `../esp-idf`，请设置 `ESP_BLOOD_IDF_ROOT`。

## 许可

原创源码采用 [MIT OR Apache-2.0 双许可](LICENSE.md)。分发源码时请排除固件、屏幕初始化数据和设备日志。
另请参阅[第三方声明](THIRD_PARTY.md)和[分发条款](docs/licensing.md)。
