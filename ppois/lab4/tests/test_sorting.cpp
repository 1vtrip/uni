#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "sort/Sorting.h"
#include "sort/Student.h"

namespace {

/** @brief Зерно генератора: одинаковые «случайные» данные при каждом запуске. */
constexpr unsigned SEED = 42;
/** @brief Размер случайного массива для heapsort. */
constexpr int HEAP_RANDOM_SIZE = 1000;
/** @brief Размер случайного массива для stooge sort (она медленная). */
constexpr int STOOGE_RANDOM_SIZE = 60;
/** @brief Случайные значения берутся из [-RANDOM_LIMIT; RANDOM_LIMIT]. */
constexpr int RANDOM_LIMIT = 100;

/** @brief Проверяет обе сортировки на одном векторе: результат должен совпасть со std::sort. */
template <typename T>
void expectBothSortsWork(const std::vector<T>& data) {
    std::vector<T> expected = data;
    std::sort(expected.begin(), expected.end());

    std::vector<T> byHeap = data;
    heapSort(byHeap.begin(), byHeap.end());
    EXPECT_EQ(byHeap, expected);

    std::vector<T> byStooge = data;
    stoogeSort(byStooge.begin(), byStooge.end());
    EXPECT_EQ(byStooge, expected);
}

/** @brief Случайный вектор чисел заданного размера. */
std::vector<int> randomVector(int size) {
    std::mt19937 generator(SEED);
    std::uniform_int_distribution<int> distribution(-RANDOM_LIMIT, RANDOM_LIMIT);
    std::vector<int> result;
    for (int i = 0; i < size; ++i) {
        result.push_back(distribution(generator));
    }
    return result;
}

/** @brief Небольшой список студентов для тестов. */
std::vector<Student> sampleStudents() {
    return {
        Student("Петров", 521701, 7.5),
        Student("Иванов", 521704, 8.5),
        Student("Сидоров", 521702, 7.5),
        Student("Алексеев", 521703, 9.0),
    };
}

}  // namespace

// ---------- граничные случаи ----------

TEST(Sorting, EmptyRange) {
    expectBothSortsWork(std::vector<int>{});
}

TEST(Sorting, OneElement) {
    expectBothSortsWork(std::vector<int>{7});
}

TEST(Sorting, TwoElements) {
    expectBothSortsWork(std::vector<int>{2, 1});
}

TEST(Sorting, AlreadySorted) {
    expectBothSortsWork(std::vector<int>{1, 2, 3, 4, 5});
}

TEST(Sorting, ReverseOrder) {
    expectBothSortsWork(std::vector<int>{5, 4, 3, 2, 1});
}

TEST(Sorting, AllEqual) {
    expectBothSortsWork(std::vector<int>{3, 3, 3, 3});
}

TEST(Sorting, DuplicatesAndNegatives) {
    expectBothSortsWork(std::vector<int>{4, -1, 4, 0, -7, 2, -1});
}

// ---------- разные типы ----------

TEST(Sorting, CArray) {
    int heapArray[] = {5, 2, 9, 1, 7};
    int stoogeArray[] = {5, 2, 9, 1, 7};
    const int expected[] = {1, 2, 5, 7, 9};

    heapSort(std::begin(heapArray), std::end(heapArray));
    stoogeSort(std::begin(stoogeArray), std::end(stoogeArray));

    EXPECT_TRUE(std::equal(std::begin(heapArray), std::end(heapArray), std::begin(expected)));
    EXPECT_TRUE(std::equal(std::begin(stoogeArray), std::end(stoogeArray), std::begin(expected)));
}

TEST(Sorting, VectorOfDouble) {
    expectBothSortsWork(std::vector<double>{3.5, -1.25, 2.0, 0.5});
}

TEST(Sorting, VectorOfString) {
    expectBothSortsWork(std::vector<std::string>{"груша", "яблоко", "абрикос", "банан"});
}

TEST(Sorting, VectorOfStudent) {
    expectBothSortsWork(sampleStudents());
}

// ---------- компараторы ----------

TEST(Sorting, GreaterComparator) {
    std::vector<int> data = {3, 1, 4, 1, 5};
    const std::vector<int> expected = {5, 4, 3, 1, 1};

    std::vector<int> byHeap = data;
    heapSort(byHeap.begin(), byHeap.end(), std::greater<>());
    EXPECT_EQ(byHeap, expected);

    std::vector<int> byStooge = data;
    stoogeSort(byStooge.begin(), byStooge.end(), std::greater<>());
    EXPECT_EQ(byStooge, expected);
}

TEST(Sorting, LambdaComparatorByName) {
    auto byName = [](const Student& a, const Student& b) { return a.name() < b.name(); };
    const std::vector<std::string> expected = {"Алексеев", "Иванов", "Петров", "Сидоров"};

    std::vector<Student> byHeap = sampleStudents();
    heapSort(byHeap.begin(), byHeap.end(), byName);
    std::vector<Student> byStooge = sampleStudents();
    stoogeSort(byStooge.begin(), byStooge.end(), byName);

    for (std::size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(byHeap[i].name(), expected[i]);
        EXPECT_EQ(byStooge[i].name(), expected[i]);
    }
}

// ---------- случайные данные ----------

TEST(Sorting, HeapSortRandomMatchesStdSort) {
    std::vector<int> data = randomVector(HEAP_RANDOM_SIZE);
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());

    heapSort(data.begin(), data.end());
    EXPECT_EQ(data, expected);
}

TEST(Sorting, StoogeSortRandomMatchesStdSort) {
    std::vector<int> data = randomVector(STOOGE_RANDOM_SIZE);
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());

    stoogeSort(data.begin(), data.end());
    EXPECT_EQ(data, expected);
}
