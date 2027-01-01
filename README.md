# DripLite

A Windows x64 Minecraft ghost client (1.8.9 / 1.21.4 / 1.21.11) built on the JVM.

## Credits

The initial version of this project comes from **NotAlley**:
<https://space.bilibili.com/3546907829864739>

Thank you, NotAlley, for the original work.

## Build

Requirements: Windows x64, CMake 3.20+, Ninja, MinGW-w64 GCC (Strawberry Perl
works), and JDK 21 headers. zlib is bundled in `third_party/zlib` and linked
statically, so no zlib DLL is needed.

```bat
build.bat
```

Output:

- `build\Drip.exe` - standalone injector (compressed client DLL embedded)
- `build\libdrip_lite.dll` - client DLL

## Usage

1. Start Minecraft (Java Edition, 1.8.9 or 1.21.4).
2. Run `build\Drip.exe` and select the game process.
3. Wait for the download bar to finish: the status shows `Finished` and the WebUI opens.
4. The injector exits automatically 5 seconds after `Finished`.

## Notes

- The WebUI supports 10 languages: English, Simplified Chinese, Japanese, Spanish,
  Dutch, German, French, Russian, Turkish and Brazilian Portuguese.
- **Self Destruct**: click the WebUI button or press `RSHIFT + DELETE` in game.
  The client can be injected again afterwards without restarting the game.
- Settings are stored in `%LOCALAPPDATA%\DripLite`; logs and the runtime DLL are
  extracted under `%TEMP%\DripLite`.
- CLI: `Drip.exe --help` lists the available options (`--pid`, `--dll`, `--webui`, ...).
