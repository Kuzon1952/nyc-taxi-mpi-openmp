# NYC Taxi speed: sequential, OpenMP, MPI and MPI + OpenMP

Coursework for «Архитектура суперкомпьютеров», SPbPU, 2026.
Author: Md Shamin Yasir Ovi, group 5130201/40102. Teacher: Чуватов М. В.

*Русская версия — ниже.*

## What the program does

It reads 1,458,644 taxi trips from the Kaggle dataset **NYC Taxi Trip Duration** and finds when taxis are slowest, by **hour of the day** (0–23) and by **day of the week** (Mon–Sun).

For each trip it:
1. takes the pickup hour and the day of the week from `pickup_datetime`;
2. computes the distance from the pickup and dropoff coordinates with the haversine formula (R = 6 371 000 m);
3. skips bad trips: duration outside 60…21 600 s or distance outside 100…100 000 m;
4. adds the trip to its hour cell and its day cell: count + 1, time + seconds, distance + metres.

At the end it prints, for every hour and day: number of trips, average duration, average distance and average speed (`v = 3.6 · ΣD / ΣT`, km/h).

The same task is solved in four versions. All sums are integers, so every version prints **exactly the same output**, byte for byte.

| Version | File | How the file is split | How results are merged |
|---|---|---|---|
| 1. Sequential | `seq.cpp` | not split | — |
| 2. OpenMP | `omp.cpp` | between threads | `#pragma omp critical` |
| 3. MPI | `mpi_omp.cpp`, `OMP_NUM_THREADS=1` | between processes (nodes) | `MPI_Reduce(MPI_SUM)` |
| 4. MPI + OpenMP | `mpi_omp.cpp`, `OMP_NUM_THREADS=2` | between nodes, then threads | `critical`, then `MPI_Reduce` |

The file is split by bytes: part `i` of `n` is `[L·i/n, L·(i+1)/n)`. A line belongs to the part where it starts, so no line is lost or counted twice.

## Files

| File | Purpose |
|---|---|
| `common.h` | shared code: `Stats`, `haversine`, `day_of_week`, `process_line`, `process_range`, `read_file`, `print_stats` |
| `seq.cpp` | version 1, sequential (reference) |
| `omp.cpp` | version 2, OpenMP |
| `mpi_omp.cpp` | versions 3 and 4, MPI and MPI + OpenMP |
| `Makefile` | builds `seq`, `omp`, `mpi_omp` |
| `hosts` | MPI hostfile: `cn01`…`cn04`, one process per node |
| `run.sh` | runs all four versions once and compares the outputs with `cmp` |
| `bench.sh` | runs every configuration 5 times and prints average times |
| `report_data/` | benchmark results used in the report |

## Requirements

- Linux (tested on Debian 13), on every machine
- `g++` with OpenMP and Open MPI (`mpicxx`, `mpirun`) on the manager node; Open MPI runtime on the compute nodes
- `make` (optional; you can run the `g++` commands from the `Makefile` by hand)
- passwordless SSH from the manager to every compute node; the node names (`cn01`…`cn04`) must resolve, e.g. through `/etc/hosts`

Test cluster: 5 VirtualBox VMs (manager + cn01–cn04), 2 vCPU each, in one NAT network.

## How to run

### 1. Get the data

Download `train.csv` (about 200 MB) from Kaggle: <https://www.kaggle.com/c/nyc-taxi-trip-duration/data>.
It is not included in this repository.

### 2. Put the files on the manager

The scripts expect everything in `~/taxi`:

```bash
mkdir -p ~/taxi
# copy all files from this repository and train.csv into ~/taxi
cd ~/taxi
cp hosts ~/hosts          # run.sh and bench.sh use ~/hosts
```

### 3. Build

```bash
make
```

or by hand:

```bash
g++ -O2 seq.cpp -o seq
g++ -O2 -fopenmp omp.cpp -o omp
mpicxx -O2 -fopenmp mpi_omp.cpp -o mpi_omp
```

### 4. Copy the MPI program and the data to every node

The program and `train.csv` must be at the same path on every node:

```bash
for h in cn01 cn02 cn03 cn04; do
  ssh $h mkdir -p ~/taxi
  scp mpi_omp train.csv $h:~/taxi/
done
```

Check that all nodes answer:

