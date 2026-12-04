#pragma once
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <ostream>
#include <type_traits>
#include <utility>

#include "graph/GraphExceptions.h"

/**
 * @brief Ориентированный граф на структуре Вирта.
 * @details Вершины («ведущие», Leader) хранятся в двусвязном списке.
 *          У каждой вершины свой двусвязный список исходящих дуг («ведомые», Trailer).
 *          Вершина определяется своим значением: значения уникальны, у T должен быть ==.
 *          Петли и кратные дуги запрещены.
 *          Итераторы ведут себя как у std::list: добавление их не портит,
 *          удаление портит только итераторы на удалённые элементы.
 * @tparam T тип значения вершины
 */
template <typename T>
class DirectedGraph {
private:
    struct Leader;
    struct Trailer;

public:
    using value_type      = T;
    using reference       = T&;
    using const_reference = const T&;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    /** @brief Дуга при обходе: пара (откуда, куда). */
    using edge_type       = std::pair<const T&, const T&>;

    // ---------- итератор по вершинам ----------

    /**
     * @brief Двунаправленный итератор по вершинам в порядке добавления.
     * @tparam IsConst true — константный (только чтение), false — обычный
     */
    template <bool IsConst>
    class VertexIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using reference         = std::conditional_t<IsConst, const T&, T&>;
        using pointer           = std::conditional_t<IsConst, const T*, T*>;

        VertexIterator() = default;

        /** @brief Обычный итератор можно превратить в константный (наоборот нельзя). */
        template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        VertexIterator(const VertexIterator<OtherConst>& other) : node_(other.node_), owner_(other.owner_) {}

        /** @brief Значение вершины. @throws InvalidIteratorException для end() */
        reference operator*() const {
            return requireNode()->value;
        }
        pointer operator->() const {
            return &requireNode()->value;
        }

        /** @brief Следующая вершина. */
        VertexIterator& operator++() {
            node_ = requireNode()->next;
            return *this;
        }
        VertexIterator operator++(int) {
            VertexIterator old = *this;
            ++*this;
            return old;
        }

        /** @brief Предыдущая вершина; --end() даёт последнюю (нужно для reverse_iterator). */
        VertexIterator& operator--() {
            node_ = (node_ == nullptr) ? owner_->tail_ : node_->prev;
            return *this;
        }
        VertexIterator operator--(int) {
            VertexIterator old = *this;
            --*this;
            return old;
        }

        bool operator==(const VertexIterator& other) const {
            return node_ == other.node_;
        }
        bool operator!=(const VertexIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class DirectedGraph;
        template <bool> friend class VertexIterator;

        VertexIterator(Leader* node, const DirectedGraph* owner) : node_(node), owner_(owner) {}

        Leader* requireNode() const {
            if (node_ == nullptr) {
                throw InvalidIteratorException("Итератор вершин указывает на end()");
            }
            return node_;
        }

        Leader* node_ = nullptr;                  ///< текущая вершина, nullptr — это end()
        const DirectedGraph* owner_ = nullptr;    ///< граф, чтобы --end() нашёл последнюю вершину
    };

    // ---------- итератор по дугам ----------

    /**
     * @brief Двунаправленный итератор по всем дугам.
     * @details Порядок: дуги первой вершины, потом второй и т.д.
     *          Разыменование даёт пару (откуда, куда) — edge_type.
     */
    template <bool IsConst>
    class EdgeIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = edge_type;
        using difference_type   = std::ptrdiff_t;
        using reference         = edge_type;   // пара создаётся при разыменовании
        using pointer           = void;        // operator-> у пары-значения не нужен

        EdgeIterator() = default;

        /** @brief Обычный итератор можно превратить в константный (наоборот нельзя). */
        template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        EdgeIterator(const EdgeIterator<OtherConst>& other) : edge_(other.edge_), owner_(other.owner_) {}

        /** @brief Дуга как пара (откуда, куда). @throws InvalidIteratorException для end() */
        edge_type operator*() const {
            Trailer* edge = requireEdge();
            return edge_type(edge->from->value, edge->to->value);
        }

        /** @brief Следующая дуга: дальше по списку вершины или первая дуга следующих вершин. */
        EdgeIterator& operator++() {
            edge_ = nextEdge(requireEdge());
            return *this;
        }
        EdgeIterator operator++(int) {
            EdgeIterator old = *this;
            ++*this;
            return old;
        }

