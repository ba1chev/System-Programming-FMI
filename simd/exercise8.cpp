#include <iostream>
#include "immintrin.h"


typedef void (*functionPredicate)(float*, size_t, float, float);

void applyLinearTransformation(float* array, size_t size, float a, float b) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        array[i] = array[i] * a + b;
    }
}

void multiplyScalarAVX(float* array, size_t size, float scalar) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 scalarMultiplyVector = _mm256_set1_ps(scalar);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 current256BitVector = _mm256_loadu_ps(&array[currentIndex]);
        __m256 currentMult256Vector = _mm256_mul_ps(current256BitVector, scalarMultiplyVector);
        _mm256_storeu_ps(&array[currentIndex], currentMult256Vector);
    }
    
    while (currentIndex != size) {
        array[currentIndex] *= scalar;
        currentIndex += 1;
    }
}

void addScalarAVX(float* array, size_t size, float scalar) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;
    __m256 scalarAddingVector = _mm256_set1_ps(scalar);

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 current256BitVector = _mm256_loadu_ps(&array[currentIndex]);
        _mm256_store_ps(&array[currentIndex], _mm256_add_ps(scalarAddingVector, current256BitVector));
    }
    
    while (currentIndex != size) {
        array[currentIndex] += scalar;
        currentIndex += 1;
    }
}

void applyLinearTransformationAVX(float* array, size_t size, float a, float b) {
    if (!array || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    multiplyScalarAVX(array, size, a);
    addScalarAVX(array, size, b);
}

double calculateDuration(functionPredicate predicate, float* array, size_t size, float a, float b) {
    auto start = std::chrono::high_resolution_clock::now();
    predicate(array, size, a, b);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> result = end - start;

    return result.count();
}

void printArray(const float* arrray, size_t size) {
    if (!arrray || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        std::cout << arrray[i] << " ";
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

    std::cout << calculateDuration(applyLinearTransformation, array1, 20, 1, 0) * 10000 << std::endl;
    std::cout << calculateDuration(applyLinearTransformationAVX, array2, 20, 1, 0) * 10000 << std::endl;

    return 0;
}
