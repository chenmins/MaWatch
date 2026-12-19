# MaWatch

[English](README.en.md) · [下载 / Releases](https://github.com/chenmins/MaWatch/releases) · [作者 GitHub](https://github.com/chenmins)

**MaWatch 是为 MaNGOS 编写的原生 Windows 桌面监控器。** 它监控世界服与登录服，异常退出时按间隔尝试拉起，并在同一桌面会话中显示或隐藏服务端的经典控制台。项目独立实现，不包含 MaNGOS 服务端文件，也没有复制第三方旧监控器源码。

## 模拟测试截图

![MaWatch 中文界面正在监控模拟 mangosd.exe 和 realmd.exe，窗口显示运行时长、PID 和启动次数](docs/images/mawatch-simulation.png)

模拟包测试截图：两个测试进程均在运行，日志显示各自的启动记录。

## 下载与使用

| 系统 | Release 文件 |
|---|---|
| 32 位 Windows | `MaWatch-Windows-x86.zip` |
| 64 位 Windows | `MaWatch-Windows-x64.zip` |

1. 先从托盘退出旧的监控器，避免重复启动服务。
2. 将解压出的 `MaWatch.exe` 放在服务端程序所在目录。保留已有 `restart.conf`；没有配置时，首次启动会写入模板。
3. 点击「设置」即可编辑配置并立即保存生效。保留原有行顺序；模板默认每 10 秒检查一个 `mangosd.exe` 和一个 `realmd.exe`。条目变更不会结束已有服务进程。
4. 点 × 收进托盘；双击托盘图标或再次打开 EXE 恢复原窗口；在托盘菜单选「退出」才退出监控器。默认勾选登录后自启并显示主窗口，可取消，不提供登录前 Windows 服务模式。

目标平台为 **Windows 7 SP1 / Windows 10（x86 / x64）**。使用 LLVM-MinGW MSVCRT 工具链，静态链接 C++ 运行库，不需要另装 .NET。当前为预览版本：交叉编译和逻辑测试通过，Win7 SP1 和 Win10 的桌面行为仍需实机验收。工具只监控进程是否存在，不诊断服务端内存不足，也不通过网络探测游戏是否可登录。

标题栏显示 Git 短提交号和 UTC 编译时间。界面支持简体中文和英文，自动按 Windows 首选界面语言选择，也可手动指定。运行时长和进程启动次数为本次会话；最多保留 200 条近期事件。

想先用假服务试一遍？下载同架构的 `MaWatch-Simulation-Windows-x86.zip` 或 `MaWatch-Simulation-Windows-x64.zip`。内含 MaWatch、模拟 `mangosd.exe` 和 `realmd.exe`，以及测试配置，解压到独立测试环境即可双击运行。两只假 EXE 不属于正式包，且模拟模式不登记登录自启。[模拟步骤](docs/SMOKE-TEST.md)

## 开发与发布

- 本地检查：`bash scripts/check.sh`（需要 g++、Python/Pillow）。
- 构建：先运行 `bash scripts/toolchain.sh /tmp/mawatch-tools`，再设置 `TOOLCHAIN` 为解出的工具链 `bin` 目录并运行 `bash build.sh`。运行 `bash scripts/package.sh` 生成正式版和模拟版的四个 ZIP，以及 `SHA256SUMS.txt`。
- 默认分支为 `master`。推送 `master` 或发起 PR 会构建，不会发布；推送如 `v0.1.0-preview.1` 的版本标签会创建预览 Release，`v1.0.0` 则创建普通 Release。
- [详细配置、操作和验收步骤](docs/reference.zh-CN.md)

源码和原创图标按 [MIT](LICENSE) 发布；分发包内的第三方运行库声明见 [notices](notices/)。
