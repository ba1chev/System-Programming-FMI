#include <iostream>
#include "immintrin.h"


float* sumTwoArrays(const float* left, const float* right, size_t size) {
    if (!left || !right) throw std::runtime_error("Nullptr detected");

    float* result = new float[size] {};
    
    for (size_t i = 0; i < size; i++) {
        result[i] = left[i] + right[i];
    }

    return result;
}

float* sumTwoArraysAVX(const float* left, const float* right, size_t size) {
    if (!left || !right) throw std::runtime_error("Nullptr detected");

    size_t currentIndex = 0;
    float* result = new float[size] {};

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftVector = _mm256_loadu_ps(&left[currentIndex]);
        __m256 righVector = _mm256_loadu_ps(&right[currentIndex]);
        _mm256_storeu_ps(&result[currentIndex], _mm256_add_ps(leftVector, righVector));
    }
    
    while (currentIndex != size) {
        result[currentIndex] = left[currentIndex] + right[currentIndex];
        currentIndex += 1;
    }

    return result;
}

int main() {
    constexpr size_t size = 17;
    float left[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };
    float right[size] = { 0.5f, 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f, 9.5f, 10.5f, 11.5f, 12.5f, 13.5f, 14.5f, 15.5f, 16.5f };

    float* result1 = sumTwoArrays(left, right, size);
    float* result2 = sumTwoArraysAVX(left, right, size);

    for (size_t i = 0; i < size; i++) {
        std::cout << "[ " << result1[i] << " " << result2[i] << " ]" << std::endl;
    }

    delete result1;
    delete result2;
    result1 = nullptr;
    result2 = nullptr;
    
    return 0;
}
