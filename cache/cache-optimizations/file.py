import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

from pandas import DataFrame
from matplotlib.ticker import ScalarFormatter

CPU_FREQ_HZ = 4.5e9  # M4 Pro P-core up to ~4.5 GHz

def load_csv(file_name: str) -> DataFrame:
    return pd.read_csv(file_name)

def plot_absolute_time(data_frame: DataFrame):
    plt.figure(figsize=(10, 6))
    plt.plot(data_frame['size'], data_frame['quicksort_ms'], 'o-', label='Quicksort', linewidth=2, markersize=8)
    plt.plot(data_frame['size'], data_frame['mergesort_ms'], 's-', label='Merge Sort', linewidth=2, markersize=8)
    plt.plot(data_frame['size'], data_frame['radixsort_ms'], '^-', label='Radix Sort', linewidth=2, markersize=8)
    
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Брой елементи (n)', fontsize=12)
    plt.ylabel('Време (ms)', fontsize=12)
    plt.title('Сравнение на сортиращи алгоритми (log-log скала)', fontsize=14)
    plt.legend(fontsize=11, loc='upper left')
    plt.grid(True, which='both', alpha=0.3)
    plt.tight_layout()
    plt.show()

def plot_time_per_element(data_frame: DataFrame):
    plt.figure(figsize=(10, 6))
    
    qs_per = data_frame['quicksort_ms'] / data_frame['size'] * 1e6
    ms_per = data_frame['mergesort_ms'] / data_frame['size'] * 1e6
    rs_per = data_frame['radixsort_ms'] / data_frame['size'] * 1e6
    
    plt.plot(data_frame['size'], qs_per, 'o-', label='Quicksort', linewidth=2, markersize=8)
    plt.plot(data_frame['size'], ms_per, 's-', label='Merge Sort', linewidth=2, markersize=8)
    plt.plot(data_frame['size'], rs_per, '^-', label='Radix Sort', linewidth=2, markersize=8)
    
    plt.xscale('log')
    plt.xlabel('Брой елементи (n)', fontsize=12)
    plt.ylabel('Наносекунди на елемент', fontsize=12)
    plt.title('Време на елемент — визуализация на кеш ефектите', fontsize=14)
    plt.legend(fontsize=11)
    plt.grid(True, which='both', alpha=0.3)
    
    plt.axvline(x=32768, color='gray', linestyle='--', alpha=0.5)
    plt.axvline(x=3145728, color='gray', linestyle='--', alpha=0.5)
    ylim = plt.ylim()
    plt.text(32768, ylim[1] * 0.9, ' L1 (128KB)', fontsize=9, color='gray')
    plt.text(3145728, ylim[1] * 0.9, ' L2 (12MB)', fontsize=9, color='gray')
    
    plt.tight_layout()
    plt.show()

def plot_normalized_by_complexity(data_frame: DataFrame):
    plt.figure(figsize=(10, 6))
    
    n = data_frame['size']
    qs_norm = data_frame['quicksort_ms'] / (n * np.log2(n)) * 1e6
    ms_norm = data_frame['mergesort_ms'] / (n * np.log2(n)) * 1e6
    rs_norm = data_frame['radixsort_ms'] / n * 1e6
    
    plt.plot(n, qs_norm, 'o-', label='Quicksort / (n·log n)', linewidth=2, markersize=8)
    plt.plot(n, ms_norm, 's-', label='Merge Sort / (n·log n)', linewidth=2, markersize=8)
    plt.plot(n, rs_norm, '^-', label='Radix Sort / n', linewidth=2, markersize=8)
    
    plt.xscale('log')
    plt.xlabel('Брой елементи (n)', fontsize=12)
    plt.ylabel('Нормализирано време (ns)', fontsize=12)
    plt.title('Реално време vs теоретична сложност', fontsize=14)
    plt.legend(fontsize=11)
    plt.grid(True, which='both', alpha=0.3)
    plt.tight_layout()
    plt.show()

def plot_speedup_vs_quicksort(data_frame: DataFrame):
    plt.figure(figsize=(10, 6))
    
    speedup = data_frame['quicksort_ms'] / data_frame['radixsort_ms']
    
    plt.plot(data_frame['size'], speedup, 'o-', color='green', linewidth=2, markersize=10)
    plt.axhline(y=1, color='red', linestyle='--', alpha=0.5, label='Равни')
    
    plt.xscale('log')
    plt.xlabel('Брой елементи (n)', fontsize=12)
    plt.ylabel('Колко пъти Radix е по-бърз от Quicksort', fontsize=12)
    plt.title('Radix Sort speedup спрямо Quicksort', fontsize=14)
    plt.legend(fontsize=11)
    plt.grid(True, which='both', alpha=0.3)
    plt.tight_layout()
    plt.show()

def plot_cycles_per_item(data_frame: DataFrame):
    plt.figure(figsize=(10, 6))
    
    qs_cycles = data_frame['quicksort_ms'] * 1e-3 * CPU_FREQ_HZ / data_frame['size']
    ms_cycles = data_frame['mergesort_ms'] * 1e-3 * CPU_FREQ_HZ / data_frame['size']
    rs_cycles = data_frame['radixsort_ms'] * 1e-3 * CPU_FREQ_HZ / data_frame['size']
    
    sizes_k = data_frame['size'] / 1000
    
    plt.plot(sizes_k, rs_cycles, 's-', label='Radix Sort', linewidth=2, markersize=8, color='black')
    plt.plot(sizes_k, qs_cycles, 'o-', label='Quicksort', linewidth=2, markersize=8, color='#1f77b4')
    plt.plot(sizes_k, ms_cycles, '^-', label='Merge Sort', linewidth=2, markersize=8, color='orange')
    
    plt.xscale('log', base=2)
    plt.xlabel('Size (K items to sort)', fontsize=12)
    plt.ylabel('Clock cycles / item', fontsize=12)
    plt.title('Cycles per item — в стила на LaMarca & Ladner (1999)', fontsize=14)
    plt.legend(fontsize=11)
    plt.grid(True, which='both', alpha=0.3)
    
    plt.gca().xaxis.set_major_formatter(ScalarFormatter())
    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    data_frame = load_csv("result.csv")
    print("Loaded data:")
    print(data_frame)
    print()
    
    plot_absolute_time(data_frame)
    plot_time_per_element(data_frame)
    plot_normalized_by_complexity(data_frame)
    plot_speedup_vs_quicksort(data_frame)
    plot_cycles_per_item(data_frame)