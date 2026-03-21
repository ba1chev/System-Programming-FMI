#include <iostream>
#include "immintrin.h"


typedef void (*functionPredicate)(float*, size_t, const float);

void softThresholdingAVX1(float* array, size_t size, const float tolerance) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 positiveToleranceVector = _mm256_set1_ps(tolerance);
    __m256 negativeToleranceVector = _mm256_set1_ps(-tolerance);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 current256BitVector = _mm256_loadu_ps(&array[currentIndex]);
        __m256 maskGreater = _mm256_cmp_ps(current256BitVector, positiveToleranceVector, _CMP_GT_OQ);
        __m256 maskLess = _mm256_cmp_ps(current256BitVector, negativeToleranceVector, _CMP_LT_OQ);
    
        int number1 = _mm256_movemask_ps(maskGreater);
        int number2 = _mm256_movemask_ps(maskLess);

        for (size_t i = 0; i < 8; i++) {
            if ((1 << i) & number1) {
                array[i + currentIndex] -= tolerance;
            } else if ((1 << i) & number2) {
                array[i + currentIndex] += tolerance;
            } else {
                array[i + currentIndex] = 0;
            }
        }
    }
    
    while (currentIndex != size) {
        if (array[currentIndex] > tolerance) {
            array[currentIndex] -= tolerance;
        } else if (array[currentIndex] < -tolerance) {
            array[currentIndex] += tolerance;
        } else {
            array[currentIndex] = 0;
        }

        currentIndex += 1;
    }
}

void softThresholdingAVX2(float* array, size_t size, const float tolerance) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 positiveToleranceVector = _mm256_set1_ps(tolerance);
    __m256 negativeToleranceVector = _mm256_set1_ps(-tolerance);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 current256BitVector = _mm256_loadu_ps(&array[currentIndex]);

        __m256 maskGreater = _mm256_cmp_ps(current256BitVector, positiveToleranceVector, _CMP_GT_OQ);
        __m256 maskLess = _mm256_cmp_ps(current256BitVector, negativeToleranceVector, _CMP_LT_OQ);

        __m256 subResult = _mm256_sub_ps(current256BitVector, positiveToleranceVector);
        __m256 addResult = _mm256_add_ps(current256BitVector, positiveToleranceVector);
        __m256 zeroVector = _mm256_setzero_ps();

        __m256 result = _mm256_blendv_ps(zeroVector, subResult, maskGreater);
        result = _mm256_blendv_ps(result, addResult, maskLess);
        _mm256_storeu_ps(&array[currentIndex], result);
    }
    
    while (currentIndex != size) {
        if (array[currentIndex] > tolerance) {
            array[currentIndex] -= tolerance;
        } else if (array[currentIndex] < -tolerance) {
            array[currentIndex] += tolerance;
        } else {
            array[currentIndex] = 0;
        }

        currentIndex += 1;
    }
}

void softThresholding(float* array, size_t size, const float tolerance) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        if (array[i] > tolerance) {
            array[i] -= tolerance;
        } else if (array[i] < -tolerance) {
            array[i] += tolerance;
        } else {
            array[i] = 0;
        }
    }
}

double calculateDuration(functionPredicate predicate, float* array, size_t size, const float tolerance, size_t countOfExperiments) {
    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < countOfExperiments; i++) {
        predicate(array, size, tolerance);
    }
    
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
    float array1[1000] {};
    float array2[1000] {};
    float array3[1000] {};

    for (size_t i = 0; i < 1000; i++) {
        array1[i] = float(i);
        array2[i] = float(i);
        array3[i] = float(i);
    }

    std::cout << calculateDuration(softThresholding, array1, 1000, 5, 1000) * 10 << std::endl;
    std::cout << calculateDuration(softThresholdingAVX1, array2, 1000, 5, 1000) * 10 << std::endl;
    std::cout << calculateDuration(softThresholdingAVX2, array3, 1000, 5, 1000) * 10 << std::endl;

    return 0;
}
