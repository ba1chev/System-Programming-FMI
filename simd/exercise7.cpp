#include <iostream>
#include "immintrin.h"

typedef bool (*functionPredicate)(const float*, const float*, size_t);

bool compareTwoArrays(const float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    for (size_t i = 0; i < size; i++) {
        if (left[i] != right[i]) {
            return false;
        }
    }
    
    return true;
}

bool compareTwoArraysAVX(const float* left, const float* right, size_t size) {
    if (!left || !right || size == 0) {
        throw std::runtime_error("Nullptr detected or size equal zero");
    }

    size_t currentIndex = 0;

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftVector = _mm256_loadu_ps(&left[currentIndex]);
        __m256 rightVector = _mm256_loadu_ps(&right[currentIndex]);
        int mask = _mm256_movemask_ps(_mm256_cmp_ps(leftVector, rightVector, _CMP_EQ_UQ));

        for (size_t i = 0; i < 8; i++) {
            if (!((1 << i) & mask)) {
                return false;
            }
        }
    }
    
    while (currentIndex != size) {
        if (left[currentIndex] != right[currentIndex]) {
            return false;
        }
        currentIndex += 1;
    }

    return true;
}

double getDuration(functionPredicate predicate, const float* left, const float* right, size_t size) {
    auto start = std::chrono::high_resolution_clock::now();
    std::cout << predicate(left, right, size) << std::endl;
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> result = end - start;

    return result.count();
}

int main() {
    constexpr int size = 1000;

    float array1[size] {};
    float array2[size] {};

    for (size_t i = 0; i < size - 1; i++) {
        array1[i] = float(i);
        array2[i] = float(i);
    }

    array1[size - 1] = 3.14;
    array2[size - 1] = 3.15;
    
    std::cout << getDuration(compareTwoArrays, array1, array2, size) * 1000 << std::endl;
    std::cout << getDuration(compareTwoArraysAVX, array1, array2, size) * 1000 << std::endl;

    return 0;
}

