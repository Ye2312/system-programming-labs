# Работа № 1. Ассемблер и разноязыковые программы

Вариант 9 · Модификатор F · [Отчёт в PDF](Отчет_ПР1_Иванов_БИБ244.pdf)

Все команды выполняются из каталога `asm`. Для основной сборки в Fedora нужны `make`, `gcc`, `glibc-devel` и `binutils`, для проверок — `python3` и `gdb`. Для файлов `.S` GCC вызывает GNU as. В модулях x86-64 используется синтаксис Intel.

```sh
make -j4 all SEED=9
./part1/build/lab1-print
./build/lab9-static signed 4 -5 5 --seed 9 --impl asm
```

## 1. Смена соседних битов

В [state.inc](part1/state.inc) задано слово `0x39C6`. Его двоичная запись разбивается на семь групп одинаковых битов — `00|111|00|111|000|11|0`. Между ними шесть границ, поэтому `lab1-print` печатает `6`.

Основная программа `part1/build/lab1` записывает ответы в память. В [x86.S](part1/x86.S) функция `solve_base` сравнивает 15 пар, а `solve_mod` считает единицы в маске различий. Макрос `transitions` создаёт версии для слова и байта.

<details>
<summary>Проверка результата и замена входа в GDB</summary>

```sh
gdb -q -nx -batch ./part1/build/lab1 -ex 'break *done' -ex run \
  -ex 'x/1xh &input' -ex 'x/1ub &res_base' -ex 'x/1ub &res_mod' -ex 'x/1ub &ok'
```

На метке `done` ожидаются `input = 0x39c6`, `res_base = 6`, `res_mod = 6` и `ok = 1`.

Слово можно заменить без пересборки. Запустите `gdb -q -nx ./part1/build/lab1` и выполните команды ниже.

```text
starti
set {unsigned short}&input = 3
break *done
continue
x/1ub &res_base
x/1ub &res_mod
x/1ub &ok
continue
quit
```

У слова `0000000000000011` один переход. Обе функции возвращают 1, флаг совпадения тоже равен 1.

</details>

## 2. Поэлементный максимум

Пример с зерном 9 даёт следующий результат.

```text
seed=9
a: -3 -2 -2 -4
b: -1 -1 -5 2
max: -1 -1 -2 2
```

```text
./build/lab9-static signed|unsigned N MIN MAX [--seed U64] [--impl asm|inline|ref] [--quiet]
```

- `N` задаёт число пар. Границы `MIN` и `MAX` включены. В режиме `signed` элементы имеют тип `int32_t`, в режиме `unsigned` — `uint32_t`.
- Параметр `--seed` задаёт начальное значение генератора SplitMix64. Без него программа берёт значение из часов. С `--quiet` печатается только зерно.
- По умолчанию вызывается [ассемблерный модуль](part2/core.S). Другие реализации — [вставка в C](part2/inline.c) и [эталон на C](part2/ref.c). Прототипы и структуры объявлены в [lab.h](part2/lab.h).

`lab9-static` использует архив `liblab.a`. Те же параметры принимают сборка с `liblab.so` и версия без libc.

```sh
./build/lab9-shared unsigned 8 0 4294967295 --seed 27 --impl inline
./build/lab9-nolibc signed 4 -5 5 --seed 9 --impl ref
```

## Тесты

```sh
make test SEED=9
make check SEED=9
```

Для общего прогона `SEED` задаётся десятичным числом от 1 до 4294967295 без ведущих нулей.

| Проверка | Что проверяется |
|---|---|
| `make test`, часть 1 | Сборка с `-DSELFTEST -DSEED=9` перебирает 65 536 слов и 256 байтов. Отдельно проверяется печать ответов от 0 до 15. |
| `make test`, часть 2 | [Тесты библиотек](part2/test.c) сравнивают три реализации на 100 000 наборах и проверяют границы массивов, статусы, регистры и обратные вызовы. [Тесты программ](cli/check.c) проверяют вывод и коды завершения трёх сборок. Лимит одного запуска — 20 секунд. |
| `make check` | [Скрипт GDB](part1/debug.py) подставляет входы в память и сверяет оба результата с независимым эталоном. При зерне 9 проверяется 66 слов. Журнал — `part1/build/check.log`. |

<details>
<summary>Проверка соглашения о вызовах и границ массивов</summary>

