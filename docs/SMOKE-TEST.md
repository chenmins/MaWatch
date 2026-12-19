# MaWatch 模拟包 / Simulation kit

**只在没有真实服务的测试机器或 Windows 虚拟机运行。**
`mangosd.exe` 与 `realmd.exe` 都是模拟器占位程序，不是 MaNGOS 服务端。不要复制到生产目录。

1. 把 ZIP 解压到新文件夹，双击 `MaWatch.exe`。测试配置已经随包提供，不用改名。
2. 两个模拟控制台会分别显示文件名和 PID。试着隐藏、恢复；输入 `exit` 并回车模拟退出。监控器应该仅重启退出的那个，并增加它的计数。
3. 点主窗口 × 进入托盘。测试结束先从托盘选「退出」，再在两个模拟控制台输入 `exit`。
4. 保留 `MaWatch.simulation` 标记文件，模拟包不会写入或修改登录自启设置。不用此包测登录自启，改用正式包和独立测试配置。

**Use only in an isolated Windows test folder on a machine or VM without live MaNGOS services.**
Both `mangosd.exe` and `realmd.exe` are disposable test programs. They do not serve games, open a network listener, or access a database. Do not copy these files into a production server directory.

Extract the ZIP and double-click `MaWatch.exe`. Both test consoles show their program name and PID. Type `exit` in one console to test restarting only that target and incrementing its launch count. When finished, exit the monitor from the tray first, then exit each test console. The `MaWatch.simulation` marker disables sign-in startup registration for this kit; leave it intact.
