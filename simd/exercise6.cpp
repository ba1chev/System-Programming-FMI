#include <iostream>
#include "immintrin.h"

typedef float (*functionPredicate)(const float*, const float*, size_t);

float dotMultiplication(const float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal to zero");            
    }

    float result = 0;

    for (size_t i = 0; i < size; i++) {
        result += left[i] * right[i];
    }
    
    return result;
}

float dotMultiplicationAVX(const float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nulltpr deteced or size equal zero");
    }

    float result = 0;
    __m256 sumResultVector = _mm256_setzero_ps();
    size_t currentIndex = 0;

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftVector = _mm256_loadu_ps(&left[currentIndex]);
        __m256 rightVector = _mm256_loadu_ps(&right[currentIndex]);
        __m256 multResult = _mm256_mul_ps(leftVector, rightVector);
        sumResultVector = _mm256_add_ps(sumResultVector, multResult);
    }
    
    float dummyBuffer[8] {};
    _mm256_store_ps(&dummyBuffer[0], sumResultVector);

    for (size_t i = 0; i < 8; i++) {
        result += dummyBuffer[i];
    }
    
    while (currentIndex != size) {
        result += left[currentIndex] * right[currentIndex];
        currentIndex += 1;
    }

    return result;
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

double calcualteDuration(functionPredicate predicate, const float* left, const float* right, size_t size) {
    auto start = std::chrono::high_resolution_clock::now();
    std::cout << predicate(left, right, size) << std::endl;
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> result = end - start;

    return result.count();
}

int main() {
    float left[10]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };
    float right[10]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };

    std::cout << calcualteDuration(dotMultiplication, left, right, 10) * 1000 << std::endl;
    std::cout << calcualteDuration(dotMultiplicationAVX, left, right, 10) * 1000 << std::endl;

    return 0;
}
