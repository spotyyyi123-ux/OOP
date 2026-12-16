# Полнотекстовый поиск по коллекции документов

Консольное приложение на C++17: инвертированный индекс, булевы запросы,
стеммер и ранжирование TF-IDF.

## Меню

```
1 - Поиск по коллекции
2 - Поиск по документу
0 - Выход
```

`1` — поиск по всей коллекции, `2` — выбор одного или нескольких документов
(номера через пробел), `0` — выход. Коллекции лежат в `data/collections/`.

## Сборка и запуск

Подробно — в [правилах сборки](docs/BUILD.md).

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
build\search.exe
```

## Тесты

```powershell
cmake --build build --target search_tests -j
ctest --test-dir build --output-on-failure
```

## Документация

- [Правила сборки](docs/BUILD.md)
- [Отчёт о покрытии тестами](docs/coverage/README.md)
