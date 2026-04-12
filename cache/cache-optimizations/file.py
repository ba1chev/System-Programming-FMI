import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

from pandas import DataFrame
from matplotlib.ticker import ScalarFormatter

CPU_FREQ_HZ = 4.5e9  # M4 Pro P-core up to ~4.5 GHz

ALGO_STYLES = {
    'quicksort':       {'color': '#1f77b4', 'marker': 'o', 'ls': '-'},
    'quicksort_tuned': {'color': '#1f77b4', 'marker': 'o', 'ls': '--'},
    'mergesort':       {'color': '#ff7f0e', 'marker': 's', 'ls': '-'},
    'mergesort_tuned': {'color': '#ff7f0e', 'marker': 's', 'ls': '--'},
    'radixsort_8bit':  {'color': '#2ca02c', 'marker': '^', 'ls': '-'},
    'radixsort_4bit':  {'color': '#2ca02c', 'marker': '^', 'ls': '--'},
}

ALGO_LABELS = {
    'quicksort':       'Quicksort',
    'quicksort_tuned': 'Quicksort (tuned)',
    'mergesort':       'Mergesort',
    'mergesort_tuned': 'Mergesort (tuned)',
    'radixsort_8bit':  'Radix Sort (8-bit)',
    'radixsort_4bit':  'Radix Sort (4-bit)',
}

