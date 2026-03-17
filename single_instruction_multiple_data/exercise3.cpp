#include <iostream>
#include <stdexcept>
#include "immintrin.h"


void addScalarToArray(int* array, size_t size, const int scalar) {
    if (!array) throw std::runtime_error("Nullptr detected");

    for (size_t i = 0; i < size; i++) {
        array[i] += scalar;
    }
}

void addScalarToArrayAVX(int* array, size_t size, const int scalar) {
    if (!array) throw std::runtime_error("Nullptr detected");

    __m256i scalarVector = _mm256_set1_epi32(scalar);
    size_t currentIndex = 0;

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256i currentVector = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(&array[currentIndex]));
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(&array[currentIndex]), _mm256_add_epi32(currentVector, scalarVector));
    }
    
    while (currentIndex != size) {
        array[currentIndex] += scalar;
        currentIndex += 1;
    }
}

int main() {
    constexpr size_t size = 17;
    int left[size]  = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17 };
    int right[size]  = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17 };

    addScalarToArray(left, size, 2);
    addScalarToArrayAVX(right, size, 2);

    for (size_t i = 0; i < size; i++) {
        std::cout << "[ " << left[i] << " " << right[i] << " ]" << std::endl;
    }
    
    return 0;
}
