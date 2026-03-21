#include <iostream>
#include "immintrin.h"


typedef void (*functionPredicate)(float*, const float*, const float*, size_t, const float, const float);

void linearCombinationOfTwoArraysAVX(float* array1, const float* array2, const float* array3, size_t size, const float a, const float b) {
    if (!array1 || !array2 || !array3 || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 scalarMultiplierVector1 = _mm256_set1_ps(a);
    __m256 scalarMultiplierVector2 = _mm256_set1_ps(b);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 current265BitVector1 = _mm256_loadu_ps(&array2[currentIndex]);
        __m256 current265BitVector2 = _mm256_loadu_ps(&array3[currentIndex]);
        __m256 multipliedOperand1 = _mm256_mul_ps(scalarMultiplierVector1, current265BitVector1);
        __m256 multipliedOperand2 = _mm256_mul_ps(scalarMultiplierVector2, current265BitVector2);
        _mm256_storeu_ps(&array1[currentIndex], _mm256_add_ps(multipliedOperand1, multipliedOperand2));
    }

    while (currentIndex != size) {
        array1[currentIndex] = a * array2[currentIndex] + b * array3[currentIndex];
        currentIndex += 1;
    }
}

void linearCombinationOfTwoArrays(float* array1, const float* array2, const float* array3, size_t size, const float a, const float b) {
    if (!array1 || !array2 || !array3 || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        array1[i] = a * array2[i] + b * array3[i];
    }
}

double calculateDuration(functionPredicate predicate, float* array1, const float* array2, const float* array3, size_t size, const float a, const float b) {
    auto start = std::chrono::high_resolution_clock::now();
    predicate(array1, array2, array3, size, a, b);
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
    float array1[20] = {
        1.0f, 2.0f, 3.0f ,4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 
        9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 
        16.0f, 17.0f, 18.0f, 19.0f, 20.0f
    };

    float array2[20] = {
        1.0f, 2.0f, 3.0f ,4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 
        9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 
        16.0f, 17.0f, 18.0f, 19.0f, 20.0f
    };

    float array3[20] {};

    std::cout << calculateDuration(linearCombinationOfTwoArrays, array3, array1, array2, 20, 1, 1) * 10000 << std::endl;
    std::cout << calculateDuration(linearCombinationOfTwoArraysAVX, array3, array1, array2, 20, 1, 1) * 10000 << std::endl;

    return 0;
}
