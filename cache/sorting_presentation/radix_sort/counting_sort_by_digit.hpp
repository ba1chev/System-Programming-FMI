#pragma once

#include <vector>
#include "../constants.h"


template<class T>
void countingSortByDigit(std::vector<T>& container, T exp) {
    std::vector<T> result(container.size());
    std::vector<size_t> counter(DECIMAL_BASE, 0);

    for (const auto& value : container) {
        size_t digit = static_cast<size_t>((value / exp) % DECIMAL_BASE);
        counter[digit] += 1;
    }

    for (size_t i = 1; i < DECIMAL_BASE; i++) {
        counter[i] += counter[i - 1];
    }

    for (int i = static_cast<int>(container.size()) - 1; i >= 0; i--) {
        size_t digit = static_cast<size_t>((container[i] / exp) % DECIMAL_BASE);
        result[counter[digit] - 1] = container[i];
        counter[digit] -= 1;
    }

    container = result;
}