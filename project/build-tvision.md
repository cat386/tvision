# Сборщик Turbo Vision для Windows

Откройте [build-tvision.cmd](build-tvision.cmd) и нажмите **Собрать всё**. В окне появятся текущий этап, вывод CMake и отдельные результаты Debug и Release. Если один этап заканчивается ошибкой, приложение всё равно переходит к следующей конфигурации.

Нужен CMake в `PATH` и одна из поддерживаемых конфигураций инструментов. Для Ninja и MinGW-w64 добавьте `gcc.exe` и `g++.exe` в `PATH`. Ninja можно добавить туда же или использовать поставляемый с Visual Studio. Также поддерживается Visual Studio 2022 с компонентом MSVC C++ для x64.

| Конфигурация | Библиотека | Исполняемые файлы |
| --- | --- | --- |
| Debug | `BUILD/Debug/lib/` | `BUILD/Debug/examples/` |
| Release | `BUILD/Release/lib/` | `BUILD/Release/examples/` |

Библиотека называется `libtvision.a` в MinGW или `tvision-debug.lib` / `tvision.lib` в Visual Studio. Например, галерея виджетов запускается командой `.\BUILD\Release\examples\tvwidgets.exe data`. Для `tvforms.exe` выберите каталог `examples` соответствующей сборки как рабочий. В нём находятся файлы данных, которые создают `genparts.exe` и `genphone.exe`.

Повторная сборка использует кэш и объектные файлы в тех же каталогах. Для запуска того же процесса из терминала выполните в корне проекта:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\project\build-tvision.ps1 -BuildAll
```

Проверено на Windows с Ninja и MinGW-w64. В каждом каталоге получены статическая библиотека, 11 исполняемых файлов и два файла данных `tvforms`. Повторный запуск кнопкой завершился без повторной компиляции. На отдельном проекте с ошибкой настройки Debug окно показало диагностику CMake и успешно завершило Release.
