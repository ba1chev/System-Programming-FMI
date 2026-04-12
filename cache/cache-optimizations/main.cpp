#include <iostream>
#include <fcntl.h>
#include <err.h>
#include <unistd.h>
#include <type_traits>
#include <random>
#include <vector>
#include <chrono>
#include <iomanip>
#include <functional>
#include <string>
#include <fstream>
#include <algorithm>
#include <cstring>

#include "kpc_wrapper.h"


namespace Constants {
    static constexpr int BITS = 8;
    template <class T>
    static constexpr int PASSES = sizeof(T) * 8 / BITS;
    static constexpr int BUCKETS = 1 << BITS;
    static constexpr int MAX_BYTE = 0xFF;
    static constexpr int EXPERIMENT_REPEATS = 5;

    static constexpr size_t L1D_BYTES = 128 * 1024; // M4 Pro P-core L1D

    template <class T>
    using SortFunction = std::function<void(std::vector<T>&)>;
    using Clock = std::chrono::high_resolution_clock;
}

namespace SortingAlgorithms {

    // =========================================================================
    // Original algorithms
    // =========================================================================

    template <class T>
    void bubbleSort(std::vector<T>& array) {
        for (size_t i = 0; i < array.size(); i++) {
            for (size_t j = 0; j < array.size(); j++) {
                if (array[j] > array[j + 1]) {
                    std::swap(array[j], array[j + 1]);
                }
            }
        }
    }

    template <class T>
    void insertionSort(std::vector<T>& array) {
        for (size_t i = 1; i < array.size(); i++) {
            T key = array[i];
            size_t j = i - 1;

            while (j >= 0 && array[j] > key) {
                array[j + 1] = array[j];
                j -= 1;
            }

            array[j + 1] = key;
        }
    }

    template <class T>
    void selectionSort(std::vector<T>& array) {
        for (size_t i = 0; i < array.size() - 1; i++) {
            size_t minIndex = i;
            for (int j = i + 1; j < array.size(); j++) {
                if (array[j] < array[minIndex]) {
                    minIndex = j;
                }
            }
            swap(array[i], array[minIndex]);
        }
    }

    template <class T>
    void merge(std::vector<T>& array, size_t left, size_t mid, size_t right) {
        size_t i, j, k;
        size_t size1 = mid - left + 1;
        size_t size2 = right - mid;

        std::vector<T> leftArray(size1), rightArray(size2);

        for (i = 0; i < size1; i++) leftArray[i] = array[left + i];
        for (j = 0; j < size2; j++) rightArray[j] = array[mid + 1 + j];

        i = 0;
        j = 0;
        k = left;

        while (i < size1 && j < size2) {
            if (leftArray[i] <= rightArray[j]) {
                array[k] = leftArray[i];
                i += 1;
            } else {
                array[k] = rightArray[j];
                j += 1;
            }
            k += 1;
        }

        while (i < size1) {
            array[k] = leftArray[i];
            i += 1;
            k += 1;
        }

        while (j < size2) {
            array[k] = rightArray[j];
            j += 1;
            k += 1;
        }
    }

    template <class T>
    void mergeSortImpl(std::vector<T>& array, size_t left, size_t right) {
        if (left < right) {
            size_t middle = left + (right - left) / 2;
            mergeSortImpl(array, left, middle);
            mergeSortImpl(array, middle + 1, right);
            merge(array, left, middle, right);
        }
    }

    template <class T>
    void mergeSort(std::vector<T>& array) {
        if (array.size() < 2) return;
        mergeSortImpl(array, size_t(0), array.size() - 1);
    }

    template <class T>
    int64_t partitionImpl(std::vector<T>& array, int64_t low, int64_t high) {
        T pivot = array[high];
        int64_t i = low - 1;

        for (int64_t j = low; j < high; j++) {
            if (array[j] < pivot) {
                i += 1;
                std::swap(array[i], array[j]);
            }
        }

        std::swap(array[i + 1], array[high]);
        return i + 1;
    }

    template <class T>
    void quickSortImpl(std::vector<T>& array, int64_t low, int64_t high) {
        if (low < high) {
            int64_t pivotIndex = partitionImpl(array, low, high);
            quickSortImpl(array, low, pivotIndex - 1);
            quickSortImpl(array, pivotIndex + 1, high);
        }
    }

