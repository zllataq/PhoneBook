# PhoneBook

Курсовая работа по объектно-ориентированному программированию.

Телефонный справочник с графическим интерфейсом, реализованный на языке C++ с использованием библиотеки Qt и базы данных PostgreSQL.

## Функциональные возможности

- Добавление, удаление и редактирование контактов.
- Хранение нескольких телефонных номеров.
- Проверка данных с помощью регулярных выражений.
- Поиск по нескольким полям.
- Сортировка контактов.
- Выбор способа хранения данных: файл или PostgreSQL.
- Автоматическое создание таблиц базы данных.
- Консольный и графический интерфейсы.
- Автоматическое тестирование.

## Используемые технологии

- C++17
- STL
- Qt 6 Widgets
- Qt SQL
- PostgreSQL
- CMake
- CTest

## Сборка проекта

```bash
cmake -S . -B build-qt -DPHONEBOOK_BUILD_GUI=ON -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build-qt
```

## Запуск с файловым хранилищем

```bash
./build-qt/PhoneBook --storage file
```

## Запуск с PostgreSQL

```bash
brew services start postgresql@17
```

При первом запуске необходимо создать базу данных:

```bash
"$(brew --prefix postgresql@17)/bin/createdb" phonebook
```

Запуск приложения:

```bash
export PHONEBOOK_DB_USER="$(whoami)"
./build-qt/PhoneBook --storage postgres
```

Таблицы базы данных создаются автоматически.

## Запуск тестов

```bash
ctest --test-dir build-qt --output-on-failure
```

## Документация

- [Архитектура приложения](ARCHITECTURE.md)
- [Описание консольного приложения](TASK1.md)
- [Описание графического приложения и базы данных](TASK2.md)