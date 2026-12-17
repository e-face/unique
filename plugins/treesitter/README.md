# Плагин `file_schema` (tree-sitter)

Инструмент схемы кода для Unique: даёт модели список единиц языка
(namespace, class/struct, function/method, field, variable, typedef, enum,
macro…) с диапазонами строк.

## Что где лежит

- `plugins/treesitter/*.pro`, `languages.*`, `plugin.cpp`, `grammars/g_*.c|cpp` —
  исходники плагина, они в git. Файлы `grammars/g_*` — маленькие обёртки вида
  `#include "../../../3rdparty/tree-sitter/grammars/cpp/src/parser.c"`: они
  дают каждому `parser.c` своё имя объектного файла (у runtime и грамматик
  файлы называются одинаково — `parser.c`).
- `3rdparty/tree-sitter/runtime` — runtime tree-sitter (MIT).
- `3rdparty/tree-sitter/grammars/<lang>` — грамматики.

Оба каталога в `3rdparty/tree-sitter/` **не хранятся в git** (см. `.gitignore`).
Поэтому чистая копия репозитория плагин не соберёт, пока эти исходники не
скачаны. Порядок получения:

```
cd <корень Unique>
git clone --depth 1 https://github.com/tree-sitter/tree-sitter 3rdparty/tree-sitter/runtime
mkdir 3rdparty\tree-sitter\grammars
cd 3rdparty\tree-sitter\grammars
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-c            c
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-cpp          cpp
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-python       python
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-javascript   javascript
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-typescript   typescript
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-c-sharp      c-sharp
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-java         java
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-go           go
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-rust         rust
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-bash         bash
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-json         json
git clone --depth 1 https://github.com/tree-sitter-grammars/tree-sitter-xml        xml
git clone --depth 1 https://github.com/tree-sitter-grammars/tree-sitter-markdown markdown
git clone --depth 1 https://github.com/Isopod/tree-sitter-pascal             pascal
git clone --depth 1 https://github.com/tree-sitter/tree-sitter-php          php
git clone --depth 1 https://github.com/m-novikov/tree-sitter-sql            sql-novikov
git clone --depth 1 https://github.com/r-lib/tree-sitter-r                  r
git clone --depth 1 https://github.com/stadelmanma/tree-sitter-fortran       fortran
git clone --depth 1 https://github.com/RubixDev/tree-sitter-asm             asm
git clone --depth 1 https://github.com/briot/tree-sitter-ada                ada
```

## Сборка

```
tools\build-treesitter-plugin.cmd        Windows (MinGW 5.3 из Qt 5.9.9)
tools/build-treesitter-plugin.sh          Linux (gcc/g++)
```

Результат: `bin/plugins/treesitter.dll` / `bin/plugins/libtreesitter.so`. Unique
пересобирать не нужно: плагин подхватывается при следующем запуске, если он
лежит в `<каталог программы>/plugins`.

Внутри плагина линкуется runtime tree-sitter и все грамматики: это один
бинарник, отдельных DLL на язык нет.

## Как добавить язык

1. Скачать грамматику в `3rdparty/tree-sitter/grammars/<имя>`.
2. Добавить `plugins/treesitter/grammars/g_<id>_parser.c` с одной строкой
   `#include "../../../3rdparty/tree-sitter/grammars/<путь>/parser.c"`
   (и `g_<id>_scanner.c`, если у грамматики есть `scanner.c`).
3. Добавить строку в таблицу `kRows` в `plugins/treesitter/languages.cpp`.
4. Пересобрать плагин (Unique не пересобирается).

## Ограничения из `tool_limits.ini`

Плагин не линкует Unique, поэтому число приходит в аргументах вызова
(`max_paths` — сколько файлов можно перечислить за один вызов), а хост берёт
его из секции `[file_schema]` файла `tool_limits.ini`. Текст описания и JSON
схемы плагина содержат маркер `{{file_schema.filesMax}}` — Unique подменяет
его живым значением перед тем, как отдать описание модели
(`src/toolcatalog.cpp`, `applyLimitMarkers`). Так число в описании меняется
вместе с ini, без пересборки плагина.

Результат инструмента не ограничивается ничем: схема файла возвращается
целиком за один вызов, со всеми единицами и полными строками объявлений
(решение пользователя: бюджет символов, ограничение числа строк вывода и
продолжение по номеру строки из инструмента убраны полностью). Лимитов
вывода в плагине нет, в `tool_limits.ini` остался только `filesMax`.

Внутренние потолки сняты: обход дерева идёт на всю глубину (было 32 уровня),
файл читается целиком (было 8 МиБ), имя и текст объявления не режутся
(было 120 символов), в оглавление идёт полное объявление, включая
многострочные сигнатуры (строки соединены пробелом). Поле `has_errors` из
шапки убрано: вместо него одна строка `warning:` внутри блока, и только
когда разбор дал ноль единиц и при этом в дереве есть ошибки. В shell
присваивания (`variable_assignment`) в оглавление не попадают, функции
(`function_definition`) попадают.

## Локализация

Строки плагина локализует сам плагин (src/toolplugin.h). Английский текст в
`plugin.cpp` — исходные строки (`Code schema (tree-sitter)`, `Code schema`,
описание `file_schema`, описания параметров). Переводы лежат в обычном
UTF-8 тексте `plugins/strings/ru/treesitter.txt` и `plugins/strings/zh/treesitter.txt`
(строка = «английская исходная строка<TAB>перевод», формат и загрузчик —
`plugins/common/plugintranslate.h`, тот же у плагинов `cad` и `manifold`).
Скрипт сборки просто копирует их в `bin/plugins/strings/<lang>/treesitter.txt`
(Linux: `bin-ubuntu/plugins/strings/<lang>/treesitter.txt`). Плагин сам читает
этот файл по коду языка, который передаёт Unique через
`unique_plugin_set_language`; если файла для языка нет — остаются английские
строки. Qt-переводы, `.ts` и `lrelease` плагину не нужны. Unique строки
плагина не переводит.

## Поддержанные грамматики

cpp, c, python, javascript, typescript, csharp, java, go, rust, bash, json, xml,
markdown, pascal, php, r, fortran, assembly, ada — 19 языков.

Про SQL: готовый `parser.c` есть только у старой грамматики
(`m-novikov/tree-sitter-sql`, ABI 13) — она не собирается с современным
`tree_sitter/parser.h` (нужен исчезнувший `TSFieldMapSlice`); у поддерживаемой
`DerekStride/tree-sitter-sql` сгенерированного `parser.c` в репозитории нет
(его делает `tree-sitter generate`). Поэтому SQL в плагин не вошёл.

Грамматики взяты из официальных репозиториев `tree-sitter/*` и известных
сообществ: `tree-sitter-grammars/*` (xml, markdown), `Isopod` (pascal),
`r-lib` (r), `stadelmanma` (fortran), `RubixDev` (assembly), `briot` (ada).
Runtime — master tree-sitter (ABI 13–15).
