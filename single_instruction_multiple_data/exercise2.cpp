#include <iostream>
#include "immintrin.h"


void multiplyByScalar(float* array, size_t size, const float scalar) {
    for (size_t i = 0; i < size; i++) {
        array[i] *= scalar;
    }
}

void multiplyByScalarAVX(float* array, size_t size, const float scalar) {
    __m256 scalarVector = _mm256_set1_ps(scalar);
    size_t currentIndex = 0;

    for (; currentIndex + 8 <= size; currentIndex += 8) {
        __m256 leftOperandVector = _mm256_loadu_ps(&array[currentIndex]);
        _mm256_storeu_ps(&array[currentIndex], _mm256_mul_ps(leftOperandVector, scalarVector));
    }

    while (currentIndex != size) {
        array[currentIndex] *= scalar;
        currentIndex += 1;
    }
}   

int main() {
    constexpr size_t size = 17;
    float left[size]  = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };
    float right[size] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f };

    multiplyByScalar(left, size, 2);
    multiplyByScalarAVX(right, size, 2);

    for (size_t i = 0; i < size; i++) {
        std::cout << "[ " << left[i] << " " << right[i] << " ]" << std::endl;
    }
    
    return 0;
}