```bash
mpirun --hostfile ~/hosts -np 4 hostname
```

### 5. Run

All four versions and the check:

```bash
bash run.sh
```

Or one by one:

```bash
./seq train.csv > out_seq.txt
OMP_NUM_THREADS=2 ./omp train.csv > out_omp.txt
mpirun -x OMP_NUM_THREADS=1 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_mpi.txt
mpirun --bind-to none -x OMP_NUM_THREADS=2 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_hyb.txt
cmp out_seq.txt out_omp.txt && cmp out_seq.txt out_mpi.txt && cmp out_seq.txt out_hyb.txt && echo SAME
```

`--bind-to none` is needed for the hybrid version: by default Open MPI binds each process to one core, and the second thread gives no speedup.

The result table goes to the `out_*.txt` file. The time goes to the screen: `read` is reading the file, `compute` is processing, `total` is both. The first run after a pause reads from disk and is slower; run it twice.

Average times over 5 runs:

```bash
bash bench.sh
```

## Results

Compute time on the test cluster:

| Version | Cores | Compute, s | Speedup |
|---|---|---|---|
| Sequential | 1 | 0.866 | 1.00 |
| OpenMP | 2 | 0.504 | 1.72 |
| MPI | 4 | 0.316 | 2.74 |
| MPI + OpenMP | 4 × 2 | 0.192 | 4.51 |

All four outputs are identical (`cmp` → SAME). 1,440,452 trips counted, 18,192 skipped.

- Slowest: 8:00–18:00, about 12.5–13 km/h (minimum 12.54 km/h at 9:00).
- Fastest: 5:00, 27.29 km/h.
- By day: Wednesday and Thursday are slowest (13.7 km/h), Sunday is fastest (17.6 km/h).

