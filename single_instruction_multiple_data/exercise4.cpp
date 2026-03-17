#include <iostream>
#include "immintrin.h"


float scalarMultiplication(const float* left, const float* right, size_t size) {
    if (!left || !right) throw std::runtime_error("Nullptr detected");
    float result = 0;

    for (size_t i = 0; i < size; i++) {
        result += left[i] * right[i];
    }
    
    return result;
}

float scalarMultiplicationAVX(const float* left, const float* right, size_t size) {
    if (!left || !right) throw std::runtime_error("Nullptr detected");

    size_t currentIndex = 0;
    float result = 0;
    __m256 resultVector = _mm256_setzero_ps();

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftVector = _mm256_loadu_ps(&left[currentIndex]);
        __m256 rightVector = _mm256_loadu_ps(&right[currentIndex]);
       resultVector = _mm256_add_ps(resultVector, _mm256_mul_ps(leftVector, rightVector));
    }
    
    float dumpingBuffer[8] {};
    _mm256_storeu_ps(&dumpingBuffer[0], resultVector);

    for (size_t i = 0; i < 8; i++) {
        result += dumpingBuffer[i];
    }
    
    while (currentIndex != size) {
        result += left[currentIndex] * right[currentIndex];
        currentIndex += 1;
    }

    return result;
}

int main() {
    constexpr size_t size = 17;
    float left[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };
    float right[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };

    float result1 = scalarMultiplication(left, right, size);
    float result2 = scalarMultiplicationAVX(left, right, size);
    std::cout << "[ " << result1 << " " << result2 << " ]" << std::endl;

    return 0;
}
