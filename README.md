<img src="assets/fightlog-rec.png" width="96" alt="拳迹 FightLog">

# 拳迹 FightLog

**街霸6自动回放录制助手** · [English](README.en.md) · [使用说明](LITE.md) · [版本记录](CHANGELOG.md) · [MIT](LICENSE)

选择「全自动录制」从 Steam 进入 CFN，或在「观看回放」高亮时按 **F8**。拳迹通过画面识别和菜单按键逐条检查回放，把新比赛分别保存为 MP4。你可以在游戏里先开启双方操作指令和帧数表，方便之后逐帧复盘。

**Windows v0.6.0-preview 图形预览版 · 当前提供源码。** 早期单场版通过了 Windows 实机试录。全自动录制、连录和跨次查重仅通过离线模拟，第二场使用模拟数据。仓库不含 EXE、FFmpeg 或个人录像。

> **使用前请注意**　本工具是非官方项目，会通过 Windows SendInput 模拟 F、Tab、Q/E、↓ 和 Esc，并移动鼠标操作游戏菜单。仅用于回放，不要在实时对战中运行。[Steam 订户协议第 4 节](https://store.steampowered.com/subscriber_agreement/#4) 限制自动化操作。没有确认回放菜单享有豁免，无法保证账号安全。请先确认适用规则。

## 运行条件

- 推荐 Windows 11 x64、支持 H.264 NVENC 的 NVIDIA 显卡和相应驱动。
- FFmpeg 需支持 `gfxcapture` 和 `h264_nvenc`。将它放到 PATH 或程序旁。运行助手无需 Python。
- 识别模板按**简体中文、16:9** 游戏界面校准。英文文档不代表支持英文菜单。
- 默认写入 `E:\游戏录制\SF6`，文件名前缀为 `SF6_Spark_`。没有 E 盘时，编译前请修改 [src/main.c](src/main.c) 中的目录与对应提示。前缀固定，不会自动识别玩家。

## 编译与试用

在 Visual Studio 的 **x64 Native Tools Command Prompt** 中进入项目目录运行：

```bat
build.cmd
```

1. 打开 `release\SF6Lite-v0.6.0-preview.exe`。默认检查 1 条，切到「连续录制」后用 − / + 选择 1–99 条。默认开启查重。检查 10 条时，若 7 条已录过，只会新录 3 条。
2. 自动入口请看[首次使用说明](LITE.md)。手动入口：进入 **CFN → 精彩回放 → 我的回放**，打开详情并高亮「观看回放」。关闭循环和自动连续播放，保持游戏在前台。
3. 手动入口按 **F8** 开始。**F10** 保存当前片段并结束，**F12** 紧急停止。首次请在旁观察。

视频目标为 1080p60、12 Mbps，音频为游戏进程树的 AAC 双声道，未打开麦克风。每 3 分钟约 274 MB，封装时还需临时空间。详见[查重、故障排查与限制](LITE.md)。

## 开发与反馈

- [构建、测试和版本管理](RELEASE.md) 包含 Windows 交叉编译和 Mac 离线模拟器说明。
- [反馈问题](https://github.com/Spark-huhu/FightLog/issues) 时请注明版本、系统、游戏语言、分辨率与出错步骤。请先删去日志中的个人路径、玩家信息和回放 ID。
- 本项目与 Capcom、Valve 无隶属关系。项目代码按 [MIT](LICENSE) 授权，游戏、商标和第三方工具的权利归各自权利人。
