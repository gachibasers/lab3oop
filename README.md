# Lab3OOP

Лабораторна робота №3 з паралельного та багатопотокового програмування (ООП, C++17).

## Завдання

- **Task A** — Паралельне множенення матриць (послідовне та паралельне, порівняння продуктивності).
- **Task B** — Багатопотокова система обробки замовлень (`ThreadPool`, `TaskQueue`, `Worker`, `Order`).

## Збірка

```bash
mkdir build && cd build
cmake ..
cmake --build . -- -j4
```

## Запуск

```bash
./lab3oop
```

## Документація

```bash
doxygen Doxyfile
```

## Результати

Приклад виводу: `results/sample_output.txt`

Автор: antoha <gachibasers@gmail.com>