The speedup is below 8 because reading the file, starting threads and sending results are not parallel (Amdahl's law).

---

# Скорость такси Нью-Йорка: последовательно, OpenMP, MPI и MPI + OpenMP

Курсовая работа по дисциплине «Архитектура суперкомпьютеров», СПбПУ, 2026.
Выполнил: Ови Мд Шамин Ясир, гр. 5130201/40102. Преподаватель: Чуватов М. В.

## Что делает программа

Программа читает 1 458 644 поездки из датасета Kaggle **NYC Taxi Trip Duration** и определяет, когда такси едет медленнее всего — по **часам суток** (0–23) и по **дням недели** (Пн–Вс).

Для каждой поездки:
1. из `pickup_datetime` берётся час посадки и день недели;
2. по координатам посадки и высадки считается расстояние по формуле гаверсинусов (R = 6 371 000 м);
3. ошибочные поездки отбрасываются: длительность вне 60…21 600 с или расстояние вне 100…100 000 м;
4. поездка добавляется в ячейку своего часа и своего дня: количество + 1, время + секунды, расстояние + метры.

В конце для каждого часа и дня печатаются: количество поездок, среднее время, среднее расстояние и средняя скорость (`v = 3,6 · ΣD / ΣT`, км/ч).

Задача решена в четырёх версиях. Все суммы целые, поэтому все версии выводят **одинаковый результат** побайтно.

| Версия | Файл | Разбиение файла | Сборка результатов |
|---|---|---|---|
| 1. Последовательная | `seq.cpp` | нет | — |
| 2. OpenMP | `omp.cpp` | между потоками | `#pragma omp critical` |
| 3. MPI | `mpi_omp.cpp`, `OMP_NUM_THREADS=1` | между процессами (узлами) | `MPI_Reduce(MPI_SUM)` |
| 4. MPI + OpenMP | `mpi_omp.cpp`, `OMP_NUM_THREADS=2` | между узлами, затем потоками | `critical`, затем `MPI_Reduce` |

Файл делится по байтам: часть `i` из `n` — это `[L·i/n, L·(i+1)/n)`. Строка принадлежит той части, где она начинается, поэтому ни одна строка не теряется и не считается дважды.

## Файлы

| Файл | Назначение |
|---|---|
| `common.h` | общий код: `Stats`, `haversine`, `day_of_week`, `process_line`, `process_range`, `read_file`, `print_stats` |
| `seq.cpp` | версия 1, последовательная (эталон) |
| `omp.cpp` | версия 2, OpenMP |
| `mpi_omp.cpp` | версии 3 и 4, MPI и MPI + OpenMP |
| `Makefile` | сборка `seq`, `omp`, `mpi_omp` |
| `hosts` | hostfile для MPI: `cn01`…`cn04`, по одному процессу на узел |
| `run.sh` | запускает все четыре версии и сравнивает результаты через `cmp` |
| `bench.sh` | запускает каждую конфигурацию 5 раз и печатает среднее время |
| `report_data/` | результаты замеров, использованные в отчёте |

## Требования

- Linux (проверено на Debian 13) на всех машинах
- на управляющем узле: `g++` с OpenMP и Open MPI (`mpicxx`, `mpirun`); на вычислительных узлах — Open MPI
- `make` (необязательно: команды `g++` из `Makefile` можно выполнить вручную)
- вход по SSH без пароля с управляющего узла на все вычислительные; имена узлов (`cn01`…`cn04`) должны разрешаться, например через `/etc/hosts`

Тестовый кластер: 5 виртуальных машин VirtualBox (manager + cn01–cn04), по 2 vCPU, в одной NAT-сети.

## Как запустить

### 1. Данные

Скачать `train.csv` (около 200 МБ) с Kaggle: <https://www.kaggle.com/c/nyc-taxi-trip-duration/data>.
В репозиторий файл не входит.

### 2. Файлы на управляющем узле

Скрипты ожидают всё в каталоге `~/taxi`:

```bash
mkdir -p ~/taxi
# скопировать все файлы репозитория и train.csv в ~/taxi
cd ~/taxi
cp hosts ~/hosts          # run.sh и bench.sh используют ~/hosts
```

### 3. Сборка

```bash
make
```

или вручную:

```bash
g++ -O2 seq.cpp -o seq
g++ -O2 -fopenmp omp.cpp -o omp
mpicxx -O2 -fopenmp mpi_omp.cpp -o mpi_omp
```

### 4. Копирование программы и данных на узлы

Программа и `train.csv` должны лежать по одному и тому же пути на всех узлах:

```bash
for h in cn01 cn02 cn03 cn04; do
  ssh $h mkdir -p ~/taxi
  scp mpi_omp train.csv $h:~/taxi/
done
```

Проверка, что все узлы отвечают:

```bash
mpirun --hostfile ~/hosts -np 4 hostname
```

### 5. Запуск

Все четыре версии и проверка:

```bash
bash run.sh
```

Или по одной:

```bash
./seq train.csv > out_seq.txt
OMP_NUM_THREADS=2 ./omp train.csv > out_omp.txt
mpirun -x OMP_NUM_THREADS=1 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_mpi.txt
mpirun --bind-to none -x OMP_NUM_THREADS=2 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_hyb.txt
cmp out_seq.txt out_omp.txt && cmp out_seq.txt out_mpi.txt && cmp out_seq.txt out_hyb.txt && echo SAME
```

`--bind-to none` нужен для гибридной версии: по умолчанию Open MPI привязывает процесс к одному ядру, и второй поток не даёт ускорения.

Таблица результатов записывается в файл `out_*.txt`, время выводится на экран: `read` — чтение файла, `compute` — обработка, `total` — всё вместе. Первый запуск после паузы читает файл с диска и идёт медленнее — запустите дважды.

Среднее время по 5 запускам:

```bash
bash bench.sh
```

## Результаты

Время вычислений на тестовом кластере:

| Версия | Ядер | Вычисления, с | Ускорение |
|---|---|---|---|
| Последовательная | 1 | 0,866 | 1,00 |
| OpenMP | 2 | 0,504 | 1,72 |
| MPI | 4 | 0,316 | 2,74 |
| MPI + OpenMP | 4 × 2 | 0,192 | 4,51 |

Все четыре результата совпадают (`cmp` → SAME). Учтено 1 440 452 поездки, отброшено 18 192.

- Медленнее всего: 8:00–18:00, около 12,5–13 км/ч (минимум 12,54 км/ч в 9:00).
- Быстрее всего: 5:00, 27,29 км/ч.
- По дням: медленнее среда и четверг (13,7 км/ч), быстрее воскресенье (17,6 км/ч).

Ускорение меньше 8, потому что чтение файла, запуск потоков и пересылка результатов не распараллеливаются (закон Амдала).
