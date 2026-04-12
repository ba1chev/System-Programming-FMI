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


namespace Constants {
    static constexpr int BITS = 8;
    template <class T>
    static constexpr int PASSES = sizeof(T) * 8 / BITS;
    static constexpr int BUCKETS = 1 << BITS;
    static constexpr int MAX_BYTE = 0xFF;
    static constexpr int EXPERIMENT_REPEATS = 5;

    template <class T>
    using SortFunction = std::function<void(std::vector<T>&)>;
    using Clock = std::chrono::high_resolution_clock;
}

namespace SortingAlgorithms {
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
    template <class T>
    double measureTime(Constants::SortFunction<T> sortFunction, const std::vector<T>& input) {
        std::vector<T> data = input;
        
        auto startTime = Constants::Clock::now();
        sortFunction(data);
        auto endTime = Constants::Clock::now();
                
        std::chrono::duration<double, std::milli> elapsed = endTime - startTime;
        return elapsed.count();
    }
    
    template <class T>
    double benchmarkAlgorithm(Constants::SortFunction<T> sortFunction, const std::vector<T>& input, int repeats) {
        double total = 0;

        for (int i = 0; i < repeats; i++) {
            total += measureTime(sortFunction, input);
        }

        return total / repeats;
    }

    template <class T>
    void runFullBenchmark() {
        std::vector<size_t> sizes = {
            10,
            100,
            1000,
            10000,
            100000,
            500000,
            1000000,
            5000000,
            10000000
        };

        std::ofstream csvFile("result.csv");
        if (!csvFile.is_open()) {
            std::cerr << "ERROR: Cannot open result.csv for writing" << std::endl;
            return;
        }

        csvFile << "size,quicksort_ms,mergesort_ms,radixsort_ms\n";

        for (size_t currentSize : sizes) {
            std::cout << "Testing n = " << currentSize << "..." << std::flush;
            std::vector<T> randomGeneratedArray = Randomization::randomGeneratedArray<T>(currentSize);

            double qs = benchmarkAlgorithm<T>(SortingAlgorithms::quickSort<T>, randomGeneratedArray, Constants::EXPERIMENT_REPEATS);
            std::cout << " qs=" << std::fixed << std::setprecision(2) << qs << "ms" << std::flush;

            double ms = benchmarkAlgorithm<T>(SortingAlgorithms::mergeSort<T>, randomGeneratedArray, Constants::EXPERIMENT_REPEATS);
            std::cout << " ms=" << ms << "ms" << std::flush;

            double rs = benchmarkAlgorithm<T>(SortingAlgorithms::radixSort<T>, randomGeneratedArray, Constants::EXPERIMENT_REPEATS);
            std::cout << " rs=" << rs << "ms" << std::endl;

            csvFile << currentSize << "," << std::fixed << std::setprecision(3) << qs << "," << ms << "," << rs << "\n";
            csvFile.flush();
        }

        csvFile.close();
        std::cout << "\nBenchmark complete! Results saved to result.csv" << std::endl;
    }
}

int main() {
    Benchmark::runFullBenchmark<uint32_t>();
    return 0;
}