# Unique

Unique is an AI agent. Its purpose is to split a large task into subtasks and carry them out in isolation and in parallel.

The model decides how to split the work, or it follows a scheme the user prepared in advance.

Unique can create executors and tools from several kinds of models:

- text LLMs
- image generation
- music and sound generation
- video generation

All executors and tools share one workspace and communicate with each other.

Each LLM executor keeps its own context. Splitting the work into isolated subtasks expands the context of the whole project, so the work can continue at a higher quality for a long time.

The interface is localized for Russian, English, and Chinese.

## Localization sources

GUI and model strings live in `assets/defaults/strings/<lang>/` and are tracked by git. The directory `bin/config` next to the executable is the copy the program reads at run time; git ignores it, and it is refreshed from `assets/defaults`.

The refresh is done by `tools/sync-config.cmd` on Windows and `tools/sync-config.sh` on Linux. The build runs it after every link, so editing a string in `assets/defaults` and rebuilding is enough. When only strings changed and nothing had to be linked, run the script once:

    tools\sync-config.cmd        (Windows)
    tools/sync-config.sh         (Linux)

Never edit `bin/config` in place: the next sync overwrites it.

## User settings

`settings.ini`, the `ai/` profiles and `mcp.ini` are written while the program runs, so they are neither tracked by git nor shipped in any package. They live in the user profile: `%APPDATA%\Unique\Unique\config` on Windows, `~/.config/Unique/Unique/config` on Linux. The installation directory stays read-only and holds only what the package delivers: strings, themes, `update.ini` and `activity_sheet.png`.

`update.ini` is the one delivered file that differs per package: the build replaces the generic copy from `assets/defaults` with `installer/update/<target>.ini` (`win32`, `win64`, `ubuntu`, `debian`, `redhat`), so every package checks its own update channel instead of the 32-bit Windows one.

## Links

- Project page: https://www.e-face.org/softcraft/unique
- Video 0.1.1: https://cloud.mail.ru/public/a4Xj/Sz4bCZk3p
- Video 0.4.10: https://cloud.mail.ru/public/C23P/EWhr9AeJc
- Download for 32-bit Windows: https://www.e-face.org/softcraft/unique/windows/x86/index.php
- Download for 64-bit Windows: https://www.e-face.org/softcraft/unique/windows/x64/index.php
- Download for 64-bit Ubuntu: https://www.e-face.org/softcraft/unique/ubuntu/x64/index.php
- Download for 64-bit Debian: https://www.e-face.org/softcraft/unique/debian/x64/index.php
- Download for 64-bit Red Hat: https://www.e-face.org/softcraft/unique/redhat/x64/index.php
