# yt-dlp GUI Downloader

[English](README.md) | [Русский](README.ru.md)

Графическая оболочка для [yt-dlp](https://github.com/yt-dlp/yt-dlp) на C++ / wxWidgets для Windows.

Программа позволяет скачивать плейлисты и отдельные видео/треки, извлекать аудио в MP3, выбирать качество и кодек, работать с cookies для авторизованного контента, а также устанавливать и обновлять необходимые компоненты (`yt-dlp`, Deno, FFmpeg) прямо из интерфейса.

## Возможности

- Скачивание плейлистов и одиночных видео.
- Аудио в MP3: качество `Best (VBR 0)`, `320`, `192`, `128 kbps`.
- Видео в MP4: `Best`, `2160p (4K)`, `1440p`, `1080p`, `720p`, `480p`, `360p`.
- Выбор кодека видео:
  - **Совместимый (H.264/AAC)** — открывается в стандартном проигрывателе Windows и на большинстве устройств;
  - **Максимальное качество (AV1/Opus)** — лучшее качество YouTube, но нужен плеер с поддержкой AV1/Opus (VLC, mpv) или расширения кодеков Windows.
- Установка и обновление компонентов:
  - `yt-dlp.exe` — всегда обновляется до последней версии;
  - `deno.exe` — скачивается, если отсутствует;
  - `ffmpeg.exe`, `ffprobe.exe`, `ffplay.exe` и необходимые DLL — скачиваются, если отсутствуют.
- Можно указать папку с уже скачанными компонентами — программа сама найдёт файлы (включая подпапку `bin`).
- Поддержка cookies:
  - файл `cookies.txt` в формате Netscape;
  - чтение cookies из установленного браузера (`--cookies-from-browser`);
  - подсказки по возрастным ограничениям и выбору браузера.
- Прогресс плейлиста и текущего видео, пауза/продолжение, остановка.
- Вкладки «Лог» и «Ошибки» с превью для недоступных треков.
- Кнопка быстрого открытия папки вывода.
- Русский и английский интерфейс.
- Сворачиваемые секции дополнительных параметров и дополнительной информации.

## Требования

- Windows 10/11 x64.
- Visual Studio 2022 (toolset `v143`).
- wxWidgets 3.2.12 x64.
- Для работы скачивания:
  - `yt-dlp.exe`;
  - `deno.exe` (рекомендуется версия 2.3.0+);
  - `ffmpeg.exe` и `ffprobe.exe`.

Компоненты `yt-dlp`, Deno и FFmpeg **не входят в репозиторий** — программа скачивает их с официальных источников по кнопке в разделе «Компоненты» либо использует уже скачанные файлы по указанным путям.

## Сборка

Корень репозитория — папка с решением `ytdlp_gui_downloader.sln`; сам проект лежит в подпапке `ytdlp_gui_downloader\`.

Проект использует Visual Studio `.vcxproj` и подключает wxWidgets через `wxwidgets.props`. В текущей конфигурации в `ytdlp_gui_downloader\ytdlp_gui_downloader.vcxproj` прописан путь (относительно папки проекта):

```text
..\..\..\..\..\Libraries\wxWidgets\3.2.12\wxwidgets.props
```

Если wxWidgets установлен в другое место, поправьте путь импорта `wxwidgets.props` в `ytdlp_gui_downloader\ytdlp_gui_downloader.vcxproj`.

Сборка через Visual Studio:

1. Откройте `ytdlp_gui_downloader.sln` в Visual Studio 2022.
2. Выберите конфигурацию `Release` и платформу `x64`.
3. Соберите решение (`Build → Build Solution`).

Сборка из командной строки (из корня репозитория):

```bat
msbuild ytdlp_gui_downloader.sln /p:Configuration=Release /p:Platform=x64
```

Готовый exe появится в `x64\Release\ytdlp_gui_downloader.exe` (при сборке через решение). Если собирать `.vcxproj` напрямую, exe окажется в `ytdlp_gui_downloader\x64\Release\ytdlp_gui_downloader.exe`.

### Запуск и DLL

Сейчас проект собран с динамической wxWidgets. Для запуска `Release`-сборки вне Visual Studio рядом с exe (или в `PATH`) должны быть:

- `wxbase32u_vc14x_x64.dll`
- `wxbase32u_net_vc14x_x64.dll`
- `wxmsw32u_core_vc14x_x64.dll`
- runtime MSVC (`MSVCP140.dll`, `VCRUNTIME140.dll`, `VCRUNTIME140_1.dll`)

В текущем окружении DLL wxWidgets лежат в (путь относительно папки проекта `ytdlp_gui_downloader\`):

```text
..\..\..\..\..\Libraries\wxWidgets\3.2.12\lib\vc14x_x64_dll
```

Debug-сборку не стоит распространять — ей нужны отладочные DLL wxWidgets и отладочный runtime.

## Первый запуск

1. В разделе **«Компоненты (yt-dlp, Deno, FFmpeg)»** выберите папку компонентов.
2. Нажмите **«Установить»** — программа скачает отсутствующие компоненты и обновит `yt-dlp`.
   - Если всё уже скачано, просто укажите папку с файлами.
   - Для обновления только `yt-dlp` используйте кнопку **«Обновить yt-dlp»**.
3. Проверьте пути в разделе **«Пути и авторизация»**:
   - исполняемый файл yt-dlp;
   - среда выполнения Deno;
   - файл cookies (при необходимости);
   - папка вывода.
4. Вставьте URL плейлиста или одиночного видео, выберите формат и качество.
5. Нажмите **«Скачать»**.

## Возрастные ограничения и куки

Для видео с возрастным ограничением YouTube нужна авторизованная сессия аккаунта, который может смотреть такой контент. Параметр `--age-limit 99` сам по себе проверку не обходит.

Рабочие варианты:

- **Firefox**: войдите в YouTube под подходящим аккаунтом и выберите в программе «Cookies из браузера» → `Firefox`.
- **cookies.txt**: экспортируйте куки из приватного окна браузера:
  1. откройте приватное/инкогнито-окно;
  2. войдите в совершеннолетний аккаунт, который может смотреть нужное видео;
  3. откройте `https://www.youtube.com/robots.txt` в этой же вкладке;
  4. экспортируйте куки расширением вроде «Get cookies.txt LOCALLY»;
  5. закройте окно, не выходя из аккаунта;
  6. укажите файл в программе.

Chrome/Edge/Brave/Vivaldi/Opera на новых версиях Windows используют шифрование App-Bound Encryption и блокируют базу кук во время работы, поэтому `--cookies-from-browser` для них часто выдаёт:

- `Could not copy Chrome cookie database`
- `Failed to decrypt with DPAPI`

В этом случае используйте Firefox или `cookies.txt`.

## Настройки

Настройки сохраняются в реестре Windows:

```text
HKEY_CURRENT_USER\Software\ytdlp_gui_downloader
```

Там хранятся пути к компонентам, папка вывода, формат/качество/кодек, параметры cookies, язык и последние URL.

## Структура проекта

```text
ytdlp_gui_downloader.sln     — решение Visual Studio
README.md                    — описание (английский)
README.ru.md                 — описание (русский)
LICENSE
.gitignore

ytdlp_gui_downloader/
  ytdlp_gui_downloader.vcxproj
  ytdlp_gui_downloader.vcxproj.filters
  ytdlp_gui_downloader.rc      — ресурс иконки приложения
  main.cpp                     — точка входа
  MainFrame.h                  — объявление главного окна
  MainFrame.cpp                — ядро: аргументы yt-dlp, процесс, сканирование, парсинг, ошибки, превью
  MainFrameUi.cpp              — окно, вёрстка, язык, настройки, статусы, формат/качество
  MainFrameComponents.cpp      — UI установки/обновления компонентов

  ui/
    FlatButton.h               — плоская кнопка
    FlatGauge.h                — закруглённый прогресс-бар
    FlatCheckBox.h             — плоский чекбокс
    FlatChoice.h               — плоский выпадающий список
    FlatSpinDouble.h           — спинбокс
    FlatTabBook.h              — вкладки (FlatTabButton + FlatTabBook)
    FlatCollapsiblePane.h      — сворачиваемая секция (FlatCollapseHeader + FlatCollapsiblePane)

  components/
    ComponentInstaller.h/.cpp  — загрузка, прогресс, распаковка и обновление yt-dlp, Deno, FFmpeg

  util/
    AppUtils.h/.cpp            — работа с процессами, аргументами, поиск exe
    UiUtils.h/.cpp             — шрифты, флаги, обёртки полей, layout-хелперы

  resources/
    app.ico                    — многоразмерная иконка приложения
    app.png                    — исходник иконки
```

## Лицензии и сторонние компоненты

Исходный код проекта распространяется под лицензией **MIT** — см. файл [`LICENSE`](LICENSE).

Проект использует и/или скачивает сторонние компоненты:

- **wxWidgets** — wxWindows Library Licence.
- **yt-dlp** — Unlicense.
- **Deno** — MIT.
- **FFmpeg** (сборка `ffmpeg-master-latest-win64-gpl-shared.zip` из FFmpeg-Builds) — GPLv3. При распространении бинарников FFmpeg необходимо соблюдать условия GPL и прикладывать лицензию; программа сохраняет `FFmpeg-LICENSE.txt` в папку компонентов.
- **yt-dlp-ejs** — Unlicense; входит в официальный `yt-dlp.exe`.
