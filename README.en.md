# MaWatch

[简体中文](README.md) · [Downloads / Releases](https://github.com/chenmins/MaWatch/releases) · [Author on GitHub](https://github.com/chenmins)

MaWatch is a native Windows desktop watchdog for MaNGOS world and realm processes. It restarts missing processes with a bounded retry policy and shows or hides their classic console windows in the same desktop session. It is an independent implementation and does not include emulator binaries or code from the old watchdogs.

## Simulation screenshot

![MaWatch monitoring simulated mangosd.exe and realmd.exe, with uptime, PIDs, and launch counts](docs/images/mawatch-simulation.png)

The simulation kit in use: both test processes are running, with separate launch histories.

## Download and run

- **32-bit Windows:** `MaWatch-Windows-x86.zip`
- **64-bit Windows:** `MaWatch-Windows-x64.zip`

1. Exit any previous watchdog from its tray menu so two monitors do not start the same server.
2. Extract `MaWatch.exe` beside the server executables. Keep your existing `restart.conf`; if none exists, MaWatch creates a template on first launch.
3. Use **Settings → Save and apply** to validate and update the configuration without restarting MaWatch. The default template checks `mangosd.exe` and `realmd.exe` every 10 seconds. Removing a target does not stop that process.
4. Close the window to send it to the system tray. Double-click the icon or reopen the EXE to restore the existing window. Select **Exit** in the tray menu to stop monitoring without terminating the servers. Startup after sign-in is enabled on first launch and opens the main window; it can be unchecked.

Build targets: **Windows 7 SP1 and Windows 10, x86 and x64**. The MSVCRT LLVM-MinGW toolchain links the C++ runtime statically; no .NET installation is required. This is a preview: cross-builds and host-side logic tests are verified, but actual desktop acceptance on clean Windows systems remains pending. MaWatch is a process watchdog, not a game connectivity probe or a fix for server memory leaks.

The title bar shows the short Git commit and UTC build time. The UI supports Simplified Chinese and English with automatic system selection and a manual override. The monitor records its own uptime and per-target successful launches for the current session, and retains only the most recent 200 events.

To try it without MaNGOS, use the separate `MaWatch-Simulation-Windows-x86.zip` or `MaWatch-Simulation-Windows-x64.zip`. It includes the watchdog, fake `mangosd.exe` and `realmd.exe` console targets, and a ready-to-run configuration. Use an isolated test machine or VM. The fake EXEs are not shipped in the normal package, and the kit does not register login startup. [Simulation steps](docs/SMOKE-TEST.md)

## Development and release

Run `bash scripts/check.sh` with a C++ compiler and Python/Pillow. Install the pinned cross-toolchain using `bash scripts/toolchain.sh /tmp/mawatch-tools`, set `TOOLCHAIN` to its extracted `bin` directory, and run `bash build.sh`. Run `bash scripts/package.sh` for the normal and simulation ZIPs plus checksums.

Pushes and pull requests to `master` build artifacts without publishing. Push a tag such as `v0.1.0-preview.1` for a prerelease or `v1.0.0` for a regular GitHub Release. Both normal and simulation packages for each architecture and `SHA256SUMS.txt` are attached by GitHub Actions.

The original source and artwork are [MIT-licensed](LICENSE). See [notices](notices/) for bundled third-party notices.
