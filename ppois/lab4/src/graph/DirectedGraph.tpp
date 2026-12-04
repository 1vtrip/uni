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
    Leader* leader = requireLeader(value);
    while (leader->trailHead != nullptr) {   // исходящие дуги
        deleteTrailer(leader->trailHead);
    }
    deleteIncomingTrailers(leader);          // входящие дуги
    deleteLeader(leader);
}

template <typename T>
void DirectedGraph<T>::removeEdge(const T& from, const T& to) {
    deleteTrailer(requireTrailer(from, to));
}

// ---------- закрытые помощники ----------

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
