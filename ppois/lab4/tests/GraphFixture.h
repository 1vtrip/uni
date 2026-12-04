#pragma once
#include <gtest/gtest.h>

#include <string>

#include "graph/DirectedGraph.h"

/** @brief Граф из строк — основной тип в тестах. */
using StringGraph = DirectedGraph<std::string>;

/**
 * @brief Общий граф для тестов.
 * @details Вершины A B C D E, дуги A->B A->C B->C C->D D->A E->B.
 *          Обход дуг идёт по вершинам: A->B A->C | B->C | C->D | D->A | E->B.
 */
class GraphTest : public ::testing::Test {
protected:
    void SetUp() override {
        graph = StringGraph{"A", "B", "C", "D", "E"};
        graph.addEdge("A", "B");
        graph.addEdge("A", "C");
        graph.addEdge("B", "C");
        graph.addEdge("C", "D");
        graph.addEdge("D", "A");
        graph.addEdge("E", "B");
    }

    StringGraph graph;
};

/** @brief Склеивает значения из диапазона итераторов: {"A","B"} → "AB". */
template <typename Iterator>
std::string joinValues(Iterator first, Iterator last) {
    std::string result;
    for (; first != last; ++first) {
        result += *first;
    }
    return result;
}

/** @brief Склеивает дуги из диапазона итераторов: (A,B),(B,C) → "AB BC". */
template <typename Iterator>
std::string joinEdges(Iterator first, Iterator last) {
    std::string result;
    for (; first != last; ++first) {
        auto edge = *first;
        if (!result.empty()) {
            result += ' ';
        }
        result += edge.first + edge.second;
    }
    return result;
}
