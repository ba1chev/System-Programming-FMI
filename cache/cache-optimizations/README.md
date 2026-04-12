# Cache-Conscious Sorting Benchmarks

Практическа симулация на статията **"The Influence of Caches on the Performance of Sorting"** (LaMarca & Ladner, 1999) върху Apple Silicon M4 Pro.

## Какво мерим

- **Време** (wall-clock) за всеки алгоритъм
- **Hardware performance counters** чрез Apple `kperf`/`kperfdata` frameworks:
  - CPU cycles, instructions
  - L1D cache misses (load & store)
  - L2 cache misses
  - Branch mispredictions

## Алгоритми

| Алгоритъм | Описание |
|---|---|
| `quicksort` | Стандартен quicksort (last-element pivot) |
| `quicksort_tuned` | Median-of-3 pivot + insertion sort за малки partitions |
| `mergesort` | Стандартен top-down mergesort |
| `mergesort_tuned` | Bottom-up mergesort с insertion sort за малки runs + pre-allocated buffer |
| `radixsort_8bit` | LSD radix sort, 8-bit radix (256 buckets) |
| `radixsort_4bit` | LSD radix sort, 4-bit radix (16 buckets) — по-малко cache misses per pass |

## Компилация и изпълнение

```bash
# Компилация (задължително с -O2)
g++ -std=c++17 -O2 -o benchmark main.cpp

# С hardware counters (изисква root)
sudo ./benchmark

# Само с time measurements (без root)
./benchmark --no-counters
```

## Визуализация

```bash
python3 file.py
```

Генерира графики:
- Време на елемент (ns/item)
- Cycles per item (в стила на фигурата от статията)
- L1D / L2 cache misses per item
- Instructions per item
- IPC (Instructions Per Cycle)
- Bar chart сравнение: оригинал vs cache-tuned

## Зависимости

```bash
pip install -r requirements.txt
```

## Структура

- `main.cpp` — сортиращи алгоритми + benchmark
- `kpc_wrapper.h` — C++ wrapper за Apple `kperf`/`kperfdata` hardware counters
- `file.py` — визуализация на резултатите
- `result.csv` — изходни данни (long-format CSV)