    template <class T>
    void quickSort(std::vector<T>& array) {
        if (array.size() < 2) return;
        quickSortImpl(array, int64_t(0), static_cast<int64_t>(array.size()) - 1);
    }

    template <class T>
    void radixSort(std::vector<T>& array) {
        if (array.size() < 2) return;
        std::vector<T> buffer(array.size());

        for (size_t pass = 0; pass < Constants::PASSES<T>; pass++) {
            size_t count[Constants::BUCKETS] = {0};
            int shift = pass * Constants::BITS;
            
            for (size_t i = 0; i < array.size(); i++) {
                count[(array[i] >> shift) & Constants::MAX_BYTE] += 1;
            }
            
            size_t total = 0;
            for (size_t i = 0; i < Constants::BUCKETS; i++) {
                size_t c = count[i];
                count[i] = total;
                total += c;
            }
            
            for (size_t i = 0; i < array.size(); i++) {
                T digit = (array[i] >> shift) & Constants::MAX_BYTE;
                buffer[count[digit]++] = array[i];
            }
            
            std::swap(array, buffer);
        }
    }

    // =========================================================================
    // Cache-conscious variants (LaMarca & Ladner, 1999)
    // =========================================================================

    // --- helpers used by cache-friendly sorts --------------------------------

    template <class T>
    void insertionSortRange(std::vector<T>& array, size_t left, size_t right) {
        for (size_t i = left + 1; i <= right; i++) {
            T key = array[i];
            int64_t j = static_cast<int64_t>(i) - 1;
            while (j >= static_cast<int64_t>(left) && array[j] > key) {
                array[j + 1] = array[j];
                j--;
            }
            array[j + 1] = key;
        }
    }

    // --- 2a. Memory-Tuned Mergesort ------------------------------------------
    // LaMarca & Ladner, Section 3: use insertion sort for small runs, then
    // bottom-up merge with a single pre-allocated buffer. The bottom-up
    // approach means early merge passes operate entirely within L1/L2 cache.

    template <class T, size_t RUN_SIZE = 64>
    void cacheFriendlyMergeSort(std::vector<T>& array) {
        size_t n = array.size();
        if (n < 2) return;

        for (size_t i = 0; i < n; i += RUN_SIZE) {
            size_t right = std::min(i + RUN_SIZE - 1, n - 1);
            insertionSortRange(array, i, right);
        }

        std::vector<T> buffer(n);

        for (size_t width = RUN_SIZE; width < n; width *= 2) {
            for (size_t left = 0; left < n; left += 2 * width) {
                size_t mid   = std::min(left + width, n);
                size_t right = std::min(left + 2 * width, n);

                size_t i = left, j = mid, k = left;
                while (i < mid && j < right) {
                    if (array[i] <= array[j])
                        buffer[k++] = array[i++];
                    else
                        buffer[k++] = array[j++];
                }
                while (i < mid)   buffer[k++] = array[i++];
                while (j < right) buffer[k++] = array[j++];
            }
            std::swap(array, buffer);
        }
    }

    // --- 2b. Cache-Conscious Radix Sort --------------------------------------
    // Smaller radix → fewer buckets → counter array fits in L1, scatter writes
    // hit fewer cache lines. More passes but each pass is far more cache-friendly.

    template <class T, int RADIX_BITS = 4>
    void cacheConsciousRadixSort(std::vector<T>& array) {
        if (array.size() < 2) return;

        static constexpr int TOTAL_PASSES = sizeof(T) * 8 / RADIX_BITS;
        static constexpr int NUM_BUCKETS  = 1 << RADIX_BITS;
        static constexpr T   MASK         = static_cast<T>(NUM_BUCKETS - 1);

        std::vector<T> buffer(array.size());

        for (int pass = 0; pass < TOTAL_PASSES; pass++) {
            size_t count[NUM_BUCKETS] = {};
            int shift = pass * RADIX_BITS;

            for (size_t i = 0; i < array.size(); i++) {
                count[(array[i] >> shift) & MASK]++;
            }

            size_t total = 0;
            for (int i = 0; i < NUM_BUCKETS; i++) {
                size_t c = count[i];
                count[i] = total;
                total += c;
            }

            for (size_t i = 0; i < array.size(); i++) {
                T digit = (array[i] >> shift) & MASK;
                buffer[count[digit]++] = array[i];
            }

            std::swap(array, buffer);
        }
    }

