#pragma once

#include <vector>


template <class T>
void merge(std::vector<T>& array, size_t left, size_t middle, size_t right) {
    size_t leftSize = middle - left + 1;
    size_t rightSize = right - middle;

    std::vector<T> leftArray(leftSize);
    std::vector<T> rightArray(rightSize);

    for (size_t i = 0; i < leftSize; i++) {
        leftArray[i] = array[left + i];
    }

    for (size_t i = 0; i < rightSize; i++) {
        rightArray[i] = array[middle + i + 1];
    }
       
    size_t i = 0;
    size_t j = 0;
    size_t k = left;

    while (i < leftSize && j < rightSize) {
        if (leftArray[i] <= rightArray[j]) {
            array[k] = leftArray[i];
            i += 1;
        }
        else {
            array[k] = rightArray[j];
            j += 1;
        }

        k += 1;
    }

    while (i < leftSize) {
        array[k] = leftArray[i];
        i += 1;
        k += 1;

    }

    while (j < rightSize) {
        array[k] = rightArray[j];
        j += 1;
        k += 1;
    }
}

template <class T>
void mergeSort(std::vector<T>& array) {
    size_t size = array.size();
    if (size <= 1) {
        return;
    }

    for (size_t currentSize = 1; currentSize < size; currentSize *= 2) {
        for (size_t left = 0; left < size - 1; left += 2 * currentSize) {
            size_t middle = std::min(left + currentSize - 1, size - 1);
            size_t right = std::min(left + 2 * currentSize - 1, size - 1);

            if (middle < right) {
                merge(array, left, middle, right);
            }
        }
    }
}