        /** @brief Предыдущая дуга; --end() даёт последнюю дугу графа. */
        EdgeIterator& operator--() {
            edge_ = owner_->prevEdge(edge_);
            return *this;
        }
        EdgeIterator operator--(int) {
            EdgeIterator old = *this;
            --*this;
            return old;
        }

        bool operator==(const EdgeIterator& other) const {
            return edge_ == other.edge_;
        }
        bool operator!=(const EdgeIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class DirectedGraph;
        template <bool> friend class EdgeIterator;

        EdgeIterator(Trailer* edge, const DirectedGraph* owner) : edge_(edge), owner_(owner) {}

        Trailer* requireEdge() const {
            if (edge_ == nullptr) {
                throw InvalidIteratorException("Итератор дуг указывает на end()");
            }
            return edge_;
        }

        Trailer* edge_ = nullptr;                 ///< текущая дуга, nullptr — это end()
        const DirectedGraph* owner_ = nullptr;
    };

    // ---------- итератор по инцидентным дугам ----------

    /**
     * @brief Двунаправленный итератор по дугам, инцидентным вершине: исходящим и входящим.
     * @details Идёт по всем дугам графа в том же порядке, что EdgeIterator,
     *          и пропускает дуги, которые не касаются вершины.
     */
    template <bool IsConst>
    class IncidentEdgeIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = edge_type;
        using difference_type   = std::ptrdiff_t;
        using reference         = edge_type;
        using pointer           = void;

        IncidentEdgeIterator() = default;

        /** @brief Обычный итератор можно превратить в константный (наоборот нельзя). */
        template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        IncidentEdgeIterator(const IncidentEdgeIterator<OtherConst>& other)
            : edge_(other.edge_), vertex_(other.vertex_), owner_(other.owner_) {}

        /** @brief Дуга как пара (откуда, куда). @throws InvalidIteratorException для end() */
        edge_type operator*() const {
            Trailer* edge = requireEdge();
            return edge_type(edge->from->value, edge->to->value);
        }

        /** @brief Следующая дуга, которая касается вершины. */
        IncidentEdgeIterator& operator++() {
            edge_ = firstIncidentFrom(nextEdge(requireEdge()), vertex_);
            return *this;
        }
        IncidentEdgeIterator operator++(int) {
            IncidentEdgeIterator old = *this;
            ++*this;
            return old;
        }

        /** @brief Предыдущая дуга, которая касается вершины; --end() даёт последнюю такую. */
        IncidentEdgeIterator& operator--() {
            edge_ = owner_->lastIncidentUpTo(owner_->prevEdge(edge_), vertex_);
            return *this;
        }
        IncidentEdgeIterator operator--(int) {
            IncidentEdgeIterator old = *this;
            --*this;
            return old;
        }

        bool operator==(const IncidentEdgeIterator& other) const {
            return edge_ == other.edge_;
        }
        bool operator!=(const IncidentEdgeIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class DirectedGraph;
        template <bool> friend class IncidentEdgeIterator;

        IncidentEdgeIterator(Trailer* edge, Leader* vertex, const DirectedGraph* owner)
            : edge_(edge), vertex_(vertex), owner_(owner) {}

        Trailer* requireEdge() const {
            if (edge_ == nullptr) {
                throw InvalidIteratorException("Итератор инцидентных дуг указывает на end()");
            }
            return edge_;
        }

        Trailer* edge_ = nullptr;                 ///< текущая дуга, nullptr — это end()
        Leader* vertex_ = nullptr;                ///< вершина, чьи дуги перебираем
        const DirectedGraph* owner_ = nullptr;
    };

    // ---------- итератор по смежным вершинам ----------

    /**
     * @brief Двунаправленный итератор по вершинам, смежным с данной.
     * @details Смежные с v — концы исходящих из v дуг (v → u), в порядке добавления дуг.
     */
    template <bool IsConst>
    class AdjacentVertexIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using reference         = std::conditional_t<IsConst, const T&, T&>;
        using pointer           = std::conditional_t<IsConst, const T*, T*>;

        AdjacentVertexIterator() = default;

        /** @brief Обычный итератор можно превратить в константный (наоборот нельзя). */
        template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        AdjacentVertexIterator(const AdjacentVertexIterator<OtherConst>& other)
            : edge_(other.edge_), vertex_(other.vertex_) {}

