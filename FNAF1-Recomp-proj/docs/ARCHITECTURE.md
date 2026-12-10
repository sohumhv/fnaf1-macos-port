# АРХИТЕКТУРА (v2.28): ядро + игровые модули (FNAF 1/2/3)

## Правило источника

Для каждой игры «оригинал» — ТОЛЬКО её дамп. Дампы сняты нашим CTFAK-CPP
(clean-room, `/home/user/FNAF1-Recomp/ctfak-cppnew/ctfak-cpp`):

| Игра | exe | Фреймов | Групп | Картинок | Звуков | Объектов | Fusion build |
|---|---|---|---|---|---|---|---|
| FNAF1 | FiveNightsatFreddys.exe (Steam v1.132) | 17 | 435 (офис) | 605 | ~50 | — | 288 |
| FNAF2 | FiveNightsatFreddys2.exe | 27 | **1301** (офис 751) | 804 | 66 (wav) | 452 | 288 |
| FNAF3 | FiveNightsatFreddys3.exe | 26 | **1526** (офис 773) | 1066 | 70 (wav) | 577 | 288 |
| FNAF4 | FiveNightsatFreddys4.exe | 19 | **1159** (level 480) | 1281 | 72 (wav) | 405 | 288 |
| SL | SisterLocation.exe (950 МБ!) | 36 | **3037** (custom level 501) | **5260** | 392 (362 wav + 30 mp3) | 788 | **286** |

