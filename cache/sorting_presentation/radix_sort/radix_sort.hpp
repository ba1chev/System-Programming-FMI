#pragma once

#include <vector>
#include "counting_sort_by_digit.hpp"
#include "../constants.h"


template<class T>
void radixSort(std::vector<T>& container) {
    if (container.empty()) return;

    for (const auto& value : container) {
        if (value < 0) return;
    }

    T maxValue = *std::max_element(container.begin(), container.end());
    for (T exponent = 1; maxValue / exponent > 0; exponent *= DECIMAL_BASE) {
        countingSortByDigit(container, exponent);
    }
}