        /** @brief Значение смежной вершины. @throws InvalidIteratorException для end() */
        reference operator*() const {
            return requireEdge()->to->value;
        }
        pointer operator->() const {
            return &requireEdge()->to->value;
        }

        /** @brief Следующая смежная вершина. */
        AdjacentVertexIterator& operator++() {
            edge_ = requireEdge()->next;
            return *this;
        }
        AdjacentVertexIterator operator++(int) {
            AdjacentVertexIterator old = *this;
            ++*this;
            return old;
        }

        /** @brief Предыдущая смежная вершина; --end() даёт последнюю. */
        AdjacentVertexIterator& operator--() {
            edge_ = (edge_ == nullptr) ? vertex_->trailTail : edge_->prev;
            return *this;
        }
        AdjacentVertexIterator operator--(int) {
            AdjacentVertexIterator old = *this;
            --*this;
            return old;
        }

        bool operator==(const AdjacentVertexIterator& other) const {
            return edge_ == other.edge_;
        }
        bool operator!=(const AdjacentVertexIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class DirectedGraph;
        template <bool> friend class AdjacentVertexIterator;

        AdjacentVertexIterator(Trailer* edge, Leader* vertex) : edge_(edge), vertex_(vertex) {}

        Trailer* requireEdge() const {
            if (edge_ == nullptr) {
                throw InvalidIteratorException("Итератор смежных вершин указывает на end()");
            }
            return edge_;
        }

        Trailer* edge_ = nullptr;     ///< дуга vertex_ → смежная вершина, nullptr — это end()
        Leader* vertex_ = nullptr;    ///< вершина, чьих соседей перебираем
    };

    // ---------- однонаправленный итератор по смежным вершинам ----------

    /**
     * @brief Однонаправленный итератор по смежным вершинам (доп. требование варианта 2.1.11).
     * @details То же, что AdjacentVertexIterator, но только вперёд (++), без --.
     *          Так обходят список ведомых в исходной структуре Вирта, где он односвязный.
     */
    template <bool IsConst>
    class AdjacentForwardIterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using reference         = std::conditional_t<IsConst, const T&, T&>;
        using pointer           = std::conditional_t<IsConst, const T*, T*>;

        AdjacentForwardIterator() = default;

        /** @brief Обычный итератор можно превратить в константный (наоборот нельзя). */
        template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        AdjacentForwardIterator(const AdjacentForwardIterator<OtherConst>& other) : edge_(other.edge_) {}

        /** @brief Значение смежной вершины. @throws InvalidIteratorException для end() */
        reference operator*() const {
            return requireEdge()->to->value;
        }
        pointer operator->() const {
            return &requireEdge()->to->value;
        }

        /** @brief Следующая смежная вершина. */
        AdjacentForwardIterator& operator++() {
            edge_ = requireEdge()->next;
            return *this;
        }
        AdjacentForwardIterator operator++(int) {
            AdjacentForwardIterator old = *this;
            ++*this;
            return old;
        }

        bool operator==(const AdjacentForwardIterator& other) const {
            return edge_ == other.edge_;
        }
        bool operator!=(const AdjacentForwardIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class DirectedGraph;
        template <bool> friend class AdjacentForwardIterator;

        explicit AdjacentForwardIterator(Trailer* edge) : edge_(edge) {}

        Trailer* requireEdge() const {
            if (edge_ == nullptr) {
                throw InvalidIteratorException("Итератор смежных вершин указывает на end()");
            }
            return edge_;
        }

        Trailer* edge_ = nullptr;     ///< дуга к смежной вершине, nullptr — это end()
    };

    using vertex_iterator              = VertexIterator<false>;
    using const_vertex_iterator         = VertexIterator<true>;
    using reverse_vertex_iterator       = std::reverse_iterator<vertex_iterator>;
    using const_reverse_vertex_iterator = std::reverse_iterator<const_vertex_iterator>;

    using edge_iterator               = EdgeIterator<false>;
    using const_edge_iterator         = EdgeIterator<true>;
    using reverse_edge_iterator       = std::reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = std::reverse_iterator<const_edge_iterator>;

