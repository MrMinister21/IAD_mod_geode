# GD Mega Mod Menu 0.7.5 (IAD Edition) — Порт на Geode v5

Кроссплатформенный порт классического мод-меню **GD Mega Mod Menu v0.7.5 (Italian APK Downloader)** под **Geode SDK v5.11.2** для Geometry Dash **2.2081** (Windows и Android).

## Что внутри
- **Точная компоновка IAD 0.7.5**: полноэкранный 3-колоночный интерфейс (левая панель категорий ~30%, полностью прозрачный центр ~30% с обзором игры, правая панель настроек ~40%), синие разделители и подсветка активного пункта, `Hide Menu` и `Kill Menu` снизу слева.
- **Все категории и подменю оригинала**:
  - `Search Mod` (живой поиск по всем тумблерам)
  - `Rgb Icons`, `WaveFix`, `Speed Hax`, `Level Edit`, `Player Mods`, `GamePlay UI`
  - `Level Mods` -> `Mods`, `HitboxMod`, `LayoutMode`
  - `Add More Icons`
  - `Gameplay Stats Mods` -> `Cheat Indicator`, `No Clip Accuracy`, `Run Info`, `FPS Counter`, `Real FPS Counter`, `Tps Counter`, `Click Delay`, `Time Left` (все выключены по умолчанию, с настройкой позиции, X/Y, цвета, шрифта и прозрачности)
  - `Settings`, `General Mods`, `Achievements Manager`, `Stats Manager`
- **Плавающая кнопка (`MM 0.7.5`)**:
  - По умолчанию **скрыта во время активного геймплея** (включается при необходимости в `Settings -> Floating Icon in Gameplay`).
  - Отображается и корректно нажимается в главном меню и в меню паузы (`PauseLayer`, приоритет `-2000`).

---

## Сборка через GitHub Actions (Windows + Android32 + Android64)
1. Залей содержимое архива в корень своего GitHub-репозитория (`mod.json`, `CMakeLists.txt`, `src/`, `.github/`).
2. Открой вкладку **Actions** -> **Build Geode Mod (Windows & Android)**.
3. Скачай готовый `.geode` файл из артефактов сборки (`iad-mega-mod-menu-0.7.5-geode`).

## Локальная сборка на ПК
```bash
geode sdk install
geode sdk update v5.11.2
geode build
```
