# esp-blood demos

<a href="README.md">English</a> · [版本说明](RELEASE_NOTES.md) · [CI](docs/ci.md) · [架构设计](docs/architecture.md)

**在 ESP32-S3 SenseCAP Watcher 上运行原生 Blood 应用。**
[应用](examples/watcher-native/main.blood)从 SPI Flash 直接启动，在 CPU0 上运行，无需 ESP-IDF。
转动滚轮或拖动亮度条可调光，短按滚轮恢复到 50%，点红色水滴播放两音提示。
[板级驱动](https://github.com/esp-blood/esp-bsp)和[芯片 HAL](https://github.com/esp-blood/esp-hal)分别维护在独立仓库中。

> **v0.1.0-alpha · 私有源码预览版。** [历史真机测试](docs/watcher-validation.md)
> 仅覆盖一台 PCB 版本未知的标准版 Watcher。尚无全天稳定性结论，也未验证 Watcher Plus。

## 无需硬件，先运行示例测试

在 Apple Silicon Mac 上准备 Bash、Git、Python 3.12、C 编译器和
[Blood 0.0.27](https://github.com/esp-blood/esp-hal/blob/main/docs/build.md#prepare-a-clean-cache)。
将以下私有仓库克隆到同一目录下。已有的仓库可直接复用。

```bash
git clone https://github.com/esp-blood/esp-hal.git
git clone https://github.com/esp-blood/esp-bsp.git
git clone https://github.com/esp-blood/demos.git
cd demos
export ESP_BLOOD_ROOT="$PWD/../esp-hal"
export ESP_BLOOD_BSP_ROOT="$PWD/../esp-bsp"
python3 tests/tools/check-dependencies.py
./tests/watcher-native/run.sh
```

第一项测试用模拟的 Git 归档检查依赖处理。第二项覆盖 24 组应用场景，
并将连续 102 帧 RGB565 图像的摘要与基准值比对。

## 构建独立启动的 Watcher 镜像

[原生构建](docs/native.md#build)从本地仓库读取 [sdk.rev](sdk.rev) 和 [bsp.rev](bsp.rev)
指定的提交。两个仓库都必须包含相应的提交，且 BSP 与示例锁定的 SDK 必须一致。
若仓库位于其他位置，请调整上面的环境变量。

[安装独立工具链](https://github.com/esp-blood/esp-hal/blob/main/docs/standalone.md#prepare-the-tools)，
并[设置 `PANEL_SOURCE`](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-panel.md#optional-startup-input-and-host-replay)
指向指定版本的乐鑫 SPD2010 文件。该文件仅提供初始化数据。保留当前终端环境并返回 demos 根目录。

```bash
out=$(mktemp -d)
python3 tools/build-watcher-native.py --panel-source "$PANEL_SOURCE" "$out"
esptool --chip esp32s3 image-info "$out/watcher.bin"
```

构建脚本离线生成并验证 `watcher.elf` 和 `watcher.bin`。这些命令不会写入设备。
**将真机镜像写入偏移零处会覆盖引导程序。** 操作前请阅读[恢复限制](docs/native.md#image-and-recovery)。
请勿将 QEMU 镜像写入真机。

## 继续探索

| 目标 | 指南 |
| --- | --- |
| 体验触控、电池供电保持、调光和提示音 | [交互说明](docs/native.md#what-to-try) |
| 用独立 RAM 程序检查 PSRAM 或麦克风音量 | [诊断程序](docs/native.md#standalone-diagnostics) |
| 在 CPU0 上执行双任务检查 | [运行时与内存分配器](docs/watcher-runtime.md) |
| 在 ESP-IDF 下对比 Blood 与 C | [可选构建](docs/build.md)和[历史结果](docs/verification.md) |

只有可选的 Blood 对照固件需要 [idf.rev](idf.rev) 锁定的 [esp-idf 适配器](https://github.com/esp-blood/esp-idf)。
若适配器不在 `../esp-idf`，请设置 `ESP_BLOOD_IDF_ROOT`。

## 许可

当前适用[私有条款](LICENSE.md)。符合条件的原创部分计划采用 `MIT OR Apache-2.0` 双许可，
尚待所有者确认。源码分发包不包含固件、屏幕初始化数据或设备日志。