    using incident_edge_iterator               = IncidentEdgeIterator<false>;
    using const_incident_edge_iterator         = IncidentEdgeIterator<true>;
    using reverse_incident_edge_iterator       = std::reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = std::reverse_iterator<const_incident_edge_iterator>;

    using adjacent_vertex_iterator               = AdjacentVertexIterator<false>;
    using const_adjacent_vertex_iterator         = AdjacentVertexIterator<true>;
    using reverse_adjacent_vertex_iterator       = std::reverse_iterator<adjacent_vertex_iterator>;
    using const_reverse_adjacent_vertex_iterator = std::reverse_iterator<const_adjacent_vertex_iterator>;

    using adjacent_forward_iterator       = AdjacentForwardIterator<false>;
    using const_adjacent_forward_iterator = AdjacentForwardIterator<true>;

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
    /**
     * @brief Удаляет вершину по итератору.
     * @return итератор на следующую вершину
     * @throws InvalidIteratorException для end() или итератора другого графа
     */
    vertex_iterator erase(const_vertex_iterator position);
    /**
     * @brief Удаляет дугу по итератору.
     * @return итератор на следующую дугу
     * @throws InvalidIteratorException для end() или итератора другого графа
     */
    edge_iterator erase(const_edge_iterator position);

    // ---------- итераторы по вершинам ----------

    vertex_iterator begin();
    vertex_iterator end();
    const_vertex_iterator begin() const;
    const_vertex_iterator end() const;
    const_vertex_iterator cbegin() const;
    const_vertex_iterator cend() const;
    reverse_vertex_iterator rbegin();
    reverse_vertex_iterator rend();
    const_reverse_vertex_iterator rbegin() const;
    const_reverse_vertex_iterator rend() const;
    const_reverse_vertex_iterator crbegin() const;
    const_reverse_vertex_iterator crend() const;

    // ---------- итераторы по дугам ----------

    edge_iterator edgesBegin();
    edge_iterator edgesEnd();
    const_edge_iterator edgesBegin() const;
    const_edge_iterator edgesEnd() const;
    const_edge_iterator cedgesBegin() const;
    const_edge_iterator cedgesEnd() const;
    reverse_edge_iterator redgesBegin();
    reverse_edge_iterator redgesEnd();
    const_reverse_edge_iterator redgesBegin() const;
    const_reverse_edge_iterator redgesEnd() const;
    const_reverse_edge_iterator credgesBegin() const;
    const_reverse_edge_iterator credgesEnd() const;

    // ---------- итераторы по дугам, инцидентным вершине (нет вершины → VertexNotFoundException) ----------

    incident_edge_iterator incidentBegin(const T& value);
    incident_edge_iterator incidentEnd(const T& value);
    const_incident_edge_iterator incidentBegin(const T& value) const;
    const_incident_edge_iterator incidentEnd(const T& value) const;
    const_incident_edge_iterator cincidentBegin(const T& value) const;
    const_incident_edge_iterator cincidentEnd(const T& value) const;
    reverse_incident_edge_iterator rincidentBegin(const T& value);
    reverse_incident_edge_iterator rincidentEnd(const T& value);
    const_reverse_incident_edge_iterator rincidentBegin(const T& value) const;
    const_reverse_incident_edge_iterator rincidentEnd(const T& value) const;
    const_reverse_incident_edge_iterator crincidentBegin(const T& value) const;
    const_reverse_incident_edge_iterator crincidentEnd(const T& value) const;

    // ---------- итераторы по смежным вершинам (нет вершины → VertexNotFoundException) ----------

    adjacent_vertex_iterator adjacentBegin(const T& value);
    adjacent_vertex_iterator adjacentEnd(const T& value);
    const_adjacent_vertex_iterator adjacentBegin(const T& value) const;
    const_adjacent_vertex_iterator adjacentEnd(const T& value) const;
    const_adjacent_vertex_iterator cadjacentBegin(const T& value) const;
    const_adjacent_vertex_iterator cadjacentEnd(const T& value) const;
    reverse_adjacent_vertex_iterator radjacentBegin(const T& value);
    reverse_adjacent_vertex_iterator radjacentEnd(const T& value);
    const_reverse_adjacent_vertex_iterator radjacentBegin(const T& value) const;
    const_reverse_adjacent_vertex_iterator radjacentEnd(const T& value) const;
    const_reverse_adjacent_vertex_iterator cradjacentBegin(const T& value) const;
    const_reverse_adjacent_vertex_iterator cradjacentEnd(const T& value) const;