    // --- 2c. Memory-Tuned Quicksort ------------------------------------------
    // Median-of-3 pivot + insertion sort fallback for small partitions.

    template <class T>
    T medianOfThree(std::vector<T>& array, int64_t lo, int64_t hi) {
        int64_t mid = lo + (hi - lo) / 2;
        if (array[mid] < array[lo]) std::swap(array[lo], array[mid]);
        if (array[hi]  < array[lo]) std::swap(array[lo], array[hi]);
        if (array[hi]  < array[mid]) std::swap(array[mid], array[hi]);
        std::swap(array[mid], array[hi - 1]);
        return array[hi - 1];
    }

    template <class T, size_t INSERTION_THRESHOLD = 32>
    void cacheFriendlyQuickSortImpl(std::vector<T>& array, int64_t low, int64_t high) {
        while (high - low + 1 > static_cast<int64_t>(INSERTION_THRESHOLD)) {
            T pivot = medianOfThree(array, low, high);
            int64_t i = low;
            int64_t j = high - 1;

            for (;;) {
                while (array[++i] < pivot) {}
                while (array[--j] > pivot) {}
                if (i >= j) break;
                std::swap(array[i], array[j]);
            }
            std::swap(array[i], array[high - 1]);

            if (i - low < high - i) {
                cacheFriendlyQuickSortImpl<T, INSERTION_THRESHOLD>(array, low, i - 1);
                low = i + 1;
            } else {
                cacheFriendlyQuickSortImpl<T, INSERTION_THRESHOLD>(array, i + 1, high);
                high = i - 1;
            }
        }

        insertionSortRange(array, static_cast<size_t>(low), static_cast<size_t>(high));
    }

    template <class T, size_t INSERTION_THRESHOLD = 32>
    void cacheFriendlyQuickSort(std::vector<T>& array) {
        if (array.size() < 2) return;
        cacheFriendlyQuickSortImpl<T, INSERTION_THRESHOLD>(
            array, int64_t(0), static_cast<int64_t>(array.size()) - 1);
    }
}

namespace Randomization {
    template <class T>
    std::vector<T> randomGeneratedArray(size_t n, T left = std::numeric_limits<T>::min(), T right = std::numeric_limits<T>::max()) {
        std::vector<T> result;
        result.reserve(n);
        
        static thread_local std::mt19937_64 rng(std::random_device{}());
        
        if constexpr (std::is_integral_v<T>) {
            std::uniform_int_distribution<T> dist(left, right);
            for (size_t i = 0; i < n; i++) {
                result.push_back(dist(rng));
            }
        } else if constexpr (std::is_floating_point_v<T>) {
            std::uniform_real_distribution<T> dist(left, right);
            for (size_t i = 0; i < n; i++) {
                result.push_back(dist(rng));
            }
        }
        
        return result;
    }
}

namespace Utills {
    template <class T>
    void printArray(const std::vector<T>& array) {
        std::cout << "[";
        for (size_t i = 0; i < array.size(); i++) {
            if (i != array.size() - 1) {
                std::cout << array[i] << " ";
            } else {
                std::cout << array[i];
            }
        }
        std::cout << "]" << std::endl;
    }  
}

namespace Benchmark {

    struct BenchmarkResult {
        double time_ms = 0;
        PerfCounters::CounterResult counters{};
    };

    struct AlgorithmEntry {
        std::string name;
        Constants::SortFunction<uint32_t> func;
    };

    template <class T>
    BenchmarkResult measureFull(PerfCounters::Session& session,
                                Constants::SortFunction<T> sortFunction,
                                const std::vector<T>& input) {
        BenchmarkResult result;
        std::vector<T> data = input;

        auto startTime = Constants::Clock::now();
        result.counters = session.measure([&]() { sortFunction(data); });
        auto endTime = Constants::Clock::now();

        std::chrono::duration<double, std::milli> elapsed = endTime - startTime;
        result.time_ms = elapsed.count();
        return result;
    }

