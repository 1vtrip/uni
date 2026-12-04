#pragma once
#include <functional>   // std::less
#include <iterator>     // std::iterator_traits
#include <utility>      // std::iter_swap

/**
 * @brief Пирамидальная сортировка диапазона [first, last).
 * @tparam RandomIt итератор произвольного доступа (указатель на элемент массива, итератор vector)
 * @tparam Compare  comp(a, b) == true, если a должен стоять раньше b (как в std::sort)
 */
template <typename RandomIt, typename Compare = std::less<>>
void heapSort(RandomIt first, RandomIt last, Compare comp = Compare{});

/** @brief Сортировка «по частям» (Stooge sort) диапазона [first, last). */
template <typename RandomIt, typename Compare = std::less<>>
void stoogeSort(RandomIt first, RandomIt last, Compare comp = Compare{});