Дампы: `ctfak-cpp/build/Dumps/Five Nights at Freddys{, 2, 3, 4}/Sister Location/`
(Events/*.txt + ALL_EVENTS.txt, JSON/application.json, Images/, Sounds/, Packed Data/, RecompPack/).

Особенности дампов:
- **FNAF4**: офис = фрейм «level» 1300×768; миниигры Plushtrap/BB отдельными
  фреймами; Cutscenes 5120×3840; nightmare jumpscare; lockbox/extras.
- **SL**: это сплошные покомнатные фреймы (Elevator/Vent crawl/Ballora
  Gallery/Breaker Room/Funtime Auditorium/Parts and Service ×2/Under Desk…),
  «8-bit Baby Game» шириной **12800×720**, «Final Encounter» 251 группа,
  Custom menu/level; Fusion build **286** (старее остальных — инструмент
  переварил); в паке 392 звука: 178 полных WAV/PCM и 214 исходных MP3,
  которые декодируются dr_mp3 непосредственно в игре (см.
  `docs/AUDIO.md` раздел v2.93).

## Слои

```
┌────────────────────────────────────────────────────────────┐
│ CORE (app shell) — main.cpp + общие системы                │
│  D3D9/Metal-устройство и цикл 60 Гц, SpriteBatch/рендер-   │
│  таргеты,                                                   │
│  TextRenderer, PakLoader, AudioSystem (XAudio2 dB-микшер), │
│  InputSystem (XInput/SDL3 → общий GameInput), фейды,       │
│  XShowMessageBoxUI-обвязка,                                │
│  XContent/Progress-обвязка, ачивки-пайплайн, DebugConsole  │
├────────────────────────────────────────────────────────────┤
│ AppModule (контракт, include/AppModule.h)                  │
│  Name/PakName/Load/Unload/Tick/Render/WantsExit            │
├──────────────┬──────────────┬──────────────────────────────┤
│ FNaF1Module  │ FNaF2Module  │ FNaF3Module                  │
│ (живёт пока  │ (заглушка)   │ (заглушка)                   │
│ в main.cpp)  │              │                              │
└──────────────┴──────────────┴──────────────────────────────┘
```

Ядро НЕ включает игровые заголовки и говорит с игрой только через
AppModule. Модуль не владеет устройством и циклом: получает AppServices
(audio/pak/batch/text) и очередит квадры между Begin/End ядра.

Ввод преобразуется в общий `GameInput` из платформенного снимка контроллера.
Xbox использует XInput; macOS-адаптер SDL3 принимает геймпад и клавиатуру
(WASD/JLIK, стрелки, Q/E, 1/2, Space, Backspace, Return).

В `CMakeLists.txt` добавлена нативная цель `fnaf_macos`: SDL3 создаёт окно,
обрабатывает ввод и диалоги, Metal выполняет рендеринг, а существующий цикл
FNAF1 запускается через отдельный реестр только с FNAF1. Достижения сохраняются
локально; прогресс пишется в
`~/Library/Application Support/FNAFRecomp/FNAFRecomp`. SDL3 управляет звуком,
сохраняя little-endian PCM для macOS. Функции Xbox Ring of Light на macOS
намеренно пустые. Для запуска положите `fnaf1.pak` рядом с исполняемым файлом.
Проверка полного игрового запуска ожидает этот оригинальный pak, которого в
рабочем пространстве нет.

На macOS с установленным SDL3:

```sh
cmake -S FNAF1-Recomp-proj -B /tmp/fnaf-macos-build -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build /tmp/fnaf-macos-build
ctest --test-dir /tmp/fnaf-macos-build --output-on-failure
```

Запуск: `/tmp/fnaf-macos-build/fnaf_macos`. Для runtime Metal smoke test
используйте `-DFNAF_RUN_METAL_SMOKE_TESTS=ON`; он открывает отдельное окно и
проверяет один кадр рендеринга.

`PakLoader` также содержит путь загрузки и освобождения Metal-текстур для
eager-загрузки; `LoadStreaming` на macOS явно возвращает `false`. CMake
собирает этот загрузчик со строгими предупреждениями, но его работа пока
не проверена на реальных текстурах пака и не подключена к игровому циклу.
Опциональный Metal smoke test проверяет размеры/форматы и преобразование
тестовых блоков RGBA8, DXT1 и DXT5.
Общий `TextRenderer` также используется приложением на macOS: ImageIO/CoreGraphics
декодируют встроенный PNG-атлас, который загружается как RGBA-текстура Metal.

Реестр: `AppRegistry` (include/AppRegistry.h, src/AppRegistry.cpp).
Сейчас активен всегда FNAF1; селектор на титуле — stage 5.

## Контракт (include/AppModule.h)

```cpp
struct AppServices { AudioSystem* audio; PakLoader* pak;
                     SpriteBatch* batch; TextRenderer* text; };
class AppModule {
  virtual const char* Name()   const = 0;  // "FNAF1"
  virtual const char* PakName() const = 0; // "fnaf1.pak"
  virtual bool Load(AppServices&) = 0;     // false -> missing-pak UI ядра
  virtual void Unload() = 0;
  virtual void Tick(f32 dt) = 0;           // фикс 60 Гц
  virtual void Render() = 0;               // очередит квадры, не трогает device
  virtual bool WantsExit() const = 0;      // force-close Голден Фредди и т.п.
};
```

## Что общего у трёх игр (остаётся в core)

- Формат паков — то же семейство Clickteam 2.5 (build 288 у всех трёх);
  PakLoader переиспользуется, меняется только имя .pak.
- XAudio2 dB-микшер с каналами — схема 1:1 как в FNAF1 (у каждой игры
  своя раскладка каналов, но АПИ общий).
- XInput, фейды, message boxes, XContent-обвязка, ачивки-пайплайн,
  SpriteBatch/TextRenderer, DebugConsole, DEV-браузер спрайтов.

## Что у каждой игры своё (модуль)

**v2.167 — у каждой игры свой файл модуля.** Адаптеры (классы
AppModule) разъехались по играм, как у них уже было у FNaF World /
Fury's Rage / Freddy in Space 2:

| игра | игра/рендер | адаптер (модуль) |
|---|---|---|
| FNAF1 | `Game`/`GameRender` в main.cpp | `src/AppModules.cpp` (стадия 1) |
| FNAF2 | `FNaF2Game`/`FNaF2Render` | `src/FNaF2Module.cpp` + `include/FNaF2Module.h` |
| FNAF3 | `FNaF3Game`/`FNaF3Render` | `src/FNaF3Module.cpp` + `include/FNaF3Module.h` |
| FNAF4 | `FNaF4Game`/`FNaF4Render` | `src/FNaF4Module.cpp` + `include/FNaF4Module.h` |
| SL | `SLGame`/`SLRender` | `src/SLModule.cpp` + `include/SLModule.h` |
| FNaF World | `FNaFWorldGame`/`FNaFWorldRender` | `src/FNaFWorldModule.cpp` |
| Fury's Rage | `FuryRageGame`/`FuryRageRender` | `src/FuryRageModule.cpp` |
| Freddy in Space 2 | `FIS2Game`/`FIS2Render` | `src/FIS2Module.cpp` |

`include/AppModules.h` теперь только объявляет FNAF1-модуль и
подключает заголовочные файлы остальных адаптеров. Игровая логика,
которую раньше держал модуль, уехала в игру: панорама офиса FNAF2 и
ночной звонок («call 1b»..«call 6b», дамповские группы 596-601) живут
в `FNaF2Game` (у звонка теперь дамповский канал 21).

| | FNAF1 | FNAF2 | FNAF3 |
|---|---|---|---|
| Экран офиса | 1600×720, панорама+Perspective.mfx | 1600×768, панорама, БЕЗ фонарика нет | 2000×768, панорама шире |
| Ключевая механика | камеры+двери+свет | фонарик, вентиляция, шкатулка, маска | фонарик+шкатулка, вентиляция, PHANTOM'ы, minigames |
| Кадры-особенности | creepy start/end | dream 2500×768, 8bit (108 групп), error/error 2, rare1 ×3 | cutscenes (190 групп), атари-кадры 3072×2304: BB/Mangle/Toy Chica/GFreddy/RWQFSFASXC/Marion, bad/good end |
| Сейв | `freddy` (XContent) | свой layout (сверять с дампом) | свой layout |
| Звук | 52 wav, все PCM (один 8-битный, пак v1 — не трогаем) | 66 wav, из них 18 восьмибитных 8000 Гц (звонки) — пак v1 с полными RIFF | 70 wav, все PCM — пак v1 |

Внимание: размеры экранов в дампах 1024×768/1600×768 — это координаты
Fusion, НЕ финальные 1280×720; правило пересчёта то же, что у FNAF1.

## План миграции (не ломая работающую FNAF1)

- **Stage 1 (v2.28, сделано)**: контракт AppModule, реестр, модули;
  FNAF1 продолжает работать напрямую из main.cpp; баннер печатает модуль.
- **Stage 2**: состояние игры (GAME_STATE_* диспетчер и тик-блок)
  переезжает в FNaF1Module::Tick/Render; main.cpp оставляет только ядро
  (device/loop/input/fades). `exit(0)` Голден Фредди → `RequestExit()`.
- **Stage 3**: аудио-колбэки (OnJumpscare/OnPowerOut/...) → внутрь модуля;
  core даёт только AudioSystem*.
- **Stage 4**: PakAssets.h делится на общий минимум и per-game таблицы;
  g_pak грузит пак выбранного модуля; Progress получает per-game layout
  (общая XContent-обвязка, разные имена файлов/поля).
- **Stage 5**: boot-селектор (LB/RB на титуле ядра до Load модуля) +
  missing-pak флоу по PakName() модуля.
- **Stage 6**: FNAF2 — по дампу `Five Nights at Freddys 2` (офис = фрейм 3,
  751 группа: счётчики "viewing"/"lit?", объекты "new chica" и пр.).
- **Stage 7**: FNAF3 — по дампу `Five Nights at Freddys 3` (office = фрейм 3
  2000×768; cutscenes; атари-минигеймы — отдельные фреймы 3072×2304).

## Верификация CTFAK-CPP (тест 12.09.2026)

Оба exe прочитались без ошибок: стандартное CF2.5-шифрование снялось,
zlib/LZ4 распаковались, PNG/звуки/event-листинги полные. Замечаний к
инструменту нет; события рендерятся читаемо (условия/действия/параметры).

## Repack: Recomp Pack (тул #10 CTFAK-CPP)

Восстановлен 12.09.2026: код жил в `src/plugins/RecompPack.{h,cpp}` с
первых коммитов, но не был ни зарегистрирован в `builtinTools()`
(src/plugins/Plugin.cpp), ни добавлен в CMakeLists — поэтому в списке
тулов его не было. Теперь 10 tool(s), имя пака выводится из имени игры
(fnaf1/fnaf2/fnaf3.pak).

Собранные паки (GPU-ready: DXT1/DXT5 текстуры, big-endian, магия 'FNAF',
**текущий формат v1**). PCM-WAV хранится целиком с RIFF-заголовком; MP3
остаётся сжатым и декодируется в игре через `dr_mp3`. Ogg по-прежнему
конвертируется при репаке. `tools/verify_pak.py` проверяет и WAV-чанки, и
точное совпадение MP3 с источником:

| Пак | Текстуры | WAV/PCM | MP3 в игре | Размер |
|---|---|---:|---:|---:|
| RecompPack/fnaf1.pak | 605 (245 DXT1 + 360 DXT5) | 52 | — | 254 МБ (v1, не трогаем) |
| RecompPack/fnaf2.pak | 804 (202 DXT1 + 602 DXT5) | 66 (18 из 8-бит) | — | 246 МБ |
| RecompPack/fnaf3.pak | 1066 (237 DXT1 + 829 DXT5) | 70 | — | 223 МБ |
| RecompPack/fnaf4.pak | 1281 (818 DXT1 + 463 DXT5) | 72 | — | 358 МБ |
| RecompPack/sisterlocation.pak | 5260 (2791 DXT1 + 2469 DXT5) | 178 | 214 | 1450.6 МиБ |
| RecompPack/fnafworld.pak | 7660 (395 DXT1 + 7265 DXT5) | 211 | 83 | 416.4 МиБ |
| RecompPack/ffps.pak | 2560 (285 DXT1 + 2275 DXT5) | 77 | 186 | 844.9 МиБ |
| RecompPack/ucn.pak | 2115 (115 DXT1 + 2000 DXT5) | 58 | 250 | 468.1 МиБ |

Рядом: `pak_manifest.json` (полная раскладка; у каждого звука теперь и
`sourceFormat` — wav/mp3) и `asset_mapping.hpp` (ground-truth таблица
{handle,name,w,h,alpha} — подfeed для per-game таблиц stage 4).
