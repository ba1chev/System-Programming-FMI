#include <iostream>
#include "immintrin.h"


float findMaxElement(const float* array, size_t size) {
    if (!array) throw std::runtime_error("Nullptr detected");
    float result = array[0];

    for (size_t i = 1; i < size; i++) {
        if (array[i] > result) {
            result = array[i];
        }
    }
    
    return result;
}

float findMaxElementAVX(const float* array, size_t size) {
    if (!array) throw std::runtime_error("Nullptr detected");

    __m256 maxVector = _mm256_set1_ps(array[0]);
    size_t currentIndex = 8;
    float result = array[0];

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 currentVector = _mm256_loadu_ps(&array[currentIndex]);
        maxVector = _mm256_max_ps(currentVector, maxVector);
    }
    
    float dumpingBuffer[8] {};
    _mm256_storeu_ps(&dumpingBuffer[0], maxVector);

    for (size_t i = 0; i < 8; i++) {
        if (result < dumpingBuffer[i]) {
            result = dumpingBuffer[i];
        }
    }
    
    while (currentIndex != size) {
        if (result < array[currentIndex]) {
            result = array[currentIndex];
        }
        currentIndex += 1;
    }

    return result;
}

int main() {
    constexpr size_t size = 17;
    float left[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };
    float right[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };

    float result1 = findMaxElement(left, size);
    float result2 = findMaxElementAVX(right, size);
    std::cout << "[ " << result1 << " " << result2 << " ]" << std::endl;

    return 0;
}