    // ---------- однонаправленные итераторы по смежным вершинам ----------

    adjacent_forward_iterator adjacentForwardBegin(const T& value);
    adjacent_forward_iterator adjacentForwardEnd(const T& value);
    const_adjacent_forward_iterator adjacentForwardBegin(const T& value) const;
    const_adjacent_forward_iterator adjacentForwardEnd(const T& value) const;
    const_adjacent_forward_iterator cadjacentForwardBegin(const T& value) const;
    const_adjacent_forward_iterator cadjacentForwardEnd(const T& value) const;

private:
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

    /** @brief Первая дуга вершины leader или следующих за ней; nullptr, если дуг нет. */
    static Trailer* firstEdgeFrom(Leader* leader);
    /** @brief Последняя дуга вершины leader или предшествующих ей; nullptr, если дуг нет. */
    static Trailer* lastEdgeUpTo(Leader* leader);
    /** @brief Дуга, следующая за edge в общем порядке обхода; nullptr после последней. */
    static Trailer* nextEdge(Trailer* edge);
    /** @brief Дуга перед edge в общем порядке обхода; для nullptr (end) — последняя дуга графа. */
    Trailer* prevEdge(Trailer* edge) const;
    /** @brief Касается ли дуга вершины vertex (выходит из неё или входит в неё). */
    static bool touches(const Trailer* edge, const Leader* vertex);
    /** @brief Первая дуга, начиная с edge и дальше, которая касается vertex; иначе nullptr. */
    static Trailer* firstIncidentFrom(Trailer* edge, const Leader* vertex);
    /** @brief Последняя дуга, начиная с edge и назад, которая касается vertex; иначе nullptr. */
    Trailer* lastIncidentUpTo(Trailer* edge, const Leader* vertex) const;

    /** @brief Вершина с таким значением или nullptr. */
    Leader* findLeader(const T& value) const;
    /** @brief Вершина с таким значением. @throws VertexNotFoundException */
    Leader* requireLeader(const T& value) const;
    /** @brief Дуга from → to или nullptr. */
    Trailer* findTrailer(const Leader* from, const Leader* to) const;
    /** @brief Дуга между вершинами с такими значениями. @throws VertexNotFoundException, EdgeNotFoundException */
    Trailer* requireTrailer(const T& from, const T& to) const;
    /** @brief Проверяет, что итератор не end() и принадлежит этому графу. @throws InvalidIteratorException */
    void checkIterator(const void* node, const DirectedGraph* owner) const;
    /** @brief Удаляет вершину со всеми её дугами. */
    void removeLeader(Leader* leader);
    /** @brief Вынимает дугу из списка, обновляет счётчики и удаляет её. */
    void deleteTrailer(Trailer* trailer);
    /** @brief Удаляет все дуги, которые входят в вершину target. */
    void deleteIncomingTrailers(const Leader* target);
    /** @brief Вынимает вершину (без дуг) из списка и удаляет её. */
    void deleteLeader(Leader* leader);
};

// ---------- сравнение и вывод (через открытый интерфейс, без доступа к внутренностям) ----------

/** @brief Графы равны, если совпадают множества вершин и множества дуг (порядок добавления не важен). */
template <typename T>
bool operator==(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/** @brief Отрицание ==. */
template <typename T>
bool operator!=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/**
 * @brief Порядок «по размеру»: сначала по числу вершин, при равенстве — по числу дуг.
 * @details У графов нет естественного порядка, поэтому сравниваем их размеры.
 *          Остальные операторы выражены через <, как у стандартных контейнеров.
 */
template <typename T>
bool operator<(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/** @brief rhs < lhs. */
template <typename T>
bool operator>(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/** @brief Не больше: !(rhs < lhs). */
template <typename T>
bool operator<=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/** @brief Не меньше: !(lhs < rhs). */
template <typename T>
bool operator>=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs);

/**
 * @brief Вывод графа через итераторы и std::for_each.
 * @details Формат: «Вершины (3): A B C», перевод строки, «Дуги (2): A->B B->C».
 *          Нужен operator<< для T.
 */
template <typename T>
std::ostream& operator<<(std::ostream& out, const DirectedGraph<T>& graph);

#include "graph/DirectedGraph.tpp"
