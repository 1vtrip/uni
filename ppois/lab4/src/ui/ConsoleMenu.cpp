#include "ui/ConsoleMenu.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <random>
#include <utility>
#include <vector>

#include "sort/Sorting.h"
#include "sort/Student.h"

namespace {

// ---------- пункты меню ----------

enum MainItem { EXIT = 0, SORTING = 1, GRAPH = 2 };
enum DataKind { INT_ARRAY = 1, DOUBLES, STRINGS, STUDENTS };
enum Algorithm { HEAP_SORT = 1, STOOGE_SORT };
enum Order { ASCENDING = 1, DESCENDING, BY_NAME };
enum GraphAction {
    BACK = 0, ADD_VERTEX, ADD_EDGE, REMOVE_VERTEX, REMOVE_EDGE, CHECK, VERTEX_DEGREES, EDGE_DEGREE,
    SHOW, TRAVERSALS, NEIGHBOURS, ERASE_VERTEX_BY_ITERATOR, ERASE_EDGE_BY_ITERATOR, COMPARE_WITH_COPY,
    LOAD_DEMO, CLEAR, LAST_GRAPH_ACTION = CLEAR
};

const char* const MAIN_MENU_TEXT =
    "\n=== ЛР4: обобщённое программирование ===\n"
    "1. Сортировки\n"
    "2. Граф\n"
    "0. Выход\n";

const char* const GRAPH_MENU_TEXT =
    "\n--- Ориентированный граф (вершины — строки) ---\n"
    " 1. Добавить вершину          2. Добавить дугу\n"
    " 3. Удалить вершину           4. Удалить дугу\n"
    " 5. Проверить вершину и дугу  6. Степени вершины\n"
    " 7. Степень дуги              8. Показать граф\n"
    " 9. Обход всех вершин и дуг  10. Обход соседей вершины\n"
    "11. Удалить вершину итератором\n"
    "12. Удалить дугу итератором\n"
    "13. Сравнить с копией        14. Загрузить демо-граф\n"
    "15. Очистить граф             0. Назад\n";

/** @brief Размер случайного массива int. */
constexpr int ARRAY_SIZE = 10;
/** @brief Случайные числа берутся из [-RANDOM_LIMIT; RANDOM_LIMIT]. */
constexpr int RANDOM_LIMIT = 50;

/** @brief Демо-граф: вершины и дуги. */
const char* const DEMO_VERTICES[] = {"A", "B", "C", "D", "E"};
const std::pair<const char*, const char*> DEMO_EDGES[] = {
    {"A", "B"}, {"A", "C"}, {"B", "C"}, {"C", "D"}, {"D", "A"}, {"E", "B"}};

// ---------- помощники для сортировок ----------

/** @brief Запускает выбранную сортировку. */
template <typename Iterator, typename Compare>
void runSort(int algorithm, Iterator first, Iterator last, Compare comp) {
    if (algorithm == HEAP_SORT) {
        heapSort(first, last, comp);
    } else {
        stoogeSort(first, last, comp);
    }
}

/** @brief Печатает заголовок и значения диапазона через std::for_each. */
template <typename Iterator>
void printValues(std::ostream& out, const std::string& title, Iterator first, Iterator last) {
    out << title;
    std::for_each(first, last, [&out](const auto& value) { out << "  " << value; });
    out << '\n';
}

/** @brief Показывает «до» и «после» сортировки и сверяет результат со std::sort. */
template <typename Iterator, typename Compare>
void demonstrateSort(std::ostream& out, Iterator first, Iterator last, int algorithm, Compare comp) {
    using Value = typename std::iterator_traits<Iterator>::value_type;
    std::vector<Value> expected(first, last);
    std::sort(expected.begin(), expected.end(), comp);

    printValues(out, "До:    ", first, last);
    runSort(algorithm, first, last, comp);
    printValues(out, "После: ", first, last);
    bool same = std::equal(first, last, expected.begin());
    out << "Совпадает с std::sort: " << (same ? "да" : "нет") << '\n';
}

/** @brief По возрастанию (std::less) или по убыванию (std::greater). */
template <typename Iterator>
void demonstrateByOrder(std::ostream& out, Iterator first, Iterator last, int algorithm, int order) {
    if (order == DESCENDING) {
        demonstrateSort(out, first, last, algorithm, std::greater<>());
    } else {
        demonstrateSort(out, first, last, algorithm, std::less<>());
    }
}

// ---------- помощники для графа ----------

/** @brief Печатает заголовок и дуги диапазона через std::for_each. */
template <typename Iterator>
void printEdges(std::ostream& out, const std::string& title, Iterator first, Iterator last) {
    out << title;
    std::for_each(first, last, [&out](const auto& edge) { out << "  " << edge.first << "->" << edge.second; });
    out << '\n';
}

const char* yesNo(bool value) {
    return value ? "да" : "нет";
}

}  // namespace

ConsoleMenu::ConsoleMenu(std::istream& in, std::ostream& out) : input_(in, out), out_(out) {
    loadDemoGraph();
}

