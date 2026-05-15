# tape_sort

Внешняя сортировка слиянием для последовательности `int32_t` через абстракцию ленты (`ITape`). Данные целиком в RAM не помещаются: вход читается кусками, каждый кусок сортируется в памяти и записывается во временный файл, затем серии файлов сливаются в несколько проходов

Вход и выход — бинарные файлы: подряд идут знаковые 4-байтовые целые в формате **little-endian int32** 

## Сборка

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build
```

Исполняемый файл: `build/tape_sort`

## Запуск

```bash
./build/tape_sort input.bin output.bin
./build/tape_sort input.bin output.bin --config tape_sort.conf
```

Если `--config` не указан, при наличии файла `tape_sort.conf` в текущей директории он подхватывается автоматически

## Конфигурация (`tape_sort.conf`)

Строки вида `ключ=значение`; всё после `#` на строке игнорируется

- `read_delay_ms`, `write_delay_ms`, `shift_delay_ms`, `rewind_delay_ms` — задержки эмуляции ленты (мс)
- `memory_limit_bytes` — лимит памяти под буферы и слияние
- `merge_streams_max` — верхняя граница числа лент в одном проходе слияния (`0` — только расчёт из `memory_limit_bytes`)
- `tmp_dir` — каталог для временных файлов-серий (по умолчанию `tmp`)

Неизвестные ключи приводят к ошибке загрузки конфига

После успешной сортировки временные `run_*.bin` и `m_*.bin` удаляются; в `tmp` может остаться только пустая папка

## Проверка вручную

```bash
python3 -c "
import struct, random
random.seed(0)
a = [random.randint(-10**6, 10**6) for _ in range(1000)]
open('build/in.bin','wb').write(struct.pack('<%di'%len(a), *a))
"
./build/tape_sort build/in.bin build/out.bin --config tape_sort.conf
python3 -c "
import struct
d = open('build/out.bin','rb').read()
x = list(struct.unpack('<%di'%(len(d)//4), d))
assert x == sorted(x)
print('ok:', len(x))
"
```

## Структура проекта

- `include/tape_interface.h` — интерфейс `ITape`
- `include/tape_factory.h`, `src/tape_factory.cpp` — фабрика лент (`FileTapeFactory`)
- `include/file_tape.h`, `src/file_tape.cpp` — лента поверх файла (little-endian int32)
- `include/tape_config.h`, `src/tape_config.cpp` — конфигурация
- `include/tape_merge_sort.h`, `src/tape_merge_sort.cpp` — алгоритм сортировки
- `tests/` — юнит-тесты (GoogleTest, подтягивается через CMake FetchContent)