CACHE_BOUNDARIES = [
    (128 * 1024 // 4, 'L1D 128KB'),     # uint32 elements that fill L1
    (32 * 1024 * 1024 // 4, 'L2 32MB'),  # uint32 elements that fill L2
]


def load_csv(file_name: str) -> DataFrame:
    return pd.read_csv(file_name)


def has_counters(df: DataFrame) -> bool:
    return 'cycles' in df.columns and df['cycles'].sum() > 0


def _draw_cache_lines(ax):
    ylim = ax.get_ylim()
    for boundary, label in CACHE_BOUNDARIES:
        ax.axvline(x=boundary, color='gray', linestyle=':', alpha=0.5)
        ax.text(boundary * 1.05, ylim[1] * 0.88, label,
                fontsize=8, color='gray', rotation=90, va='top')


def _plot_per_algo(df, y_col, ylabel, title, per_item=True, logy=False):
    fig, ax = plt.subplots(figsize=(11, 6))

    for algo_name, group in df.groupby('algo_name'):
        style = ALGO_STYLES.get(algo_name, {})
        label = ALGO_LABELS.get(algo_name, algo_name)
        y = group[y_col] / group['size'] if per_item else group[y_col]
        ax.plot(group['size'], y, label=label,
                color=style.get('color'), marker=style.get('marker'),
                linestyle=style.get('ls', '-'), linewidth=2, markersize=6)

    ax.set_xscale('log', base=2)
    if logy:
        ax.set_yscale('log')
    ax.xaxis.set_major_formatter(ScalarFormatter())
    ax.set_xlabel('Брой елементи (n)', fontsize=12)
    ax.set_ylabel(ylabel, fontsize=12)
    ax.set_title(title, fontsize=14)
    ax.legend(fontsize=10, loc='best')
    ax.grid(True, which='both', alpha=0.3)
    _draw_cache_lines(ax)
    fig.tight_layout()
    return fig


def plot_time_per_element(df: DataFrame):
    fig = _plot_per_algo(df, 'time_ms', 'Наносекунди на елемент',
                         'Време на елемент — всички алгоритми',
                         per_item=False, logy=False)
    ax = fig.axes[0]
    for algo_name, group in df.groupby('algo_name'):
        style = ALGO_STYLES.get(algo_name, {})
        label = ALGO_LABELS.get(algo_name, algo_name)
        y = group['time_ms'] / group['size'] * 1e6
        ax.plot(group['size'], y, label=label,
                color=style.get('color'), marker=style.get('marker'),
                linestyle=style.get('ls', '-'), linewidth=2, markersize=6)
    ax.clear()

    for algo_name, group in df.groupby('algo_name'):
        style = ALGO_STYLES.get(algo_name, {})
        label = ALGO_LABELS.get(algo_name, algo_name)
        y = group['time_ms'] / group['size'] * 1e6
        ax.plot(group['size'], y, label=label,
                color=style.get('color'), marker=style.get('marker'),
                linestyle=style.get('ls', '-'), linewidth=2, markersize=6)

    ax.set_xscale('log', base=2)
    ax.xaxis.set_major_formatter(ScalarFormatter())
    ax.set_xlabel('Брой елементи (n)', fontsize=12)
    ax.set_ylabel('Наносекунди на елемент', fontsize=12)
    ax.set_title('Време на елемент — кеш ефекти', fontsize=14)
    ax.legend(fontsize=10, loc='best')
    ax.grid(True, which='both', alpha=0.3)
    _draw_cache_lines(ax)
    fig.tight_layout()
    plt.show()


def plot_cycles_per_item(df: DataFrame):
    _plot_per_algo(df, 'cycles', 'Clock cycles / елемент',
                   'Cycles per item — в стила на LaMarca & Ladner (1999)')
    plt.show()


def plot_instructions_per_item(df: DataFrame):
    _plot_per_algo(df, 'instructions', 'Instructions / елемент',
                   'Инструкции на елемент — tradeoff: повече инструкции, по-малко cache miss')
    plt.show()


def plot_l1d_misses_per_item(df: DataFrame):
    _plot_per_algo(df, 'l1d_miss_ld', 'L1D load misses / елемент',
                   'L1D Cache Misses (load) на елемент')
    plt.show()


def plot_l2_misses_per_item(df: DataFrame):
    _plot_per_algo(df, 'l2_miss', 'L2 misses / елемент',
                   'L2 Cache Misses на елемент')
    plt.show()


def plot_branch_mispredicts_per_item(df: DataFrame):
    _plot_per_algo(df, 'branch_mispredict', 'Branch mispredicts / елемент',
                   'Branch Mispredictions на елемент')
    plt.show()


def plot_ipc(df: DataFrame):
    fig, ax = plt.subplots(figsize=(11, 6))

    for algo_name, group in df.groupby('algo_name'):
        style = ALGO_STYLES.get(algo_name, {})
        label = ALGO_LABELS.get(algo_name, algo_name)
        ipc = group['instructions'].values.astype(float) / np.maximum(group['cycles'].values, 1)
        ax.plot(group['size'], ipc, label=label,
                color=style.get('color'), marker=style.get('marker'),
                linestyle=style.get('ls', '-'), linewidth=2, markersize=6)

    ax.set_xscale('log', base=2)
    ax.xaxis.set_major_formatter(ScalarFormatter())
    ax.set_xlabel('Брой елементи (n)', fontsize=12)
    ax.set_ylabel('IPC (Instructions Per Cycle)', fontsize=12)
    ax.set_title('IPC — ниско IPC = cache bottleneck', fontsize=14)
    ax.legend(fontsize=10, loc='best')
    ax.grid(True, which='both', alpha=0.3)
    _draw_cache_lines(ax)
    fig.tight_layout()
    plt.show()


def plot_cache_miss_bar_comparison(df: DataFrame):
    target_sizes = sorted(df['size'].unique())
    pick = [s for s in target_sizes if s >= 100000]
    if len(pick) > 4:
        pick = [pick[0], pick[len(pick) // 3], pick[2 * len(pick) // 3], pick[-1]]

    pairs = [
        ('quicksort', 'quicksort_tuned'),
        ('mergesort', 'mergesort_tuned'),
        ('radixsort_8bit', 'radixsort_4bit'),
    ]

    fig, axes = plt.subplots(1, len(pairs), figsize=(5 * len(pairs), 6), sharey=True)
    if len(pairs) == 1:
        axes = [axes]

    for ax, (orig, tuned) in zip(axes, pairs):
        x = np.arange(len(pick))
        width = 0.35

        orig_vals, tuned_vals = [], []
        for sz in pick:
            o = df[(df['algo_name'] == orig) & (df['size'] == sz)]
            t = df[(df['algo_name'] == tuned) & (df['size'] == sz)]
            orig_vals.append(o['l1d_miss_ld'].values[0] / sz if len(o) else 0)
            tuned_vals.append(t['l1d_miss_ld'].values[0] / sz if len(t) else 0)

        ax.bar(x - width / 2, orig_vals, width, label=ALGO_LABELS.get(orig, orig))
        ax.bar(x + width / 2, tuned_vals, width, label=ALGO_LABELS.get(tuned, tuned))
        ax.set_xticks(x)
        ax.set_xticklabels([f'{s // 1000}K' for s in pick], fontsize=9)
        ax.set_xlabel('Размер', fontsize=11)
        ax.legend(fontsize=9)
        ax.grid(axis='y', alpha=0.3)

    axes[0].set_ylabel('L1D load misses / елемент', fontsize=11)
    fig.suptitle('L1D Cache Miss сравнение: оригинал vs tuned', fontsize=14)
    fig.tight_layout()
    plt.show()


if __name__ == "__main__":
    df = load_csv("result.csv")
    print("Loaded data:")
    print(df.to_string(index=False))
    print()

    plot_time_per_element(df)

    if has_counters(df):
        plot_cycles_per_item(df)
        plot_instructions_per_item(df)
        plot_l1d_misses_per_item(df)
        plot_l2_misses_per_item(df)
        plot_branch_mispredicts_per_item(df)
        plot_ipc(df)
        plot_cache_miss_bar_comparison(df)
    else:
        print("No hardware counter data — run benchmark with sudo to collect counters.")
