# 街霸录像助手版本记录

2026-12-14 首次整理。此前没有 Git 提交，以下按对话和本地文件补记。版本按当时的名称区分。所有发布文件都在 release 目录。

## v0.4.0 · 2026-12-14 · Windows 测试版

从 Lite History 建立首个 Git 版本标签。启动提示和窗口标题显示版本号，录像和查重逻辑保持不变。Mac 模拟器仍为 0.3。

- [Windows 程序包](release/SF6Lite-v0.4.0-Win64.zip) · [源码快照](release/SF6Lite-v0.4.0-source.zip) · [SHA-256 校验值](release/SF6Lite-v0.4.0-SHA256.txt)
- Mac 离线验证覆盖单场、模拟连录、查重历史和软件编码封装。第二场由模拟数据构造。
- Windows 实机连录、游戏音频和 NVENC 待测。EXE 未签名，可能被智能应用控制拦截。
- 版本号规则见 [发布说明](RELEASE.md)。

## Windows 录制助手历史包

| 版本（由新到旧） | 主要变化 | 验证范围 | 发布包 |
|---|---|---|---|
| Lite History | 自动跨次查重、跳过已有录像、缺失补录 | Mac 离线测试通过，Windows 待测 | [查重版](release/SF6Lite-History-Win64.zip) |
| Lite Batch | 指定场数、自动返回列表和选择下一条 | 离线模拟第二场，Windows 待测 | [连录版](release/SF6Lite-Batch-Win64.zip) |
| Lite 12M | 目标 12 Mbps，峰值 18 Mbps | Mac 软件编码测试，Windows 待测 | [12M](release/SF6Lite-12M-Win64.zip) |
| Lite 8M | 目标 8 Mbps，峰值 12 Mbps | Mac 软件编码测试，Windows 待测 | [8M](release/SF6Lite-8M-Win64.zip) |
| Lite 初版 | F8 从观看回放启动，自动停录 | 用户反馈 Windows 单场成功，约 1 GB / 3 分钟 | [单场初版](release/SF6Lite-Win64.zip) |
| 0.1 | 手动学习继续和结束菜单 | Windows 智能应用控制拦截 | [试录版](release/SF6Replay-Win64.zip) |

## Mac 模拟器

- 0.3 增加中文菜单流程识别和比赛片段导出，已用一份真实录像校准和测试。当前应用为 [街霸回放模拟器](release/街霸回放模拟器.app)。
- 0.2 首次实现结束画面模拟测试，内置演示通过。未保留独立旧版应用。

## 恢复与后续记录

已核对上表六个 Windows ZIP 内的 EXE 与各自的独立文件逐字节一致。运行旧版可单独解压对应发布包。Lite History 之前的版本没有跨次查重功能，切换前请保留录像和 SF6-history.dat。

[Lite History 源码快照](release/SF6Lite-History-source-20261214.zip) 包含查重版、Mac 0.3、说明与测试代码，不含原始录像。另有 [0.1 源码交接包](release/SF6-Windows-Project.zip)。其余中间版本未保存完整的独立源码快照。

后续发布时在清单顶部补充版本、日期、变动、验证范围、已知问题和发布包。使用新文件名保留旧包，区分离线模拟与 Windows 实机验证。
