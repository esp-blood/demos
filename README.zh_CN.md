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
转动旋钮调整亮度，按下恢复到 50%。启动顺序、画面、输入循环和出错处理都由 Blood 决定。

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

预期有 6 项 Blood 单测通过。[主机测试](tests/watcher/host.c)用同一组模拟硬件事件分别检查
Blood 应用和 C 对照版，覆盖启动失败、图案绘制、输入中断和写入恢复。每种实现还要完成
82,820 次亮度调用，每次只写一次背光。

## Watcher 的应用循环

[应用入口](examples/watcher/blood/app.blood)初始化显示屏和旋钮，画出三条白色竖带，
请求将亮度设为 50%，随后每轮等待 40 毫秒再读取输入。

```blood
    loop {
        if Platform.wait(40) != 0 { break state.percent }
        let pressed = Knob.read()
        if pressed < 0 {
            let _ = Platform.report(SKIPPED, 0, 0, state.percent)
            continue
        }
        let counts = Knob.counts()
        let reset = state.press_edge(pressed == 1)
        if reset || counts != 0 { state.apply(counts, reset, APPLIED) }
    }
```

旋钮每个带符号计数对应一个百分点。[亮度策略](examples/watcher/blood/policy.blood)
将请求限制在 0–100%。新按下时，复位优先于同次采样中的转动。持续按住不会反复复位。
读取失败会保留按键状态，写入失败会保留上次成功写入的亮度。

### C 还负责什么

[硬件适配层](examples/watcher/main/main.c)从 ESP-IDF 进入 `watcher_run`，处理驱动调用、
DMA 缓冲区、延时和日志。应用行为全部在 Blood 中实现。
[独立 C 对照程序](examples/watcher/main/baseline.c)只参与基线构建。
[链接检查](tools/verify-watcher.sh)会核对两个版本的入口来自哪个目标文件。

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
| C 头文件与 Blood 静态库如何接入 | [ESP-IDF 集成](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/esp-idf/blood.cmake) |
| ESP32-S3 之外的芯片和驱动规划 | [esp-rs 能力映射](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/docs/parity.md) |
| 复现问题或提出变更 | [贡献指南](CONTRIBUTING.md) |

本项目独立开发，参考了 [esp-rs](https://github.com/esp-rs) 的生态设计。
目前适用[私有开发条款](LICENSE.md)。符合条件的原创部分计划在完成审查并获得所有者批准后，
采用 MIT OR Apache-2.0 双许可。
