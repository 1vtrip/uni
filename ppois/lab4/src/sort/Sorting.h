#pragma once
#include <functional>   // std::less
#include <iterator>     // std::iterator_traits
#include <utility>      // std::iter_swap

namespace detail {

/**
 * @brief Просеивание вниз: восстанавливает кучу (max-heap) из узла i.
 * @details Поддеревья узла i уже являются кучами. Узел опускается вниз,
 *          пока он «меньше» (по comp) большего из своих детей.
 * @param first начало массива-кучи
 * @param i     индекс просеиваемого узла
 * @param n     размер кучи (элементы с индексом >= n не трогаем)
 * @param comp  компаратор: comp(a, b) == true, если a «меньше» b
 */
template <typename RandomIt, typename Compare>
void siftDown(RandomIt first,
              typename std::iterator_traits<RandomIt>::difference_type i,
              typename std::iterator_traits<RandomIt>::difference_type n,
              Compare comp) {
    while (2 * i + 1 < n) {                  // пока есть левый ребёнок
        auto child = 2 * i + 1;
        if (child + 1 < n && comp(first[child], first[child + 1])) {
            ++child;                         // правый ребёнок больше левого
        }
        if (!comp(first[i], first[child])) {
            return;                          // родитель не меньше ребёнка: куча восстановлена
        }
        std::iter_swap(first + i, first + child);
        i = child;
    }
}

}  // namespace detail

/**
 * @brief Пирамидальная сортировка диапазона [first, last).
 * @details O(n log n) всегда, доп. память O(1), неустойчивая.
 * @tparam RandomIt итератор произвольного доступа (указатель на элемент массива, итератор vector)
 * @tparam Compare  comp(a, b) == true, если a должен стоять раньше b (как в std::sort)
 */
template <typename RandomIt, typename Compare = std::less<>>
void heapSort(RandomIt first, RandomIt last, Compare comp = Compare{}) {
    auto n = last - first;   // знаковый difference_type: цикл «вниз до 0» не зациклится
    if (n < 2) {
        return;
    }
    // 1. Построение кучи: от последнего узла, у которого есть дети, к корню
    for (auto i = n / 2 - 1; i >= 0; --i) {
        detail::siftDown(first, i, n, comp);
    }
    // 2. Максимум (корень) уходит в конец, куча уменьшается на 1 и восстанавливается
    for (auto heapSize = n - 1; heapSize > 0; --heapSize) {
        std::iter_swap(first, first + heapSize);
        detail::siftDown(first, decltype(n){0}, heapSize, comp);
    }
}

/**
 * @brief Сортировка «по частям» (Stooge sort) диапазона [first, last).
 * @details Рекурсивно: первые 2/3, последние 2/3, снова первые 2/3.
 *          Сложность O(n^(log 3 / log 1.5)) ≈ O(n^2.71), неустойчивая.
 */
template <typename RandomIt, typename Compare = std::less<>>
void stoogeSort(RandomIt first, RandomIt last, Compare comp = Compare{}) {
    auto n = last - first;
    if (n < 2) {
        return;
    }
    if (comp(*(last - 1), *first)) {
        std::iter_swap(first, last - 1);     // последний «меньше» первого — меняем
    }
    if (n >= 3) {
        auto third = n / 3;
        stoogeSort(first, last - third, comp);   // первые 2/3
        stoogeSort(first + third, last, comp);   // последние 2/3
        stoogeSort(first, last - third, comp);   // снова первые 2/3
    }
}
