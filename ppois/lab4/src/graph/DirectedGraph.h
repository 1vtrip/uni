#pragma once
#include <cstddef>
#include <initializer_list>
#include <utility>

#include "graph/GraphExceptions.h"

/**
 * @brief Ориентированный граф на структуре Вирта.
 * @details Вершины («ведущие», Leader) хранятся в двусвязном списке.
 *          У каждой вершины свой двусвязный список исходящих дуг («ведомые», Trailer).
 *          Вершина определяется своим значением: значения уникальны, у T должен быть ==.
 *          Петли и кратные дуги запрещены.
 * @tparam T тип значения вершины
 */
template <typename T>
class DirectedGraph {
public:
    using value_type      = T;
    using reference       = T&;
    using const_reference = const T&;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;

    // ---------- жизненный цикл ----------

    /** @brief Пустой граф. */
    DirectedGraph() = default;
    /** @brief Граф из списка вершин без дуг: DirectedGraph<int> g{1, 2, 3}. */
    DirectedGraph(std::initializer_list<T> vertices);
    /** @brief Глубокая копия: новые вершины и дуги в том же порядке. */
    DirectedGraph(const DirectedGraph& other);
    /** @brief Перемещение: забирает узлы у other, other становится пустым. */
    DirectedGraph(DirectedGraph&& other) noexcept;
    /** @brief Освобождает все вершины и дуги. */
    ~DirectedGraph();
    /** @brief Присваивание через copy-and-swap: other уже копия (или перемещённый граф). */
    DirectedGraph& operator=(DirectedGraph other) noexcept;
    /** @brief Обмен содержимым с другим графом за O(1). */
    void swap(DirectedGraph& other) noexcept;

    // ---------- состояние ----------

    /** @brief true, если в графе нет вершин. */
    bool empty() const noexcept;
    /** @brief Удаляет все вершины и дуги. */
    void clear() noexcept;
    /** @brief Число вершин. */
    size_type vertexCount() const noexcept;
    /** @brief Число дуг. */
    size_type edgeCount() const noexcept;

    // ---------- проверки и степени ----------

    /** @brief Есть ли вершина с таким значением. */
    bool hasVertex(const T& value) const;
    /** @brief Есть ли дуга from → to (направление важно). */
    bool hasEdge(const T& from, const T& to) const;
    /** @brief Полустепень захода: число входящих дуг. @throws VertexNotFoundException */
    size_type inDegree(const T& value) const;
    /** @brief Полустепень исхода: число исходящих дуг. @throws VertexNotFoundException */
    size_type outDegree(const T& value) const;
    /** @brief Степень вершины: входящие + исходящие. @throws VertexNotFoundException */
    size_type degree(const T& value) const;
    /**
     * @brief Степень дуги: число других дуг, у которых есть общая вершина с дугой from → to.
     * @details (degree(from) − 1) + (degree(to) − 1): саму дугу не считаем.
     * @throws VertexNotFoundException, EdgeNotFoundException
     */
    size_type edgeDegree(const T& from, const T& to) const;

    // ---------- изменение ----------

    /** @brief Добавляет вершину в конец списка. @throws DuplicateVertexException */
    void addVertex(const T& value);
    /**
     * @brief Добавляет дугу from → to.
     * @throws VertexNotFoundException, SelfLoopException, DuplicateEdgeException
     */
    void addEdge(const T& from, const T& to);
    /** @brief Удаляет вершину и все её дуги (входящие и исходящие). @throws VertexNotFoundException */
    void removeVertex(const T& value);
    /** @brief Удаляет дугу from → to. @throws VertexNotFoundException, EdgeNotFoundException */
    void removeEdge(const T& from, const T& to);

private:
    struct Leader;

    /** @brief Ведомый — дуга from → to, элемент списка исходящих дуг вершины from. */
    struct Trailer {
        Leader* from;
        Leader* to;
        Trailer* prev = nullptr;
        Trailer* next = nullptr;
    };

    /** @brief Ведущий — вершина, элемент списка вершин. */
    struct Leader {
        T value;
        Leader* prev = nullptr;
        Leader* next = nullptr;
        Trailer* trailHead = nullptr;   ///< первая исходящая дуга
        Trailer* trailTail = nullptr;   ///< последняя исходящая дуга
        size_type inCount = 0;          ///< число входящих дуг («count» у Вирта)
        size_type outCount = 0;         ///< число исходящих дуг
    };

    Leader* head_ = nullptr;
    Leader* tail_ = nullptr;
    size_type vertexCount_ = 0;
    size_type edgeCount_ = 0;

    /** @brief Вершина с таким значением или nullptr. */
    Leader* findLeader(const T& value) const;
    /** @brief Вершина с таким значением. @throws VertexNotFoundException */
    Leader* requireLeader(const T& value) const;
    /** @brief Дуга from → to или nullptr. */
    Trailer* findTrailer(const Leader* from, const Leader* to) const;
    /** @brief Дуга между вершинами с такими значениями. @throws VertexNotFoundException, EdgeNotFoundException */
    Trailer* requireTrailer(const T& from, const T& to) const;
    /** @brief Вынимает дугу из списка, обновляет счётчики и удаляет её. */
    void deleteTrailer(Trailer* trailer);
    /** @brief Удаляет все дуги, которые входят в вершину target. */
    void deleteIncomingTrailers(const Leader* target);
    /** @brief Вынимает вершину (без дуг) из списка и удаляет её. */
    void deleteLeader(Leader* leader);
};

#include "graph/DirectedGraph.tpp"