Прототипы тестовых функций находятся в [abi.h](part2/abi.h). Обёртка [abi_invoke](part2/abi_x86.inc) проверяет сохранность RBX, RBP, R12–R15, RSP, флага направления и управляющих битов x87 и MXCSR. Обратный вызов `hostile_callback` изменяет временные регистры. Состояние цикла должно сохраниться и после его возврата.

Тест проверяет, что число обработанных пар не убывает, за один шаг увеличивается максимум на 4096 и в конце равно длине массива. При пустом входе обработчик получает 0, при ошибке параметров он не вызывается. Для обнаружения выхода за границы тест размещает буферы вплотную к недоступной странице сначала слева, затем справа.

Для разбора вызова после `make test` выполните `objdump -dr -M intel part2/build/test.o`. Поле `status` возвращается в EAX.

</details>

## Измерения и дополнительные задания

Для этих проверок в Fedora используются дополнительные пакеты.

```sh
sudo dnf install clang gcc-c++ llvm lld valgrind libasan libubsan
```

| Команда | Результат |
|---|---|
| `make -C part1 metrics` | Размеры функций и число инструкций для `0x39C6` и `0xAAAA`. Листинги в `part1/build/*.lst` |
| `make evidence` | Листинги и релокации в `build/evidence/`, флаги компиляторов в `commands.log` |
| `make bench` | Один прогрев и семь замеров для 12 КиБ и 192 МиБ. Время на элемент и контрольные суммы в `build/bench/results.csv` |
| `make sanitize` | Проверка C-кода с AddressSanitizer и UndefinedBehaviorSanitizer |
| `make valgrind` | Проверка обращений к памяти в машинном коде |
| `make extras` | Сборка ELF и PE32+ средствами LLVM, запуск ELF и вызовы из C++ и Python |
| `make fuzz-mutations` | Сравнение ассемблера с эталоном на изменяемых входах в течение 600 секунд процессорного времени |
| `make clean` | Удаление результатов сборки и экспериментов |

[Команды для Windows, вызовы из других языков и эксперименты с RISC-V](extras/README.md)

<details>
<summary>Другие размеры массивов, libFuzzer и запуск RISC-V</summary>

Размеры массивов задаются в элементах, например `make bench SMALL_N=1024 LARGE_N=33554432`. Характеристики системы записываются в `build/bench/environment.txt`.

Для `make fuzz SEED=9` требуется Clang с libFuzzer и compiler-rt. Статистика сохраняется в `build/fuzz.log`.

В Debian 13 для R1–R3 использованы кросс-компилятор, статическая libc для RV64, QEMU user mode и LLVM.

```sh
sudo apt install build-essential clang llvm lld python3 gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu libc6-dev-riscv64-cross qemu-user gdb-multiarch
make rv-test SEED=9
riscv64-linux-gnu-objdump -d -M no-aliases part1/build/rv-lab1
riscv64-linux-gnu-readelf -Wr part2/build-rv/core.o part2/build-rv/abi.o
make -C extras r3
```

Цель `rv-test` собирает программы с помощью `riscv64-linux-gnu-gcc` и запускает их через `qemu-riscv64`. Для пошаговой проверки откройте два терминала в каталоге `asm` одной и той же ВМ. В первом запустите эмулятор и оставьте его ждать подключения.

```sh
qemu-riscv64 -g 1234 part1/build/rv-lab1
```

Во втором терминале откройте `gdb-multiarch -q -nx part1/build/rv-lab1` и введите в отладчике следующие команды.

```text
target remote 127.0.0.1:1234
break *solve_mod
continue
si
info registers a0 t0
continue
quit
```

После инструкции `srli t0, a0, 1` в `a0` остаётся исходное слово `0x39c6`, а в `t0` находится результат сдвига `0x1ce3`.

</details>

## Версии инструментов

| Среда | Версии |
|---|---|
| Fedora 45 x86-64, ядро 7.3.4-300.fc45.x86_64 | GNU Make 4.4.1, GCC 16.2.1 (20261029), GNU as 2.47.20260726, GDB 18.1, Python 3.15.0, Clang 23.1.6, Valgrind 3.28.0 |
| Debian 13 в QEMU, листинги и таблица 5 отчёта | Ядро 6.12.118, GCC 14.2.0, binutils 2.44, Clang/LLVM/LLD 19.1.7, GDB 16.3, Python 3.13.5, Valgrind 3.24.0 |
| RISC-V | GCC 14.2.0, QEMU user mode 10.0.13 |
| Мутационный фаззинг | macOS, Rosetta, Apple Clang 16.0.0 |
