#pragma once
#include <istream>
#include <ostream>
#include <string>

#include "graph/DirectedGraph.h"
#include "ui/Input.h"

/**
 * @brief Консольное меню: демонстрация сортировок и ориентированного графа.
 * @details Весь ввод-вывод лабораторной здесь; классы сортировок и графа консоль не трогают.
 *          Работает с любыми потоками, поэтому меню можно прогнать и из файла.
 */
class ConsoleMenu {
public:
    ConsoleMenu(std::istream& in, std::ostream& out);

    /** @brief Главный цикл меню до выбора «0. Выход». */
    void run();

private:
    // ---------- сортировки ----------
    void sortingMenu();
    void sortIntArray(int algorithm, int order);
    void sortDoubles(int algorithm, int order);
    void sortStrings(int algorithm, int order);
    void sortStudents(int algorithm, int order);

    // ---------- граф ----------
    void graphMenu();
    void runGraphAction(int action);
    void addVertex();
    void addEdge();
    void removeVertex();
    void removeEdge();
    void checkVertexAndEdge();
    void showVertexDegrees();
    void showEdgeDegree();
    void showGraph();
    void showAllTraversals();
    void showNeighbourTraversals();
    void eraseVertexByIterator();
    void eraseEdgeByIterator();
    void compareWithCopy();
    void loadDemoGraph();
    void clearGraph();

    Input input_;
    std::ostream& out_;
    DirectedGraph<std::string> graph_;
};
