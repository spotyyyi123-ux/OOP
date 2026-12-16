# Правила сборки

## Требования

- компилятор с поддержкой C++17 (MinGW-w64 или MSVC);
- CMake 3.16+;
- для тестов — доступ к GitHub (GoogleTest загружается через `FetchContent`).

## Сборка MinGW

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
build\search.exe
```

Если CMake не может скачать GoogleTest из-за проверки SSL, укажите CA-файл
компилятора:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TLS_CAINFO=C:/Tools/mingw64/bin/curl-ca-bundle.crt
```

Чтобы собрать проект без тестов:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build -j
```

## Сборка Visual Studio

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
build\Release\search.exe
```

## Запуск

```powershell
build\search.exe
```

Если папка `build` добавлена в `PATH`, программа запускается командой `search`.

## Тесты

```powershell
cmake --build build --target search_tests -j
ctest --test-dir build --output-on-failure
```

Или напрямую:

```powershell
build\search_tests.exe
```

## Данные

Документы коллекций находятся в `data/collections/<название>/`. Источники и
лицензии перечислены в `data/collections/SOURCES.md`.
