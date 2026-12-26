# yt-dlp GUI Downloader

[English](README.md) | [Русский](README.ru.md)

A C++ / wxWidgets graphical front-end for [yt-dlp](https://github.com/yt-dlp/yt-dlp) on Windows.

The app lets you download playlists and individual videos/tracks, extract audio to MP3, choose quality and codecs, use cookies for authorized content, and install/update the required components (`yt-dlp`, Deno, FFmpeg) directly from the UI.

## Features

- Download playlists and single videos.
- Audio to MP3: `Best (VBR 0)`, `320`, `192`, `128 kbps`.
- Video to MP4: `Best`, `2160p (4K)`, `1440p`, `1080p`, `720p`, `480p`, `360p`.
- Video codec selection:
  - **Compatible (H.264/AAC)** — plays in Windows Media Player and on most devices;
  - **Maximum quality (AV1/Opus)** — best YouTube quality, but requires a player with AV1/Opus support (VLC, mpv) or Windows codec extensions.
- Component installation and updates:
  - `yt-dlp.exe` — always updated to the latest version;
  - `deno.exe` — downloaded if missing;
  - `ffmpeg.exe`, `ffprobe.exe`, `ffplay.exe` and required DLLs — downloaded if missing.
- You can point to a folder with already downloaded components — the app finds the files automatically (including a `bin` subfolder).
- Cookie support:
  - `cookies.txt` in Netscape format;
  - reading cookies from an installed browser (`--cookies-from-browser`);
  - hints for age-restricted content and browser choice.
- Playlist and current video progress, pause/resume, stop.
- “Log” and “Errors” tabs with thumbnails for unavailable tracks.
- Quick button to open the output folder.
- Russian and English UI.
- Collapsible sections for additional parameters and additional information.

## Requirements

- Windows 10/11 x64.
- Visual Studio 2022 (toolset `v143`).
- wxWidgets 3.2.12 x64.
- For downloading:
  - `yt-dlp.exe`;
  - `deno.exe` (version 2.3.0+ recommended);
  - `ffmpeg.exe` and `ffprobe.exe`.

`yt-dlp`, Deno, and FFmpeg are **not included in the repository** — the app downloads them from official sources using the button in the “Components” section, or uses already downloaded files from the specified paths.

## Building

The repository root is the folder containing `ytdlp_gui_downloader.sln`; the project itself is in the `ytdlp_gui_downloader\` subfolder.

The project uses Visual Studio `.vcxproj` and includes wxWidgets via `wxwidgets.props`. The current configuration in `ytdlp_gui_downloader\ytdlp_gui_downloader.vcxproj` uses this path (relative to the project folder):

```text
..\..\..\..\..\Libraries\wxWidgets\3.2.12\wxwidgets.props
```

If wxWidgets is installed elsewhere, adjust the `wxwidgets.props` import path in `ytdlp_gui_downloader\ytdlp_gui_downloader.vcxproj`.

Building with Visual Studio:

1. Open `ytdlp_gui_downloader.sln` in Visual Studio 2022.
2. Select the `Release` configuration and `x64` platform.
3. Build the solution (`Build → Build Solution`).

Building from the command line (from the repository root):

```bat
msbuild ytdlp_gui_downloader.sln /p:Configuration=Release /p:Platform=x64
```

The resulting exe will be in `x64\Release\ytdlp_gui_downloader.exe` (when building via the solution). If you build the `.vcxproj` directly, the exe will be in `ytdlp_gui_downloader\x64\Release\ytdlp_gui_downloader.exe`.

### Running and DLLs

The project currently uses dynamic wxWidgets. To run the `Release` build outside Visual Studio, the following DLLs must be next to the exe (or in `PATH`):

- `wxbase32u_vc14x_x64.dll`
- `wxbase32u_net_vc14x_x64.dll`
- `wxmsw32u_core_vc14x_x64.dll`
- MSVC runtime (`MSVCP140.dll`, `VCRUNTIME140.dll`, `VCRUNTIME140_1.dll`)

In the current environment, wxWidgets DLLs are located at (path relative to the `ytdlp_gui_downloader\` project folder):

```text
..\..\..\..\..\Libraries\wxWidgets\3.2.12\lib\vc14x_x64_dll
```

Do not distribute Debug builds — they require debug wxWidgets DLLs and the debug runtime.

## First run

1. In the **“Components (yt-dlp, Deno, FFmpeg)”** section, choose the components folder.
2. Click **“Install”** — the app downloads missing components and updates `yt-dlp`.
   - If everything is already downloaded, just point to the folder with the files.
   - To update only `yt-dlp`, use the **“Update yt-dlp”** button.
3. Check the paths in **“Paths & authorization”**:
   - yt-dlp executable;
   - Deno runtime;
   - cookies file (if needed);
   - output folder.
4. Paste a playlist or single video URL and choose the format and quality.
5. Click **“Download”**.

## Age restrictions and cookies

Age-restricted YouTube videos require an authenticated session of an account that is allowed to watch such content. The `--age-limit 99` option alone does not bypass the check.

Working options:

- **Firefox**: sign in to YouTube with a suitable account and select “Cookies from browser” → `Firefox` in the app.
- **cookies.txt**: export cookies from a private browser window:
  1. open a private/incognito window;
  2. sign in to an adult account that can watch the video;
  3. open `https://www.youtube.com/robots.txt` in the same tab;
  4. export cookies using an extension such as “Get cookies.txt LOCALLY”;
  5. close the window without signing out;
  6. select the file in the app.

Chrome/Edge/Brave/Vivaldi/Opera on recent Windows versions use App-Bound Encryption and lock the cookie database while running, so `--cookies-from-browser` often produces:

- `Could not copy Chrome cookie database`
- `Failed to decrypt with DPAPI`

In that case, use Firefox or `cookies.txt`.

## Settings

Settings are stored in the Windows registry:

```text
HKEY_CURRENT_USER\Software\ytdlp_gui_downloader
```

It stores component paths, the output folder, format/quality/codec, cookie options, language, and recent URLs.

## Project structure

```text
ytdlp_gui_downloader.sln     — Visual Studio solution
README.md                    - documentation (English)
README.ru.md                 - documentation (Russian)
LICENSE
.gitignore

ytdlp_gui_downloader/
  ytdlp_gui_downloader.vcxproj
  ytdlp_gui_downloader.vcxproj.filters
  ytdlp_gui_downloader.rc      — application icon resource
  main.cpp                     — entry point
  MainFrame.h                  — main window declaration
  MainFrame.cpp                — core: yt-dlp arguments, process, scanning, parsing, errors, thumbnails
  MainFrameUi.cpp              — window, layout, language, settings, statuses, format/quality
  MainFrameComponents.cpp      — component installation/update UI

  ui/
    FlatButton.h               — flat button
    FlatGauge.h                — rounded progress bar
    FlatCheckBox.h             — flat checkbox
    FlatChoice.h               — flat drop-down choice
    FlatSpinDouble.h           — spin box
    FlatTabBook.h              — tabs (FlatTabButton + FlatTabBook)
    FlatCollapsiblePane.h      — collapsible section (FlatCollapseHeader + FlatCollapsiblePane)

  components/
    ComponentInstaller.h/.cpp  — download, progress, extraction and update of yt-dlp, Deno, FFmpeg

  util/
    AppUtils.h/.cpp            — process/argument helpers, executable lookup
    UiUtils.h/.cpp             — fonts, flags, field wrappers, layout helpers

  resources/
    app.ico                    — multi-size application icon
    app.png                    — icon source
```

## Licenses and third-party components

The project source code is distributed under the **MIT License** — see [`LICENSE`](LICENSE).

The project uses and/or downloads third-party components:

- **wxWidgets** — wxWindows Library Licence.
- **yt-dlp** — Unlicense.
- **Deno** — MIT.
- **FFmpeg** (`ffmpeg-master-latest-win64-gpl-shared.zip` from FFmpeg-Builds) — GPLv3. If you redistribute FFmpeg binaries, you must comply with the GPL and include the license; the app saves `FFmpeg-LICENSE.txt` into the components folder.
- **yt-dlp-ejs** — Unlicense; bundled inside the official `yt-dlp.exe`.
