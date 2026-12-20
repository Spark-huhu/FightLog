# 版本记录 · Changelog

## v0.6.8-preview · 未发布 / Unreleased

修复部分缩放方式下 CFN 已高亮却未确认的问题。识别图标动画、稳定图标和文字，核对相邻菜单。进入 CFN 后按高亮位置逐项移动到「精彩回放」。连录时优先用 S 下移，最后一条录制或跳过后返回列表。仅在原选项持续高亮时有限重试。已做 Mac 离线模拟和软件编码测试，Windows 游戏输入、NVENC 和游戏进程音频仍待实测。

Fix missed CFN highlights after rescaling. Check the animated logo, stable logo or caption alongside adjacent menu items. Navigate CFN one verified card at a time. Use S for downward moves and return to the list after the final recording or skip. Limit retries to sustained selections. Mac simulation and software encoding tested. Windows input, NVENC and process audio remain unverified.

## v0.6.7-preview · 未发布 / Unreleased

综合菜单从「资料」移到 CFN 时直接按 D。连续 12 帧仍停在「资料」时只重试一次 D，确认 CFN 高亮后才按 F。用户已在 Windows 手动验证 D 可右移，自动按键仍待实机验证。

Press D to move from Profile to CFN. Retry D once after 12 consecutive frames still showing Profile selected. Require a verified CFN highlight before F. Manual D input worked on the user's Windows setup. Automated input still needs in-game testing.

## v0.6.6-preview · 未发布 / Unreleased

综合菜单中按 → 后若连续 12 帧仍确认「资料」高亮，改试一次 D。仍须识别 CFN 高亮才按 F。仅离线测试，Windows 游戏按键待验证。

Try D once instead of repeating Right after 12 consecutive frames with Profile still selected. Require the CFN highlight before F. Tested offline only. In-game input is unverified.

## v0.6.5-preview · 未发布 / Unreleased

等待主菜单期间也能识别综合菜单。右移后连续 12 帧仍确认「资料」高亮时最多重试一次，仍需确认 CFN 高亮才按 F。日志新增右移次数和 CFN 未选中图标分数。Windows 实机待验证。

Recognize the general menu while waiting for Home. Retry Right once after 12 consecutive frames still showing Profile selected. Require a verified CFN highlight before F. Log Right attempts and the idle CFN icon score. Windows testing is pending.

## v0.6.4-preview · 未发布 / Unreleased

启动导航时连续三帧确认「收件箱 → 公告」及 Esc 提示后，按一次 Esc 并重新识别菜单。页面持续显示时不会连按。已用截图和录像离线测试，Windows 实机待验证。

During startup navigation, three matching frames of the Chinese Inbox announcement and Esc prompt trigger one Esc and a fresh menu check. Tested offline with a screenshot and recorded frames. Windows validation is pending.

## v0.6.3-preview · 未发布 / Unreleased

加入本机任务日志、异常和中止时的游戏预览截图、限次鼠标定位与慢加载等待。离线测试用相同比赛画面和合成 ID 模拟两批各 50 场，未验证 Windows 实际连录。

Added local logs, game previews on failure or interruption, bounded pointer retries and extra time for slow menus. Offline tests simulated two batches of 50 using the same match and synthetic IDs. Windows recording is unverified.

## v0.6.2-preview · 未发布 / Unreleased

修复综合菜单「资料」高亮时可能停住的问题。确认选中「资料」后只按一次 →，等待 CFN 稳定高亮再按 F。区分菜单识别、焦点移动和进入 CFN 的超时提示。已用模拟高亮做离线回归，待 Windows 实测。

Handle the Profile highlight in the main menu. Send Right once, wait for stable CFN selection, then confirm. Timeout messages identify the failed step. Tested offline with a simulated highlight. Windows validation is pending.

## v0.6.1-preview · 未发布 / Unreleased

仅保留「全自动录制」，移除从详情开始、F8 和倒计时。保留 F10 保存与 F12 停止。

Automatic recording is now the only start option. Removed direct detail entry, F8 and the countdown. F10 and F12 remain available.

## v0.6.0-preview · 未发布 / Unreleased

Mac 和 Windows 主按钮更名为「全自动录制」。The automatic mode button now reads 全自动录制 on Mac and Windows.

