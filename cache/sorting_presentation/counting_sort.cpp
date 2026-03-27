#include <iostream>
#include <vector>
#include <algorithm>
#include <type_traits>


template<class T>
void countingSort(std::vector<T>& container) {
    static_assert(std::is_integral_v<T>, "Counting sort requires an integral type");
    if (container.empty()) return;

    T maxValue = *std::max_element(container.begin(), container.end());
    if (maxValue < 0) return;

    std::vector<size_t> counter(static_cast<size_t>(maxValue) + 1, 0);

    for (const auto& currentElement: container) {
        if (currentElement < 0) return;
        counter[static_cast<size_t>(currentElement)]++;
    }

    size_t index = 0;
    for (T i = 0; i <= maxValue; i++) {
        while (counter[static_cast<size_t>(i)] > 0) {
            container[index++] = i;
            counter[static_cast<size_t>(i)] -= 1;
        }
    }
}