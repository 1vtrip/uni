// Определения методов DirectedGraph. Подключается в конце DirectedGraph.h:
// у шаблона тела методов должны быть видны везде, где он используется.

// ---------- жизненный цикл ----------

template <typename T>
DirectedGraph<T>::DirectedGraph(std::initializer_list<T> vertices) {
    for (const T& value : vertices) {
        addVertex(value);
    }
}

template <typename T>
DirectedGraph<T>::DirectedGraph(const DirectedGraph& other) {
    try {
        for (Leader* leader = other.head_; leader != nullptr; leader = leader->next) {
            addVertex(leader->value);
        }
        for (Leader* leader = other.head_; leader != nullptr; leader = leader->next) {
            for (Trailer* edge = leader->trailHead; edge != nullptr; edge = edge->next) {
                addEdge(edge->from->value, edge->to->value);
            }
        }
    } catch (...) {
        clear();   // деструктор у недостроенного объекта не вызовется — чистим сами
        throw;
    }
}

template <typename T>
DirectedGraph<T>::DirectedGraph(DirectedGraph&& other) noexcept {
    swap(other);   // у нас пусто, у other — граф; после обмена наоборот
}

template <typename T>
DirectedGraph<T>::~DirectedGraph() {
    clear();
}

template <typename T>
DirectedGraph<T>& DirectedGraph<T>::operator=(DirectedGraph other) noexcept {
    swap(other);   // старое содержимое уходит в other и удалится его деструктором
    return *this;
}

template <typename T>
void DirectedGraph<T>::swap(DirectedGraph& other) noexcept {
    std::swap(head_, other.head_);
    std::swap(tail_, other.tail_);
    std::swap(vertexCount_, other.vertexCount_);
    std::swap(edgeCount_, other.edgeCount_);
}

// ---------- состояние ----------

template <typename T>
bool DirectedGraph<T>::empty() const noexcept {
    return vertexCount_ == 0;
}