void ConsoleMenu::run() {
    while (true) {
        out_ << MAIN_MENU_TEXT;
        int choice = input_.readInt("Выбор: ", EXIT, GRAPH);
        if (choice == EXIT) {
            return;
        }
        if (choice == SORTING) {
            sortingMenu();
        } else {
            graphMenu();
        }
    }
}

// ---------- сортировки ----------

void ConsoleMenu::sortingMenu() {
    out_ << "\n--- Сортировки ---\n"
         << "Данные: 1. int[] (случайные)  2. vector<double>  3. vector<string>  4. vector<Student>\n";
    int kind = input_.readInt("Выбор: ", INT_ARRAY, STUDENTS);
    int algorithm = input_.readInt("Алгоритм: 1. Heapsort  2. Stooge sort\nВыбор: ", HEAP_SORT, STOOGE_SORT);
    bool students = (kind == STUDENTS);
    out_ << "Порядок: 1. по возрастанию  2. по убыванию" << (students ? "  3. по имени (лямбда)" : "") << '\n';
    int order = input_.readInt("Выбор: ", ASCENDING, students ? BY_NAME : DESCENDING);

    switch (kind) {
        case INT_ARRAY: sortIntArray(algorithm, order); break;
        case DOUBLES: sortDoubles(algorithm, order); break;
        case STRINGS: sortStrings(algorithm, order); break;
        default: sortStudents(algorithm, order); break;
    }
}

void ConsoleMenu::sortIntArray(int algorithm, int order) {
    int numbers[ARRAY_SIZE];
    std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> distribution(-RANDOM_LIMIT, RANDOM_LIMIT);
    for (int& number : numbers) {
        number = distribution(generator);
    }
    demonstrateByOrder(out_, std::begin(numbers), std::end(numbers), algorithm, order);
}

void ConsoleMenu::sortDoubles(int algorithm, int order) {
    std::vector<double> numbers = {3.5, -1.25, 2.0, 0.5, 9.75, -4.0, 2.0};
    demonstrateByOrder(out_, numbers.begin(), numbers.end(), algorithm, order);
}

void ConsoleMenu::sortStrings(int algorithm, int order) {
    std::vector<std::string> words = {"груша", "яблоко", "абрикос", "банан", "вишня"};
    demonstrateByOrder(out_, words.begin(), words.end(), algorithm, order);
}

void ConsoleMenu::sortStudents(int algorithm, int order) {
    std::vector<Student> students = {
        Student("Петров", 521701, 7.5), Student("Иванов", 521704, 8.5), Student("Сидоров", 521702, 7.5),
        Student("Алексеев", 521703, 9.0), Student("Борисова", 521705, 6.0)};
    auto byName = [](const Student& a, const Student& b) { return a.name() < b.name(); };
    auto byMarkDescending = [](const Student& a, const Student& b) { return b < a; };

    if (order == BY_NAME) {
        demonstrateSort(out_, students.begin(), students.end(), algorithm, byName);
    } else if (order == DESCENDING) {
        demonstrateSort(out_, students.begin(), students.end(), algorithm, byMarkDescending);
    } else {
        demonstrateSort(out_, students.begin(), students.end(), algorithm, std::less<>());
    }
}

// ---------- граф ----------

void ConsoleMenu::graphMenu() {
    while (true) {
        out_ << GRAPH_MENU_TEXT;
        int action = input_.readInt("Выбор: ", BACK, LAST_GRAPH_ACTION);
        if (action == BACK) {
            return;
        }
        try {
            runGraphAction(action);
        } catch (const GraphException& error) {
            out_ << "Ошибка: " << error.what() << '\n';
        }
    }
}

void ConsoleMenu::runGraphAction(int action) {
    switch (action) {
        case ADD_VERTEX: addVertex(); break;
        case ADD_EDGE: addEdge(); break;
        case REMOVE_VERTEX: removeVertex(); break;
        case REMOVE_EDGE: removeEdge(); break;
        case CHECK: checkVertexAndEdge(); break;
        case VERTEX_DEGREES: showVertexDegrees(); break;
        case EDGE_DEGREE: showEdgeDegree(); break;
        case SHOW: showGraph(); break;
        case TRAVERSALS: showAllTraversals(); break;
        case NEIGHBOURS: showNeighbourTraversals(); break;
        case ERASE_VERTEX_BY_ITERATOR: eraseVertexByIterator(); break;
        case ERASE_EDGE_BY_ITERATOR: eraseEdgeByIterator(); break;
        case COMPARE_WITH_COPY: compareWithCopy(); break;
        case LOAD_DEMO: loadDemoGraph(); break;
        default: clearGraph(); break;
    }
}

void ConsoleMenu::addVertex() {
    graph_.addVertex(input_.readLine("Вершина: "));
    out_ << "Вершина добавлена.\n";
}

void ConsoleMenu::addEdge() {
    std::string from = input_.readLine("Откуда: ");
    std::string to = input_.readLine("Куда: ");
    graph_.addEdge(from, to);
    out_ << "Дуга добавлена.\n";
}

void ConsoleMenu::removeVertex() {
    graph_.removeVertex(input_.readLine("Вершина: "));
    out_ << "Вершина и все её дуги удалены.\n";
}

