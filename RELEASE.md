# 构建与发布 · Builds and releases

[中文首页](README.md) · [English overview](README.en.md)

## Windows

在 Visual Studio x64 Native Tools 命令行执行 `build.cmd`。也可在 Mac 上用 Zig 0.13 交叉编译。运行命令前请确认不会覆盖本地旧包。

Run `build.cmd` in a Visual Studio x64 Native Tools prompt, or cross-compile on macOS using Zig 0.13. Preserve any earlier builds before running these commands.

```sh
mkdir -p release
zig rc /fo release/icon.res src/icon.rc
zig cc -target x86_64-windows-gnu -Os -s src/main.c release/icon.res -Wl,--subsystem,windows -luser32 -lgdi32 -lmsimg32 -lole32 -lshell32 -o release/SF6Lite-v0.6.8-preview.exe
```

## Mac 模拟器和测试 · Mac simulator and tests

Apple Silicon、macOS 13 及以上，需要 Swift、FFmpeg（含 libx264）、ffprobe 和 Python 3。模拟器仅分析本地视频，不向游戏发送按键。打开应用后选择「内置演示」，预期在 30.4 秒停录。

On Apple Silicon with macOS 13 or newer, install Swift, FFmpeg with libx264, ffprobe and Python 3. The simulator analyzes local files without sending inputs to the game. Select 内置演示 for the demo. Expected stop time is 30.4 seconds.

```sh
cc tests/task.c -o /tmp/fightlog-task && /tmp/fightlog-task
cc tests/meter.c -o /tmp/fightlog-meter && /tmp/fightlog-meter
cc tests/watch.c -o /tmp/fightlog-watch && /tmp/fightlog-watch
python3 tests/media.py
bash mac/build.sh
release/街霸回放模拟器.app/Contents/MacOS/ReplayLab --test
```

`tests/history.py` 等测试依赖原始校准录像及特定时间点。个人录像不公开。软件编码测试不能验证 Windows NVENC、游戏音频或真实按键。

Run the recovery simulation with `cc -O2 tests/recovery.c -o /tmp/fl-recovery && /tmp/fl-recovery < ref.gray`. Use tests/route.c with a seekable 320×180 grayscale 5 Hz reference stream on stdin. Fixture tests such as `tests/history.py` require timestamps from the original private calibration clip. Software encoding tests do not validate Windows NVENC, process audio or real input.

用原始 960×544 校准录像运行 `python3 tests/journey.py <视频路径>`。覆盖五种缩放路径、CFN 高亮、键盘导航、两场模拟和返回列表。第二场复用同一段对局，替换回放编号和行选择。测试不调用 Windows 输入。

Run `python3 tests/journey.py <clip>` with the original private 960×544 calibration recording. It checks five scaling paths, CFN selection, keyboard navigation, two simulated matches and the final list. The second match reuses footage with a synthetic ID and selection. This does not send Windows input.

## 版本管理 · Versioning

1. 修复递增末位，新增功能递增中间位。更新版本头、构建脚本、中英文文档和更新记录。Mac 模拟器独立编号。
2. 测试后提交源码。在干净的工作区执行 `python3 package_release.py` 生成本地软件包、源码快照和校验值。
3. 验证后为同一提交创建带说明的版本标签，不移动旧标签。仓库公开不会自动发布安装包。

Increment the patch version for fixes and the minor version for features. Update version metadata, build scripts, both languages and the changelog. Version the Mac simulator independently. Commit tested sources, then run `python3 package_release.py` in a clean checkout. Verify the local bundles and checksums before tagging that commit. Never move an existing tag. Publishing the source does not publish executable packages.
