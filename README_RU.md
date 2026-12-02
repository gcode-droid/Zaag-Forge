# ZAAG LOOPA — Modular Zaag Kick Constructor

VST3-синтезатор для Windows x64, предназначенный для создания Rawstyle / Zaag Kicks в FL Studio и других DAW.

## Сборка Windows VST3

1. Откройте репозиторий на GitHub.
2. Перейдите во вкладку **Actions** → **Build Windows VST3**.
3. Запустите **Run workflow** для нужной ветки.
4. После завершения сборки скачайте артефакт **ZAAG-LOOPA-Windows-x64-VST3**.
5. Распакуйте ZIP и скопируйте папку `ZAAG LOOPA.vst3` в `C:\Program Files\Common Files\VST3\`.
6. Перезапустите или просканируйте плагины в DAW.

## Текущая основа

- Инструментальный VST3, реагирующий на MIDI-ноты.
- Синтезируемые kick body, pitch drop, sub и zaag tail.
- Два осциллятора, FM, distortion и wavefolding.
- Сохранение состояния параметров через JUCE APVTS.
- Жёлто-чёрная кладбищенская визуальная тема с крутилками-надгробиями.

## Совместимость

Внутренние VST3 bundle/manufacturer идентификаторы сохранены при переименовании, чтобы минимизировать риск потери совместимости с существующими проектами. Отображаемое имя и имя bundle теперь ZAAG LOOPA.
