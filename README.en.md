<img src="assets/fightlog-rec.png" width="96" alt="FightLog">

# FightLog · 拳迹

**Street Fighter 6 replay recorder** · [简体中文](README.md) · [User guide](LITE.en.md) · [Changelog](CHANGELOG.md) · [MIT](LICENSE)

Choose 全自动录制 to start through Steam and navigate to CFN, or press **F8** on Watch Replay. FightLog recognizes menu screens, sends keyboard input and saves each new match as a separate MP4. Enable both players’ input histories and the frame meter in the game before recording to keep them visible for review.

**Windows v0.6.0-preview · Source only.** An earlier single-match build was tested on Windows. Automatic startup, batch recording and persistent duplicate checks have only been tested in offline simulations with a simulated second match. The repository does not include executables, FFmpeg or personal recordings.

> **Account risk**　This unofficial tool uses Windows SendInput to send F, Tab, Q/E, Down and Esc and moves the pointer in game menus. Use it only for replays. Never run it during live matches. [Section 4 of the Steam Subscriber Agreement](https://store.steampowered.com/subscriber_agreement/#4) restricts automation. We have not confirmed an exemption for replay navigation and cannot guarantee account safety. Check applicable rules before use.

## Requirements

- Windows 11 x64 recommended, with an NVIDIA GPU and driver supporting H.264 NVENC.
- FFmpeg with `gfxcapture` and `h264_nvenc`, on PATH or beside the executable. The recorder runs without Python.
- **Simplified Chinese game menus and a 16:9 display**. The English documentation does not add English menu recognition. The recorder UI is in Chinese.
- Files go to `E:\游戏录制\SF6` with the fixed prefix `SF6_Spark_`. On PCs without an E drive, edit the directory and matching messages in [src/main.c](src/main.c) before building. The prefix does not identify the current player.

## Build and try it

From the project directory in a Visual Studio **x64 Native Tools Command Prompt**, run:

```bat
build.cmd
```

1. Launch `release\SF6Lite-v0.6.0-preview.exe`. It checks one entry by default. Choose 连续录制 and use − / + for 1–99 entries. Duplicate checks are on by default. Checking ten entries with seven duplicates yields three new recordings.
2. For automatic launch, see the [guide](LITE.en.md). For manual entry, open **CFN → 精彩回放 → 我的回放**. Select the first match and highlight **观看回放** (Watch Replay). Disable looping and continuous playback. Keep the game in the foreground.
3. For manual entry, press **F8** to start. **F10** saves the current clip and ends the batch. **F12** requests an emergency stop. Supervise the first run.

The target is 1080p60 at 12 Mbps with stereo AAC from the game process tree. The recorder does not open the microphone. Allow about 274 MB per three minutes plus temporary storage. See the [user guide](LITE.en.md) for duplicate checks, limitations and troubleshooting.

## Development and feedback

- [Builds, tests and versioning](RELEASE.md) covers cross-compilation and the offline Mac simulator.
- [Report issues](https://github.com/Spark-huhu/FightLog/issues) with the version, OS, game language, resolution and steps to reproduce. Redact personal paths, player information and replay IDs first.
- FightLog is independent of Capcom and Valve. Project code is available under the [MIT License](LICENSE). Games, trademarks and third-party tools belong to their respective owners.
