#include <iostream>
#include "immintrin.h"

typedef void (*functionPredicate)(float*, const float, size_t);

void addScalar(float* array, const float scalar, size_t size) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        array[i] += scalar;
    }
    
}

void addScalarAVX(float* array, const float scalar, size_t size) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr deteceted or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 scalarVector = _mm256_set1_ps(scalar);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 currentVector = _mm256_loadu_ps(&array[currentIndex]);
        __m256 currentResult = _mm256_add_ps(scalarVector, currentVector);
        _mm256_storeu_ps(&array[currentIndex], currentResult);
    }

    while (currentIndex != size) {
        array[currentIndex] += scalar;
        currentIndex += 1;
    }
}

void printArray(const float* array, size_t size) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        std::cout << array[i] << " ";
    }
    std::cout << std::endl;
}

double calculateTime(functionPredicate predicate, float* array, const float scalar, size_t size) {
    auto start = std::chrono::high_resolution_clock::now();
    predicate(array, scalar, size);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> result = end - start;

    return result.count();
}

int main() {
    float array[10] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };
    std::cout << calculateTime(addScalar, array, 10, 10) * 10000 << std::endl;
    printArray(array, 10);
    std::cout << calculateTime(addScalarAVX, array, 10, 10) * 10000 << std::endl;
    printArray(array, 10);

    return 0;
}
