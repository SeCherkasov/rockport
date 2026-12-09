# Сборка и поставка Rockport

Корень исходников собирается через GNU Make и CMake/Ninja. Основная
архитектура разработки — x86-64 (x64); i686 остаётся эталонной игровой
сборкой. x86-64 реализован не полностью и не гарантирует полный игровой
паритет.

## Зависимости

- CMake 3.20+, Ninja, GNU Make и GCC/G++ с C++20.
- Python 3.10+ для i686-сборки и инструментов анализа.
- Linux x64: SDL2 development headers, `glslangValidator`, Vulkan loader и
  драйвер Vulkan 1.3 либо OpenGL 4.6. Заголовки XRandR опциональны.
- Linux i686: 32-битные glibc, libstdc++, SDL2 и графические драйверы.
- Windows: MinGW-w64 GCC для соответствующей архитектуры.
- FFmpeg: C-компилятор целевой платформы и `make`.

Закреплённые заголовки Vulkan скачиваются при конфигурации, архив FFmpeg
8.0.1 — при первой сборке. Для офлайн-сборки передайте готовый префикс через
`NFS_MOVIE_CODEC_PREFIX` и точный архив через
`NFS_MOVIE_CODEC_SOURCE_ARCHIVE`; SHA-256 архива проверяется CMake.

## Команды

| Команда | Результат |
|---|---|
| `make` или `make dist` | x64-приложения и модули для Linux и Windows |
| `make linux-x64` | `rockport-x64`, `lib/rockport-modules-x64.so` |
| `make windows-x64` | `rockport-x64.exe`, `rockport-game-x64.dll`, `rockport-modules-x64.dll` |
| `make linux` | эталонная i686-игра Linux: `rockport` |
| `make windows` | эталонная i686-игра Windows: `rockport.exe` |
| `make binaries` | x64 и i686 для обеих ОС |
| `make test` | host-тесты без запуска игры |

Для Windows добавьте каталог MinGW-w64 в `PATH`. Windows-модули используют
системную Universal C Runtime (`ucrtbase.dll`) для двоичной математики.
Для i686 нужны 32-битные зависимости и соответствующий тулчейн.

## Установка и запуск

Сборка устанавливает приложения, библиотеки и собственные ресурсы проекта в
`dist/`. Данные установленной игры должны находиться в `dist/data/`; при
сборке их можно скопировать из `GAME_DIR`:

```sh
GAME_DIR="/path/to/NFSMW" make linux-x64
```

`dist/rockport.cfg` и `dist/rockport.log` создаются рядом с приложением.
Сохранения находятся в `dist/saves/`; `make save-backup` создаёт резервную
копию перед игровыми проверками. Для Linux x64 запускайте
`./dist/rockport-x64`, для i686 — `./dist/rockport`. Не переносите `lib/`
отдельно от приложения: библиотеки x64 и динамические библиотеки FFmpeg
должны оставаться на месте.

## Лицензии

Собственный код и авторские материалы проекта распространяются по 0BSD.
Сгенерированные профильные пакеты Xbox 360 с совместимостным `RVM_MASK` из
пользовательских данных в эту лицензию не входят. Розничные данные игры не
входят в поставку. FFmpeg 8.0.1 используется как
отдельная динамическая библиотека по LGPL 2.1 или более поздней версии.
Архив `lib/ffmpeg-8.0.1.tar.xz` содержит `COPYING.LGPLv2.1`, `LICENSE.md` и
уведомления об авторских правах. SHA-256 архива —
`05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41`.
Параметры `configure` находятся в `cmake/movie_codecs.cmake`; кодеки собраны
без GPL и nonfree-компонентов.

Исходники FFmpeg: <https://ffmpeg.org/releases/ffmpeg-8.0.1.tar.xz>.
Лицензирование FFmpeg: <https://ffmpeg.org/legal.html>.