    template <class T>
    BenchmarkResult benchmarkAlgorithm(PerfCounters::Session& session,
                                       Constants::SortFunction<T> sortFunction,
                                       const std::vector<T>& input,
                                       int repeats) {
        BenchmarkResult avg{};
        for (int i = 0; i < repeats; i++) {
            BenchmarkResult r = measureFull(session, sortFunction, input);
            avg.time_ms               += r.time_ms;
            avg.counters.cycles       += r.counters.cycles;
            avg.counters.instructions += r.counters.instructions;
            avg.counters.l1d_miss_ld  += r.counters.l1d_miss_ld;
            avg.counters.l1d_miss_st  += r.counters.l1d_miss_st;
            avg.counters.l2_miss      += r.counters.l2_miss;
            avg.counters.branch_mispredict += r.counters.branch_mispredict;
        }

        avg.time_ms               /= repeats;
        avg.counters.cycles       /= repeats;
        avg.counters.instructions /= repeats;
        avg.counters.l1d_miss_ld  /= repeats;
        avg.counters.l1d_miss_st  /= repeats;
        avg.counters.l2_miss      /= repeats;
        avg.counters.branch_mispredict /= repeats;
        return avg;
    }

    template <class T>
    void runFullBenchmark(bool useCounters) {
        PerfCounters::Session session;
        if (!session.isActive() && useCounters) {
            std::cerr << "WARNING: Hardware counters unavailable — "
                         "continuing with time-only measurements.\n";
        }

        std::vector<size_t> sizes = {
            1000,
            2000,
            4000,
            8000,
            16000,
            32000,
            64000,
            128000,
            256000,
            512000,
            1000000,
            2000000,
            4000000,
            8000000,
            10000000
        };

        std::vector<AlgorithmEntry> algorithms = {
            { "quicksort",            SortingAlgorithms::quickSort<T> },
            { "quicksort_tuned",      SortingAlgorithms::cacheFriendlyQuickSort<T> },
            { "mergesort",            SortingAlgorithms::mergeSort<T> },
            { "mergesort_tuned",      SortingAlgorithms::cacheFriendlyMergeSort<T> },
            { "radixsort_8bit",       SortingAlgorithms::radixSort<T> },
            { "radixsort_4bit",       SortingAlgorithms::cacheConsciousRadixSort<T, 4> },
        };

        std::ofstream csvFile("result.csv");
        if (!csvFile.is_open()) {
            std::cerr << "ERROR: Cannot open result.csv for writing" << std::endl;
            return;
        }

        csvFile << "size,algo_name,time_ms,cycles,instructions,"
                   "l1d_miss_ld,l1d_miss_st,l2_miss,branch_mispredict\n";

        for (size_t currentSize : sizes) {
            std::cout << "\n=== n = " << currentSize << " ===" << std::endl;
            std::vector<T> input = Randomization::randomGeneratedArray<T>(currentSize);

            for (auto& algo : algorithms) {
                std::cout << "  " << std::left << std::setw(20) << algo.name << std::flush;

                BenchmarkResult r = benchmarkAlgorithm<T>(
                    session, algo.func, input, Constants::EXPERIMENT_REPEATS);

                std::cout << std::fixed << std::setprecision(2)
                          << r.time_ms << " ms"
                          << "  cyc/item=" << (currentSize > 0 ? r.counters.cycles / currentSize : 0)
                          << "  L1miss/item=" << std::setprecision(4)
                          << (currentSize > 0 ? static_cast<double>(r.counters.l1d_miss_ld) / currentSize : 0)
                          << std::endl;

                csvFile << currentSize << ","
                        << algo.name << ","
                        << std::fixed << std::setprecision(3) << r.time_ms << ","
                        << r.counters.cycles << ","
                        << r.counters.instructions << ","
                        << r.counters.l1d_miss_ld << ","
                        << r.counters.l1d_miss_st << ","
                        << r.counters.l2_miss << ","
                        << r.counters.branch_mispredict << "\n";
                csvFile.flush();
            }
        }

        csvFile.close();
        std::cout << "\nBenchmark complete! Results saved to result.csv" << std::endl;
    }
}

int main(int argc, char* argv[]) {
    bool useCounters = true;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--no-counters") == 0) {
            useCounters = false;
        }
    }

    Benchmark::runFullBenchmark<uint32_t>(useCounters);
    return 0;
}