全自动入口连接 Steam、标题确认、主菜单、CFN、精彩回放、我的回放与已有查重连录流程。保留 F8 和详情倒计时。Mac 新增流程演示。离线测试延长了短暂的高亮画面，并模拟相邻标签和第二场。Windows 实机待测。

Automatic launch connects Steam, title confirmation and CFN navigation to the existing recorder. F8 and the detail countdown remain available. The Mac preview simulates the route. Offline tests hold brief highlights and simulate adjacent tabs and a second entry. Windows validation is pending.

## v0.5.1-preview · 未发布 / Unreleased

计时器右侧加入拳头暗纹。橙色波形显示最近约 6 秒的游戏音频峰值，连续约 5 秒无信号会提示。录制时显示当前视频临时文件的大小（不含独立音轨），保存后显示 MP4 大小，按十进制 MB 计算。为保持游戏焦点，倒计时及录制期间无法打开目录。Mac 预览使用模拟数据，目录按钮打开本机「影片」文件夹。

A subtle fist appears behind the timer. The waveform shows about six seconds of game audio peaks and warns after about five seconds of silence. Size in decimal MB refers to the current video file without the separate audio track during capture and to the final MP4 after saving. The folder shortcut is disabled during countdown and recording to keep the game focused. The Mac preview uses simulated values and opens the local Movies folder.

## v0.5.0-preview · 未发布 / Unreleased

Windows 窗口与 Mac 原型右上角新增作者署名「by Spark」。

The Windows app and Mac preview now show “by Spark” in the upper-right corner.

Windows 深色窗口接入录制流程。可选单场或连录、调整检查条数、关闭跨次查重。游戏前台按 F8 或在助手中点击倒计时启动。每次运行处理一批，下一批需重新打开。Windows 实机界面和游戏录制待测。

The new native Windows window controls the recorder. Choose single or batch mode, change the entry count and optionally disable history checks. Start with F8 in the game or a five-second countdown. Relaunch for another batch. Windows UI and capture tests are pending.

Apple Silicon Mac 可运行 `bash mac/preview.sh` 构建独立界面预览。每场模拟 6 秒，开启查重时跳过第 2 条。不会操作游戏或生成录像。

Run `bash mac/preview.sh` on Apple Silicon to build the standalone UI preview. It simulates six seconds per replay and skips entry two when deduplication is enabled. It never controls the game or writes recordings.

左上第一格胶片孔改为圆形状态灯。Windows 通知区显示状态，窗口及标题显示每场 REC 计时和当前条目。

The top-left film perforation doubles as a status light in the Windows notification area. The window and title show a per-replay REC timer and the current list position.

## 2026-12-15 · 图标 / Icon

拳头左上方新增红色录制圆点，更新项目首页和 Windows 构建图标。

Added a red recording dot above the fist on the left for the README and Windows executable.

## 2026-12-15 · 开源准备 / Open-source documentation

采用 MIT 许可，增加中英文首页、使用指南、构建说明和测试范围。录制功能与 v0.4.0 相同。历史标签保持原样。

Added the MIT license, bilingual overview, user guides, build instructions and test coverage notes. Recorder behavior is unchanged from v0.4.0. Earlier tags remain unchanged.

## 2026-12-14 · Windows v0.4.0

首次正式标记版本。跨次查重、批量录制与 12 Mbps 编码。离线测试通过，Windows 连录与查重仍待实测。程序未签名。

First tagged version. Persistent duplicate checks, batch recording and a 12 Mbps encoding target. Offline checks passed. Windows batch recording and duplicate handling still need real-device testing. The executable is unsigned.

### 早期版本 · Earlier builds

以下根据本地开发记录补记，旧安装包不在源码仓库中。Reconstructed from local development notes. Earlier binaries are not included.

| 版本 / Build | 变化 / Change |
| --- | --- |
| Lite History | 跨次查重与缺失补录 / Persistent history and re-recording missing files |
| Lite Batch | 自动返回列表并选择下一场 / Return to the list and select the next entry |
| Lite 12M · 8M | 目标码率调整 / Video bitrate presets tested in separate builds |
| Lite | 单场实机试录成功 / Single-match recording tested on Windows |
| 0.1 | 手动学习菜单 / Manual menu calibration |

## 2026-12-14 · Mac

- 0.3 中文菜单流程识别与片段导出，使用一份实录校准和测试。Chinese menu recognition and clip export, calibrated and tested with a single recording.
- 0.2 手动选帧和模拟停录。Manual frame selection and stop simulation.