void ConsoleMenu::removeEdge() {
    std::string from = input_.readLine("Откуда: ");
    std::string to = input_.readLine("Куда: ");
    graph_.removeEdge(from, to);
    out_ << "Дуга удалена.\n";
}

void ConsoleMenu::checkVertexAndEdge() {
    std::string vertex = input_.readLine("Вершина: ");
    out_ << "Вершина «" << vertex << "» есть: " << yesNo(graph_.hasVertex(vertex)) << '\n';
    std::string from = input_.readLine("Дуга, откуда: ");
    std::string to = input_.readLine("Дуга, куда: ");
    out_ << "Дуга " << from << "->" << to << " есть: " << yesNo(graph_.hasEdge(from, to)) << '\n';
}

void ConsoleMenu::showVertexDegrees() {
    std::string vertex = input_.readLine("Вершина: ");
    out_ << "Входящих дуг: " << graph_.inDegree(vertex) << '\n'
         << "Исходящих дуг: " << graph_.outDegree(vertex) << '\n'
         << "Степень: " << graph_.degree(vertex) << '\n';
}

void ConsoleMenu::showEdgeDegree() {
    std::string from = input_.readLine("Откуда: ");
    std::string to = input_.readLine("Куда: ");
    out_ << "Степень дуги (число других дуг с общей вершиной): " << graph_.edgeDegree(from, to) << '\n';
}

void ConsoleMenu::showGraph() {
    out_ << graph_ << '\n';
}

void ConsoleMenu::showAllTraversals() {
    printValues(out_, "Вершины вперёд:", graph_.cbegin(), graph_.cend());
    printValues(out_, "Вершины назад: ", graph_.crbegin(), graph_.crend());
    printEdges(out_, "Дуги вперёд:   ", graph_.cedgesBegin(), graph_.cedgesEnd());
    printEdges(out_, "Дуги назад:    ", graph_.credgesBegin(), graph_.credgesEnd());
}

void ConsoleMenu::showNeighbourTraversals() {
    std::string vertex = input_.readLine("Вершина: ");
    printEdges(out_, "Инцидентные дуги вперёд:", graph_.cincidentBegin(vertex), graph_.cincidentEnd(vertex));
    printEdges(out_, "Инцидентные дуги назад: ", graph_.crincidentBegin(vertex), graph_.crincidentEnd(vertex));
    printValues(out_, "Смежные вершины вперёд: ", graph_.cadjacentBegin(vertex), graph_.cadjacentEnd(vertex));
    printValues(out_, "Смежные вершины назад:  ", graph_.cradjacentBegin(vertex), graph_.cradjacentEnd(vertex));
    printValues(out_, "Однонаправленный обход: ",
                graph_.cadjacentForwardBegin(vertex), graph_.cadjacentForwardEnd(vertex));
}

void ConsoleMenu::eraseVertexByIterator() {
    std::string vertex = input_.readLine("Вершина: ");
    auto position = std::find(graph_.cbegin(), graph_.cend(), vertex);
    if (position == graph_.cend()) {
        out_ << "Такой вершины нет.\n";
        return;
    }
    auto next = graph_.erase(position);
    out_ << "Вершина удалена через итератор. Следующая: " << (next == graph_.end() ? "нет" : *next) << '\n';
}

void ConsoleMenu::eraseEdgeByIterator() {
    std::string from = input_.readLine("Откуда: ");
    std::string to = input_.readLine("Куда: ");
    auto position = std::find_if(graph_.cedgesBegin(), graph_.cedgesEnd(),
                                 [&from, &to](const auto& edge) { return edge.first == from && edge.second == to; });
    if (position == graph_.cedgesEnd()) {
        out_ << "Такой дуги нет.\n";
        return;
    }
    auto next = graph_.erase(position);
    std::string nextText = (next == graph_.edgesEnd()) ? "нет" : (*next).first + "->" + (*next).second;
    out_ << "Дуга удалена через итератор. Следующая: " << nextText << '\n';
}

void ConsoleMenu::compareWithCopy() {
    DirectedGraph<std::string> copy = graph_;
    out_ << "Создана копия. Копия == граф: " << yesNo(copy == graph_) << '\n';
    copy.addVertex(input_.readLine("Новая вершина для копии: "));
    out_ << "Копия:\n" << copy << '\n'
         << "Копия == граф: " << yesNo(copy == graph_) << '\n'
         << "Граф < копия: " << yesNo(graph_ < copy) << '\n'
         << "Исходный граф не изменился:\n" << graph_ << '\n';
}

void ConsoleMenu::loadDemoGraph() {
    graph_.clear();
    for (const char* vertex : DEMO_VERTICES) {
        graph_.addVertex(vertex);
    }
    for (const auto& edge : DEMO_EDGES) {
        graph_.addEdge(edge.first, edge.second);
    }
    out_ << "Загружен демо-граф:\n" << graph_ << '\n';
}

void ConsoleMenu::clearGraph() {
    graph_.clear();
    out_ << "Граф очищен.\n";
}
