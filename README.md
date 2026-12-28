# LaptopCheck

Windows-приложение для пошаговой проверки ноутбука перед покупкой.

Программа объясняет, что проверять, как это сделать и какой результат считать хорошим. Данные берутся только из системы или из ручного ввода. Вымышленные температуры и случайные вердикты не используются.

## Требования

- Windows 10/11
- CMake 3.21+
- Компилятор с C++20: MinGW или MSVC
- Qt 6.5+ (Widgets, Svg)

## Сборка MinGW

```powershell
$env:PATH = "F:\Qt\Tools\mingw1310_64\bin;F:\Qt\6.10.3\mingw_64\bin;F:\build-tools\cmake-4.5.2-windows-x86_64\bin;F:\build-tools;" + $env:PATH
cmake -S . -B F:\build-temp\LaptopCheck -G Ninja -DCMAKE_PREFIX_PATH="F:\Qt\6.10.3\mingw_64" -DCMAKE_BUILD_TYPE=Release
cmake --build F:\build-temp\LaptopCheck
F:\build-temp\LaptopCheck\LaptopCheck.exe
```

Для запуска нужны DLL Qt рядом с программой. Их копирует `windeployqt`:

```powershell
F:\Qt\6.10.3\mingw_64\bin\windeployqt.exe F:\build-temp\LaptopCheck\LaptopCheck.exe
```

## Сборка Visual Studio

Откройте папку в Visual Studio 2022/2026 с компонентом C++ и укажите путь к Qt MSVC в `CMAKE_PREFIX_PATH`.

## Первый этап

Сейчас готовы каркас приложения, главное меню, навигация, универсальный мастер из 6 шагов, интерактивные проверки экрана/клавиатуры/тачпада/портов/корпуса, чтение реальных системных сведений и PDF-отчёт.

Разделы CPU, RAM, SSD, GPU, охлаждения, звука и камеры уже входят в архитектуру. Там, где полный аппаратный тест ещё не подключён, мастер явно помечен как демонстрационный и честно пишет «Недостаточно данных», если фактов мало.
