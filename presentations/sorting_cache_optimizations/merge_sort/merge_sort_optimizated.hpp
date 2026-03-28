#pragma once

#include <vector>
#include <algorithm>
#include <cstddef>


template <class T>
void mergeRanges(const std::vector<T>& source, std::vector<T>& destination, size_t left, size_t middle, size_t right) {
    size_t i = left;
    size_t j = middle;
    size_t k = left;

    while (i < middle && j < right) {
        if (source[i] <= source[j]) {
            destination[k] = source[i];
            i += 1;
        } else {
            destination[k] = source[j];
            j += 1;
        }

        k += 1;
    }

    while (i < middle) {
        destination[k] = source[i];
        i += 1;
        k += 1;
    }

    while (j < right) {
        destination[k] = source[j];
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

    std::vector<T> buffer(size);
    std::vector<T>* source = &array;
    std::vector<T>* destination = &buffer;

    for (size_t width = 1; width < size; width *= 2) {
        for (size_t left = 0; left < size; left += 2 * width) {
            size_t middle = std::min(left + width, size);
            size_t right = std::min(left + 2 * width, size);

            mergeRanges(*source, *destination, left, middle, right);
        }

        std::swap(source, destination);
    }

    if (source != &array) {
        array = *source;
    }
}