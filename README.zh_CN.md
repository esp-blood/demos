<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood 电路水滴标志">
</p>

<h1 align="center">esp-blood demos</h1>
<p align="center"><strong>用 ESP-IDF 构建和验证 ESP32 上的 Blood 应用。</strong></p>
<p align="center">
  <a href="docs/build.md">构建指南</a> ·
  <a href="docs/architecture.md">架构设计</a> ·
  <a href="https://github.com/esp-blood/esp-blood">SDK</a> ·
  <a href="README.md">English</a>
</p>

首个 [esp-blood](https://github.com/esp-blood/esp-blood) 示例用
[Blood](https://github.com/anomalyco/blood) 和 ESP-IDF 驱动控制 **ESP32-S3 SenseCAP Watcher** 的背光。
转动旋钮调整亮度，按下恢复到 50%。

> **私有预览版。** 主机测试、纯 C 和 Blood 固件构建均已通过。
> 设备启动、显示和输入仍待[真机验证](docs/hardware.md)。

## 无需开发板，先在主机上运行测试

将两个私有仓库克隆到同一个目录下。示例从相邻的 SDK 仓库读取[锁定版本](sdk.rev)。

```bash
git clone https://github.com/esp-blood/esp-blood.git
git clone https://github.com/esp-blood/demos.git
cd demos
```

在 Apple Silicon Mac 上[准备 Blood 0.0.27 和 C 编译器](docs/build.md#host-test)，
然后在仓库根目录执行下面的命令。

```bash
./tools/watcher.sh host
```

预期有 3 项 Blood 测试通过，并出现两次 `Watcher policy passed 82820 direct calls with one callback each`。
同一套测试分别运行纯 C 实现和链接后的 Blood 库，覆盖亮度上下限、极端编码器计数和写入失败。

## Watcher 示例如何工作

FreeRTOS 任务读取旋钮和按键。旋钮每产生一个正向或负向计数，目标亮度随之增减一个百分点。
按下旋钮会将亮度重置为 50%，即使同一次采样也检测到了转动。

```blood
@export("watcher_step")
pub fn step(current: i32, counts: i32, reset: i32) -> i32 needs { Backlight } {
    let next = requested(current, counts, reset != 0)
    if Backlight.write(next) == 0 { next } else { -1 }
}
```

[Blood 亮度策略](examples/watcher/blood/policy.blood)将请求限制在 0–100%。
[控制器](examples/watcher/main/control.c)只保留最近一次成功写入的亮度。
在主机上，[测试程序](tests/watcher/host.c)记录每次写入。
在设备上，[同一回调](examples/watcher/main/main.c)调用屏幕驱动。

### 为什么示例里有 C

Blood 负责亮度计算。目前 `app_main`、输入循环、按键边沿判断和板级驱动调用仍在 C 中。
独立的 C 亮度算法只编入对照版本。[后续计划](docs/architecture.md#language-boundary)将应用循环迁入 Blood。

## 构建 ESP32-S3 固件

按[工具链指南](docs/build.md)准备 ESP-IDF 6.0.2、Xtensa GCC 15.2 和乐鑫 LLVM 20.1.1。
引导脚本会构建基于 Blood 0.0.25 的实验性交叉编译器。
将 `CODECRAFT_ROOT` 指向包含[指定板级参考版本](docs/architecture.md#source-boundaries)的本地 Git 仓库。

```bash
export CODECRAFT_ROOT=/absolute/path/to/codecraft-ai-hardware
./tools/watcher.sh baseline
../esp-blood/tools/bootstrap-compiler.sh
./tools/watcher.sh blood
```

两种固件共用同一份板级配置。每次构建都会打印独立的工作目录，并核对固件镜像与 ELF 是否匹配。
这些命令不会写入设备。

| 想了解的内容 | 从这里开始 |
| --- | --- |
| 镜像大小、任务内存和待验证项 | [构建记录](docs/verification.md) |
| C 头文件与 Blood 静态库如何接入 | [ESP-IDF 集成](https://github.com/esp-blood/esp-blood/blob/27f21a80fb534d83f58b50a0ecbb6b1a64a0c418/esp-idf/blood.cmake) |
| ESP32-S3 之外的芯片和驱动规划 | [esp-rs 能力映射](https://github.com/esp-blood/esp-blood/blob/27f21a80fb534d83f58b50a0ecbb6b1a64a0c418/docs/parity.md) |
| 复现问题或提出变更 | [贡献指南](CONTRIBUTING.md) |

本项目独立开发，参考了 [esp-rs](https://github.com/esp-rs) 的生态设计。
目前适用[私有开发条款](LICENSE.md)。符合条件的原创部分计划在完成审查并获得所有者批准后，
采用 MIT OR Apache-2.0 双许可。
