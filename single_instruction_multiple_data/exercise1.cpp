#include <iostream>
#include "immintrin.h"

typedef void (*functionPredicate)(float*, const float*, size_t);

void addArray(float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        left[i] += right[i];
    }    
}

void addArrayAVX(float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftVector = _mm256_loadu_ps(&left[currentIndex]);
        __m256 rightVector = _mm256_loadu_ps(&right[currentIndex]);
        _mm256_storeu_ps(&left[currentIndex], _mm256_add_ps(leftVector, rightVector));
    }
    
    while (currentIndex != size) {
        left[currentIndex] += right[currentIndex];
        currentIndex += 1;
    }
}

double calculateDuration(functionPredicate predicate, float* left, const float* right, size_t size) {
    auto start = std::chrono::high_resolution_clock::now();
    predicate(left, right, size);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> result = end - start;

    return result.count();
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

int main() {
    float array1[10] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };
    float array2[10] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };

    std::cout << calculateDuration(addArray, array1, array2, 10) * 10000 << std::endl;
    printArray(array1, 10);
    std::cout << calculateDuration(addArrayAVX, array1, array2, 10) * 10000 << std::endl;
    printArray(array1, 10);

    return 0;
}
