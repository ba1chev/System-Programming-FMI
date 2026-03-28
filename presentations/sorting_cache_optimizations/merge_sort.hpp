#pragma once

#include <vector>


template <class T>
void merge(std::vector<T>& arr, size_t left, size_t middle, size_t right) {
    size_t leftSize = middle - left + 1;
    size_t rightSize = right - middle;

    std::vector<T> leftArr(leftSize);
    std::vector<T> rightArr(rightSize);

    for (size_t i = 0; i < leftSize; i++) {
        leftArr[i] = arr[left + i];
    }

    for (size_t i = 0; i < rightSize; i++) {
        rightArr[i] = arr[middle + i + 1];
    }
       
    size_t i = 0;
    size_t j = 0;
    size_t k = left;

    while (i < leftSize && j < rightSize) {
        if (leftArr[i] <= rightArr[j]) {
            arr[k] = leftArr[i];
            i += 1;
        }
        else {
            arr[k] = rightArr[j];
            j += 1;
        }

        k += 1;
    }

    while (i < leftSize) {
        arr[k] = leftArr[i];
        i += 1;
        k += 1;

    }

    while (j < rightSize) {
        arr[k] = rightArr[j];
        j += 1;
        k += 1;
    }
}

template <class T>
void mergeSort(std::vector<T>& arr, size_t left, size_t right) {
    if (left < right)  {
        size_t middle = left + (right - left) / 2;

        mergeSort(arr, left, middle);
        mergeSort(arr, middle + 1, right);
        merge(arr, left, middle, right);
    }
}