# 本地版本管理

Windows 助手从 v0.4.0 开始使用三段版本号。仅修复问题时递增末位，例如 v0.4.1。新增功能时递增中间位并将末位归零，例如 v0.5.0。核心流程通过 Windows 实机验证后再决定是否发布 v1.0.0。Mac 模拟器单独编号。

1. 更新 src/version.h、build.cmd、README.md、LITE.md 和 CHANGELOG.md。记录日期、改动、离线测试、Windows 实测和已知问题。
2. 运行回归测试。Windows 端用 build.cmd 编译，或在 Mac 端用 README.md 中的 Zig 命令交叉编译。不要覆盖已发布版本。
3. 提交本次源码和说明。确认工作区干净，运行 `python3 package_release.py`，它会从当前提交导出源码，并检查 EXE 内的版本号、打包程序和说明、生成校验值。发布包与原始录像不进 Git。
4. 核验发布包后，为同一提交创建对应的带说明标签。已有标签不移动，修复问题使用下一个版本号。
5. 如需回看旧代码，可用 `git show v0.4.0:src/main.c`，或将对应源码 ZIP 解压到新目录。使用旧版请解压对应 Windows ZIP。保留本地录像和查重文件。

本地 Git 与 release 目录都在这台 Mac 上，不能替代异地备份。