template <typename T>
void DirectedGraph<T>::clear() noexcept {
    Leader* leader = head_;
    while (leader != nullptr) {
        Trailer* edge = leader->trailHead;
        while (edge != nullptr) {
            Trailer* nextEdge = edge->next;
            delete edge;
            edge = nextEdge;
        }
        Leader* nextLeader = leader->next;
        delete leader;
        leader = nextLeader;
    }
    head_ = tail_ = nullptr;
    vertexCount_ = edgeCount_ = 0;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::vertexCount() const noexcept {
    return vertexCount_;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::edgeCount() const noexcept {
    return edgeCount_;
}

// ---------- проверки и степени ----------

template <typename T>
bool DirectedGraph<T>::hasVertex(const T& value) const {
    return findLeader(value) != nullptr;
}

template <typename T>
bool DirectedGraph<T>::hasEdge(const T& from, const T& to) const {
    Leader* fromLeader = findLeader(from);
    Leader* toLeader = findLeader(to);
    if (fromLeader == nullptr || toLeader == nullptr) {
        return false;
    }
    return findTrailer(fromLeader, toLeader) != nullptr;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::inDegree(const T& value) const {
    return requireLeader(value)->inCount;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::outDegree(const T& value) const {
    return requireLeader(value)->outCount;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::degree(const T& value) const {
    Leader* leader = requireLeader(value);
    return leader->inCount + leader->outCount;
}

template <typename T>
typename DirectedGraph<T>::size_type DirectedGraph<T>::edgeDegree(const T& from, const T& to) const {
    Trailer* edge = requireTrailer(from, to);
    size_type otherAtFrom = edge->from->inCount + edge->from->outCount - 1;
    size_type otherAtTo = edge->to->inCount + edge->to->outCount - 1;
    return otherAtFrom + otherAtTo;
}

// ---------- изменение ----------

template <typename T>
void DirectedGraph<T>::addVertex(const T& value) {
    if (hasVertex(value)) {
        throw DuplicateVertexException("Вершина уже есть в графе");
    }
    Leader* leader = new Leader{value};
    leader->prev = tail_;
    if (tail_ != nullptr) {
        tail_->next = leader;
    } else {
        head_ = leader;   // граф был пуст
    }
    tail_ = leader;
    ++vertexCount_;
}

template <typename T>
void DirectedGraph<T>::addEdge(const T& from, const T& to) {
    Leader* fromLeader = requireLeader(from);
    Leader* toLeader = requireLeader(to);
    if (fromLeader == toLeader) {
        throw SelfLoopException("Петли запрещены");
    }
    if (findTrailer(fromLeader, toLeader) != nullptr) {
        throw DuplicateEdgeException("Дуга уже есть в графе");
    }
    Trailer* edge = new Trailer{fromLeader, toLeader};
    edge->prev = fromLeader->trailTail;
    if (fromLeader->trailTail != nullptr) {
        fromLeader->trailTail->next = edge;
    } else {
        fromLeader->trailHead = edge;   // у вершины ещё не было исходящих дуг
    }
    fromLeader->trailTail = edge;
    ++fromLeader->outCount;
    ++toLeader->inCount;
    ++edgeCount_;
}

template <typename T>
void DirectedGraph<T>::removeVertex(const T& value) {
    removeLeader(requireLeader(value));
}

template <typename T>
void DirectedGraph<T>::removeEdge(const T& from, const T& to) {
    deleteTrailer(requireTrailer(from, to));
}

template <typename T>
auto DirectedGraph<T>::erase(const_vertex_iterator position) -> vertex_iterator {
    checkIterator(position.node_, position.owner_);
    Leader* next = position.node_->next;
    removeLeader(position.node_);
    return vertex_iterator(next, this);
}

template <typename T>
auto DirectedGraph<T>::erase(const_edge_iterator position) -> edge_iterator {
    checkIterator(position.edge_, position.owner_);
    edge_iterator next(position.edge_, this);
    ++next;   // запоминаем следующую дугу до удаления текущей
    deleteTrailer(position.edge_);
    return next;
}

// ---------- итераторы по вершинам ----------
// Запись «auto f() -> Тип»: тип после стрелки уже ищется внутри класса, typename не нужен.

template <typename T>
auto DirectedGraph<T>::begin() -> vertex_iterator {
    return vertex_iterator(head_, this);
}

template <typename T>
auto DirectedGraph<T>::end() -> vertex_iterator {
    return vertex_iterator(nullptr, this);
}

template <typename T>
auto DirectedGraph<T>::begin() const -> const_vertex_iterator {
    return const_vertex_iterator(head_, this);
}

template <typename T>
auto DirectedGraph<T>::end() const -> const_vertex_iterator {
    return const_vertex_iterator(nullptr, this);
}

template <typename T>
auto DirectedGraph<T>::cbegin() const -> const_vertex_iterator {
    return begin();
}

template <typename T>
auto DirectedGraph<T>::cend() const -> const_vertex_iterator {
    return end();
}

template <typename T>
auto DirectedGraph<T>::rbegin() -> reverse_vertex_iterator {
    return reverse_vertex_iterator(end());
}

template <typename T>
auto DirectedGraph<T>::rend() -> reverse_vertex_iterator {
    return reverse_vertex_iterator(begin());
}

template <typename T>
auto DirectedGraph<T>::rbegin() const -> const_reverse_vertex_iterator {
    return const_reverse_vertex_iterator(end());
}

template <typename T>
auto DirectedGraph<T>::rend() const -> const_reverse_vertex_iterator {
    return const_reverse_vertex_iterator(begin());
}

template <typename T>
auto DirectedGraph<T>::crbegin() const -> const_reverse_vertex_iterator {
    return rbegin();
}

template <typename T>
auto DirectedGraph<T>::crend() const -> const_reverse_vertex_iterator {
    return rend();
}

// ---------- итераторы по дугам ----------

template <typename T>
auto DirectedGraph<T>::edgesBegin() -> edge_iterator {
    return edge_iterator(firstEdgeFrom(head_), this);
}

template <typename T>
auto DirectedGraph<T>::edgesEnd() -> edge_iterator {
    return edge_iterator(nullptr, this);
}

template <typename T>
auto DirectedGraph<T>::edgesBegin() const -> const_edge_iterator {
    return const_edge_iterator(firstEdgeFrom(head_), this);
}

template <typename T>
auto DirectedGraph<T>::edgesEnd() const -> const_edge_iterator {
    return const_edge_iterator(nullptr, this);
}

template <typename T>
auto DirectedGraph<T>::cedgesBegin() const -> const_edge_iterator {
    return edgesBegin();
}

template <typename T>
auto DirectedGraph<T>::cedgesEnd() const -> const_edge_iterator {
    return edgesEnd();
}

template <typename T>
auto DirectedGraph<T>::redgesBegin() -> reverse_edge_iterator {
    return reverse_edge_iterator(edgesEnd());
}

template <typename T>
auto DirectedGraph<T>::redgesEnd() -> reverse_edge_iterator {
    return reverse_edge_iterator(edgesBegin());
}

template <typename T>
auto DirectedGraph<T>::redgesBegin() const -> const_reverse_edge_iterator {
    return const_reverse_edge_iterator(edgesEnd());
}

template <typename T>
auto DirectedGraph<T>::redgesEnd() const -> const_reverse_edge_iterator {
    return const_reverse_edge_iterator(edgesBegin());
}

template <typename T>
auto DirectedGraph<T>::credgesBegin() const -> const_reverse_edge_iterator {
    return redgesBegin();
}

template <typename T>
auto DirectedGraph<T>::credgesEnd() const -> const_reverse_edge_iterator {
    return redgesEnd();
}

// ---------- итераторы по инцидентным дугам ----------

template <typename T>
auto DirectedGraph<T>::incidentBegin(const T& value) -> incident_edge_iterator {
    Leader* vertex = requireLeader(value);
    return incident_edge_iterator(firstIncidentFrom(firstEdgeFrom(head_), vertex), vertex, this);
}

template <typename T>
auto DirectedGraph<T>::incidentEnd(const T& value) -> incident_edge_iterator {
    return incident_edge_iterator(nullptr, requireLeader(value), this);
}

template <typename T>
auto DirectedGraph<T>::incidentBegin(const T& value) const -> const_incident_edge_iterator {
    Leader* vertex = requireLeader(value);
    return const_incident_edge_iterator(firstIncidentFrom(firstEdgeFrom(head_), vertex), vertex, this);
}

template <typename T>
auto DirectedGraph<T>::incidentEnd(const T& value) const -> const_incident_edge_iterator {
    return const_incident_edge_iterator(nullptr, requireLeader(value), this);
}

template <typename T>
auto DirectedGraph<T>::cincidentBegin(const T& value) const -> const_incident_edge_iterator {
    return incidentBegin(value);
}

template <typename T>
auto DirectedGraph<T>::cincidentEnd(const T& value) const -> const_incident_edge_iterator {
    return incidentEnd(value);
}

template <typename T>
auto DirectedGraph<T>::rincidentBegin(const T& value) -> reverse_incident_edge_iterator {
    return reverse_incident_edge_iterator(incidentEnd(value));
}

template <typename T>
auto DirectedGraph<T>::rincidentEnd(const T& value) -> reverse_incident_edge_iterator {
    return reverse_incident_edge_iterator(incidentBegin(value));
}

template <typename T>
auto DirectedGraph<T>::rincidentBegin(const T& value) const -> const_reverse_incident_edge_iterator {
    return const_reverse_incident_edge_iterator(incidentEnd(value));
}

template <typename T>
auto DirectedGraph<T>::rincidentEnd(const T& value) const -> const_reverse_incident_edge_iterator {
    return const_reverse_incident_edge_iterator(incidentBegin(value));
}

template <typename T>
auto DirectedGraph<T>::crincidentBegin(const T& value) const -> const_reverse_incident_edge_iterator {
    return rincidentBegin(value);
}

template <typename T>
auto DirectedGraph<T>::crincidentEnd(const T& value) const -> const_reverse_incident_edge_iterator {
    return rincidentEnd(value);
}

// ---------- итераторы по смежным вершинам ----------

template <typename T>
auto DirectedGraph<T>::adjacentBegin(const T& value) -> adjacent_vertex_iterator {
    Leader* vertex = requireLeader(value);
    return adjacent_vertex_iterator(vertex->trailHead, vertex);
}

template <typename T>
auto DirectedGraph<T>::adjacentEnd(const T& value) -> adjacent_vertex_iterator {
    return adjacent_vertex_iterator(nullptr, requireLeader(value));
}

template <typename T>
auto DirectedGraph<T>::adjacentBegin(const T& value) const -> const_adjacent_vertex_iterator {
    Leader* vertex = requireLeader(value);
    return const_adjacent_vertex_iterator(vertex->trailHead, vertex);
}

template <typename T>
auto DirectedGraph<T>::adjacentEnd(const T& value) const -> const_adjacent_vertex_iterator {
    return const_adjacent_vertex_iterator(nullptr, requireLeader(value));
}

template <typename T>
auto DirectedGraph<T>::cadjacentBegin(const T& value) const -> const_adjacent_vertex_iterator {
    return adjacentBegin(value);
}

template <typename T>
auto DirectedGraph<T>::cadjacentEnd(const T& value) const -> const_adjacent_vertex_iterator {
    return adjacentEnd(value);
}

template <typename T>
auto DirectedGraph<T>::radjacentBegin(const T& value) -> reverse_adjacent_vertex_iterator {
    return reverse_adjacent_vertex_iterator(adjacentEnd(value));
}

template <typename T>
auto DirectedGraph<T>::radjacentEnd(const T& value) -> reverse_adjacent_vertex_iterator {
    return reverse_adjacent_vertex_iterator(adjacentBegin(value));
}

template <typename T>
auto DirectedGraph<T>::radjacentBegin(const T& value) const -> const_reverse_adjacent_vertex_iterator {
    return const_reverse_adjacent_vertex_iterator(adjacentEnd(value));
}

template <typename T>
auto DirectedGraph<T>::radjacentEnd(const T& value) const -> const_reverse_adjacent_vertex_iterator {
    return const_reverse_adjacent_vertex_iterator(adjacentBegin(value));
}

template <typename T>
auto DirectedGraph<T>::cradjacentBegin(const T& value) const -> const_reverse_adjacent_vertex_iterator {
    return radjacentBegin(value);
}

template <typename T>
auto DirectedGraph<T>::cradjacentEnd(const T& value) const -> const_reverse_adjacent_vertex_iterator {
    return radjacentEnd(value);
}

// ---------- однонаправленные итераторы по смежным вершинам ----------

template <typename T>
auto DirectedGraph<T>::adjacentForwardBegin(const T& value) -> adjacent_forward_iterator {
    return adjacent_forward_iterator(requireLeader(value)->trailHead);
}

template <typename T>
auto DirectedGraph<T>::adjacentForwardEnd(const T& value) -> adjacent_forward_iterator {
    requireLeader(value);   // только проверка, что вершина есть
    return adjacent_forward_iterator(nullptr);
}

template <typename T>
auto DirectedGraph<T>::adjacentForwardBegin(const T& value) const -> const_adjacent_forward_iterator {
    return const_adjacent_forward_iterator(requireLeader(value)->trailHead);
}

template <typename T>
auto DirectedGraph<T>::adjacentForwardEnd(const T& value) const -> const_adjacent_forward_iterator {
    requireLeader(value);
    return const_adjacent_forward_iterator(nullptr);
}

template <typename T>
auto DirectedGraph<T>::cadjacentForwardBegin(const T& value) const -> const_adjacent_forward_iterator {
    return adjacentForwardBegin(value);
}

template <typename T>
auto DirectedGraph<T>::cadjacentForwardEnd(const T& value) const -> const_adjacent_forward_iterator {
    return adjacentForwardEnd(value);
}

// ---------- закрытые помощники ----------

template <typename T>
auto DirectedGraph<T>::nextEdge(Trailer* edge) -> Trailer* {
    return (edge->next != nullptr) ? edge->next : firstEdgeFrom(edge->from->next);
}

template <typename T>
auto DirectedGraph<T>::prevEdge(Trailer* edge) const -> Trailer* {
    if (edge == nullptr) {
        return lastEdgeUpTo(tail_);   // шаг назад от end()
    }
    return (edge->prev != nullptr) ? edge->prev : lastEdgeUpTo(edge->from->prev);
}

template <typename T>
bool DirectedGraph<T>::touches(const Trailer* edge, const Leader* vertex) {
    return edge->from == vertex || edge->to == vertex;
}

template <typename T>
auto DirectedGraph<T>::firstIncidentFrom(Trailer* edge, const Leader* vertex) -> Trailer* {
    while (edge != nullptr && !touches(edge, vertex)) {
        edge = nextEdge(edge);
    }
    return edge;
}

template <typename T>
auto DirectedGraph<T>::lastIncidentUpTo(Trailer* edge, const Leader* vertex) const -> Trailer* {
    while (edge != nullptr && !touches(edge, vertex)) {
        edge = prevEdge(edge);
    }
    return edge;
}

template <typename T>
auto DirectedGraph<T>::firstEdgeFrom(Leader* leader) -> Trailer* {
    while (leader != nullptr && leader->trailHead == nullptr) {
        leader = leader->next;   // пропускаем вершины без исходящих дуг
    }
    return (leader != nullptr) ? leader->trailHead : nullptr;
}

template <typename T>
auto DirectedGraph<T>::lastEdgeUpTo(Leader* leader) -> Trailer* {
    while (leader != nullptr && leader->trailTail == nullptr) {
        leader = leader->prev;
    }
    return (leader != nullptr) ? leader->trailTail : nullptr;
}

template <typename T>
void DirectedGraph<T>::checkIterator(const void* node, const DirectedGraph* owner) const {
    if (node == nullptr) {
        throw InvalidIteratorException("Нельзя удалить элемент по итератору end()");
    }
    if (owner != this) {
        throw InvalidIteratorException("Итератор относится к другому графу");
    }
}

template <typename T>
void DirectedGraph<T>::removeLeader(Leader* leader) {
    while (leader->trailHead != nullptr) {   // исходящие дуги
        deleteTrailer(leader->trailHead);
    }
    deleteIncomingTrailers(leader);          // входящие дуги
    deleteLeader(leader);
}

template <typename T>
typename DirectedGraph<T>::Leader* DirectedGraph<T>::findLeader(const T& value) const {
    for (Leader* leader = head_; leader != nullptr; leader = leader->next) {
        if (leader->value == value) {
            return leader;
        }
    }
    return nullptr;
}

template <typename T>
typename DirectedGraph<T>::Leader* DirectedGraph<T>::requireLeader(const T& value) const {
    Leader* leader = findLeader(value);
    if (leader == nullptr) {
        throw VertexNotFoundException("Вершины нет в графе");
    }
    return leader;
}

template <typename T>
typename DirectedGraph<T>::Trailer* DirectedGraph<T>::findTrailer(const Leader* from,
                                                                  const Leader* to) const {
    for (Trailer* edge = from->trailHead; edge != nullptr; edge = edge->next) {
        if (edge->to == to) {
            return edge;
        }
    }
    return nullptr;
}

template <typename T>
typename DirectedGraph<T>::Trailer* DirectedGraph<T>::requireTrailer(const T& from, const T& to) const {
    Trailer* edge = findTrailer(requireLeader(from), requireLeader(to));
    if (edge == nullptr) {
        throw EdgeNotFoundException("Дуги нет в графе");
    }
    return edge;
}

template <typename T>
void DirectedGraph<T>::deleteTrailer(Trailer* trailer) {
    Leader* owner = trailer->from;
    if (trailer->prev != nullptr) {
        trailer->prev->next = trailer->next;
    } else {
        owner->trailHead = trailer->next;
    }
    if (trailer->next != nullptr) {
        trailer->next->prev = trailer->prev;
    } else {
        owner->trailTail = trailer->prev;
    }
    --owner->outCount;
    --trailer->to->inCount;
    --edgeCount_;
    delete trailer;
}

template <typename T>
void DirectedGraph<T>::deleteIncomingTrailers(const Leader* target) {
    for (Leader* leader = head_; leader != nullptr; leader = leader->next) {
        Trailer* edge = findTrailer(leader, target);
        if (edge != nullptr) {
            deleteTrailer(edge);   // кратных дуг нет, поэтому у вершины максимум одна дуга в target
        }
    }
}

template <typename T>
void DirectedGraph<T>::deleteLeader(Leader* leader) {
    if (leader->prev != nullptr) {
        leader->prev->next = leader->next;
    } else {
        head_ = leader->next;
    }
    if (leader->next != nullptr) {
        leader->next->prev = leader->prev;
    } else {
        tail_ = leader->prev;
    }
    --vertexCount_;
    delete leader;
}

// ---------- сравнение и вывод ----------

template <typename T>
bool operator==(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    if (lhs.vertexCount() != rhs.vertexCount() || lhs.edgeCount() != rhs.edgeCount()) {
        return false;
    }
    // Размеры равны и значения уникальны: достаточно, чтобы всё из lhs нашлось в rhs.
    bool sameVertices = std::all_of(lhs.begin(), lhs.end(),
                                    [&rhs](const T& vertex) { return rhs.hasVertex(vertex); });
    bool sameEdges = std::all_of(lhs.edgesBegin(), lhs.edgesEnd(),
                                 [&rhs](const typename DirectedGraph<T>::edge_type& edge) {
                                     return rhs.hasEdge(edge.first, edge.second);
                                 });
    return sameVertices && sameEdges;
}

template <typename T>
bool operator!=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    return !(lhs == rhs);
}

template <typename T>
bool operator<(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    if (lhs.vertexCount() != rhs.vertexCount()) {
        return lhs.vertexCount() < rhs.vertexCount();
    }
    return lhs.edgeCount() < rhs.edgeCount();
}

template <typename T>
bool operator>(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    return rhs < lhs;
}

template <typename T>
bool operator<=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    return !(rhs < lhs);
}

template <typename T>
bool operator>=(const DirectedGraph<T>& lhs, const DirectedGraph<T>& rhs) {
    return !(lhs < rhs);
}

template <typename T>
std::ostream& operator<<(std::ostream& out, const DirectedGraph<T>& graph) {
    out << "Вершины (" << graph.vertexCount() << "):";
    std::for_each(graph.begin(), graph.end(), [&out](const T& vertex) { out << ' ' << vertex; });

    out << "\nДуги (" << graph.edgeCount() << "):";
    std::for_each(graph.edgesBegin(), graph.edgesEnd(),
                  [&out](const typename DirectedGraph<T>::edge_type& edge) {
                      out << ' ' << edge.first << "->" << edge.second;
                  });
    return out;
}
