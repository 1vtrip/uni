#include <algorithm>
#include <iterator>
#include <type_traits>
#include <vector>

#include "GraphFixture.h"

// ---------- вершины ----------

TEST_F(GraphTest, VertexIterationForwardAndBackward) {
    EXPECT_EQ(joinValues(graph.begin(), graph.end()), "ABCDE");
    EXPECT_EQ(joinValues(graph.rbegin(), graph.rend()), "EDCBA");
    EXPECT_EQ(joinValues(graph.cbegin(), graph.cend()), "ABCDE");
    EXPECT_EQ(joinValues(graph.crbegin(), graph.crend()), "EDCBA");
}

TEST_F(GraphTest, VertexIterationOnConstGraph) {
    const StringGraph& constGraph = graph;
    EXPECT_EQ(joinValues(constGraph.begin(), constGraph.end()), "ABCDE");
    EXPECT_EQ(joinValues(constGraph.rbegin(), constGraph.rend()), "EDCBA");
}

TEST_F(GraphTest, RangeFor) {
    std::string names;
    for (const std::string& name : graph) {
        names += name;
    }
    EXPECT_EQ(names, "ABCDE");
}

TEST_F(GraphTest, VertexIteratorIncrementAndDecrement) {
    StringGraph::vertex_iterator it = graph.end();
    --it;
    EXPECT_EQ(*it, "E");
    StringGraph::vertex_iterator old = it--;
    EXPECT_EQ(*old, "E");
    EXPECT_EQ(*it, "D");
    old = it++;
    EXPECT_EQ(*old, "D");
    EXPECT_EQ(*it, "E");
    EXPECT_EQ(it->size(), 1u);
}

TEST_F(GraphTest, VertexIteratorWritesValueAndConvertsToConst) {
    StringGraph::vertex_iterator it = graph.begin();
    *it = "A";                                           // обычный итератор даёт T&
    StringGraph::const_vertex_iterator constIt = it;     // обычный → константный
    EXPECT_EQ(*constIt, "A");
    EXPECT_EQ(constIt->size(), 1u);
    EXPECT_TRUE((std::is_same_v<StringGraph::const_vertex_iterator::reference, const std::string&>));
}

TEST_F(GraphTest, StlAlgorithmsOnVertices) {
    EXPECT_EQ(std::distance(graph.begin(), graph.end()), 5);
    EXPECT_EQ(*std::find(graph.begin(), graph.end(), "C"), "C");
    EXPECT_EQ(std::count_if(graph.begin(), graph.end(), [](const std::string& name) { return name < "C"; }), 2);
    std::vector<std::string> copy(graph.begin(), graph.end());
    EXPECT_EQ(copy.size(), 5u);
}

// ---------- дуги ----------

TEST_F(GraphTest, EdgeIterationForwardAndBackward) {
    EXPECT_EQ(joinEdges(graph.edgesBegin(), graph.edgesEnd()), "AB AC BC CD DA EB");
    EXPECT_EQ(joinEdges(graph.redgesBegin(), graph.redgesEnd()), "EB DA CD BC AC AB");
    EXPECT_EQ(joinEdges(graph.cedgesBegin(), graph.cedgesEnd()), "AB AC BC CD DA EB");
    EXPECT_EQ(joinEdges(graph.credgesBegin(), graph.credgesEnd()), "EB DA CD BC AC AB");
}

TEST_F(GraphTest, EdgeIterationSkipsVerticesWithoutEdges) {
    StringGraph sparse{"A", "B", "C", "D"};
    sparse.addEdge("B", "D");                          // у A и C исходящих дуг нет
    sparse.addEdge("D", "B");
    EXPECT_EQ(joinEdges(sparse.edgesBegin(), sparse.edgesEnd()), "BD DB");
    EXPECT_EQ(joinEdges(sparse.redgesBegin(), sparse.redgesEnd()), "DB BD");
}

TEST_F(GraphTest, EdgeIterationOnConstGraph) {
    const StringGraph& constGraph = graph;
    EXPECT_EQ(joinEdges(constGraph.edgesBegin(), constGraph.edgesEnd()), "AB AC BC CD DA EB");
    EXPECT_EQ(joinEdges(constGraph.redgesBegin(), constGraph.redgesEnd()), "EB DA CD BC AC AB");
}

TEST_F(GraphTest, EdgeIteratorIncrementAndDecrement) {
    StringGraph::edge_iterator it = graph.edgesEnd();
    --it;
    EXPECT_EQ((*it).first, "E");
    StringGraph::edge_iterator old = it--;
    EXPECT_EQ((*old).first, "E");
    EXPECT_EQ((*it).first, "D");
    old = it++;
    EXPECT_EQ((*old).first, "D");
    StringGraph::const_edge_iterator constIt = graph.edgesBegin();   // обычный → константный
    EXPECT_EQ((*constIt).second, "B");
}

TEST_F(GraphTest, ForEachOverEdges) {
    int fromA = 0;
    std::for_each(graph.edgesBegin(), graph.edgesEnd(), [&fromA](const StringGraph::edge_type& edge) {
        if (edge.first == "A") {
            ++fromA;
        }
    });
    EXPECT_EQ(fromA, 2);
    EXPECT_EQ(std::distance(graph.edgesBegin(), graph.edgesEnd()), 6);
}

// ---------- инцидентные дуги ----------

TEST_F(GraphTest, IncidentEdgesContainOutgoingAndIncoming) {
    EXPECT_EQ(joinEdges(graph.incidentBegin("A"), graph.incidentEnd("A")), "AB AC DA");
    EXPECT_EQ(joinEdges(graph.incidentBegin("B"), graph.incidentEnd("B")), "AB BC EB");
}

TEST_F(GraphTest, IncidentEdgesAllVariants) {
    const StringGraph& constGraph = graph;
    EXPECT_EQ(joinEdges(graph.rincidentBegin("A"), graph.rincidentEnd("A")), "DA AC AB");
    EXPECT_EQ(joinEdges(constGraph.incidentBegin("C"), constGraph.incidentEnd("C")), "AC BC CD");
    EXPECT_EQ(joinEdges(constGraph.rincidentBegin("C"), constGraph.rincidentEnd("C")), "CD BC AC");
    EXPECT_EQ(joinEdges(graph.cincidentBegin("D"), graph.cincidentEnd("D")), "CD DA");
    EXPECT_EQ(joinEdges(graph.crincidentBegin("D"), graph.crincidentEnd("D")), "DA CD");
}

TEST_F(GraphTest, IncidentIteratorIncrementAndDecrement) {
    StringGraph::incident_edge_iterator it = graph.incidentEnd("A");
    --it;
    EXPECT_EQ((*it).first, "D");
    StringGraph::incident_edge_iterator old = it--;
    EXPECT_EQ((*old).first, "D");
    EXPECT_EQ((*it).second, "C");
    old = it++;
    EXPECT_EQ((*old).second, "C");
    StringGraph::const_incident_edge_iterator constIt = graph.incidentBegin("A");
    EXPECT_EQ((*constIt).second, "B");
}

TEST_F(GraphTest, IncidentOfIsolatedVertexIsEmpty) {
    graph.addVertex("F");
    EXPECT_TRUE(graph.incidentBegin("F") == graph.incidentEnd("F"));
    EXPECT_TRUE(graph.rincidentBegin("F") == graph.rincidentEnd("F"));
}

// ---------- смежные вершины ----------

TEST_F(GraphTest, AdjacentVerticesAreEndsOfOutgoingEdges) {
    EXPECT_EQ(joinValues(graph.adjacentBegin("A"), graph.adjacentEnd("A")), "BC");
    EXPECT_EQ(joinValues(graph.adjacentBegin("B"), graph.adjacentEnd("B")), "C");
}

TEST_F(GraphTest, AdjacentVerticesAllVariants) {
    const StringGraph& constGraph = graph;
    EXPECT_EQ(joinValues(graph.radjacentBegin("A"), graph.radjacentEnd("A")), "CB");
    EXPECT_EQ(joinValues(constGraph.adjacentBegin("A"), constGraph.adjacentEnd("A")), "BC");
    EXPECT_EQ(joinValues(constGraph.radjacentBegin("A"), constGraph.radjacentEnd("A")), "CB");
    EXPECT_EQ(joinValues(graph.cadjacentBegin("A"), graph.cadjacentEnd("A")), "BC");
    EXPECT_EQ(joinValues(graph.cradjacentBegin("A"), graph.cradjacentEnd("A")), "CB");
}

TEST_F(GraphTest, AdjacentIteratorIncrementAndDecrement) {
    StringGraph::adjacent_vertex_iterator it = graph.adjacentEnd("A");
    it--;
    EXPECT_EQ(*it, "C");
    StringGraph::adjacent_vertex_iterator old = it--;
    EXPECT_EQ(*old, "C");
    EXPECT_EQ(*it, "B");
    old = it++;
    EXPECT_EQ(*old, "B");
    EXPECT_EQ(it->size(), 1u);
    StringGraph::const_adjacent_vertex_iterator constIt = graph.adjacentBegin("A");
    EXPECT_EQ(*constIt, "B");
    EXPECT_EQ(constIt->size(), 1u);
}

// ---------- однонаправленный итератор ----------

TEST_F(GraphTest, AdjacentForwardIterator) {
    const StringGraph& constGraph = graph;
    EXPECT_EQ(joinValues(graph.adjacentForwardBegin("A"), graph.adjacentForwardEnd("A")), "BC");
    EXPECT_EQ(joinValues(constGraph.adjacentForwardBegin("A"), constGraph.adjacentForwardEnd("A")), "BC");
    EXPECT_EQ(joinValues(graph.cadjacentForwardBegin("A"), graph.cadjacentForwardEnd("A")), "BC");
    EXPECT_EQ(std::distance(graph.adjacentForwardBegin("A"), graph.adjacentForwardEnd("A")), 2);
}

TEST_F(GraphTest, AdjacentForwardIteratorIsForwardOnly) {
    using Category = std::iterator_traits<StringGraph::adjacent_forward_iterator>::iterator_category;
    EXPECT_TRUE((std::is_same_v<Category, std::forward_iterator_tag>));
    StringGraph::adjacent_forward_iterator it = graph.adjacentForwardBegin("A");
    StringGraph::adjacent_forward_iterator old = it++;
    EXPECT_EQ(*old, "B");
    EXPECT_EQ(*it, "C");
    EXPECT_EQ(it->size(), 1u);
    StringGraph::const_adjacent_forward_iterator constIt = it;
    EXPECT_EQ(*constIt, "C");
    EXPECT_EQ(constIt->size(), 1u);
}

TEST_F(GraphTest, IteratorsForMissingVertexThrow) {
    EXPECT_THROW(graph.incidentBegin("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.adjacentBegin("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.adjacentForwardBegin("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.adjacentForwardEnd("Z"), VertexNotFoundException);
    const StringGraph& constGraph = graph;
    EXPECT_THROW(constGraph.adjacentForwardEnd("Z"), VertexNotFoundException);
}

// ---------- end() и ошибки ----------

TEST_F(GraphTest, DereferenceEndThrows) {
    EXPECT_THROW(*graph.end(), InvalidIteratorException);
    EXPECT_THROW(*graph.edgesEnd(), InvalidIteratorException);
    EXPECT_THROW(*graph.incidentEnd("A"), InvalidIteratorException);
    EXPECT_THROW(*graph.adjacentEnd("A"), InvalidIteratorException);
    EXPECT_THROW(*graph.adjacentForwardEnd("A"), InvalidIteratorException);
}

TEST_F(GraphTest, IncrementEndThrows) {
    StringGraph::vertex_iterator vertexEnd = graph.end();
    StringGraph::edge_iterator edgeEnd = graph.edgesEnd();
    EXPECT_THROW(++vertexEnd, InvalidIteratorException);
    EXPECT_THROW(++edgeEnd, InvalidIteratorException);
}

// ---------- удаление по итератору ----------

TEST_F(GraphTest, EraseVertexByIterator) {
    StringGraph::const_vertex_iterator position = std::find(graph.cbegin(), graph.cend(), "C");
    StringGraph::vertex_iterator next = graph.erase(position);
    EXPECT_EQ(*next, "D");
    EXPECT_FALSE(graph.hasVertex("C"));
    EXPECT_EQ(graph.edgeCount(), 3u);
}

TEST_F(GraphTest, EraseEdgeByIterator) {
    StringGraph::edge_iterator next = graph.erase(graph.cedgesBegin());   // A->B
    EXPECT_EQ((*next).second, "C");                                       // следующая A->C
    EXPECT_FALSE(graph.hasEdge("A", "B"));
    EXPECT_EQ(graph.edgeCount(), 5u);
}

TEST_F(GraphTest, EraseLastEdgeReturnsEnd) {
    StringGraph::edge_iterator last = graph.edgesEnd();
    --last;
    EXPECT_TRUE(graph.erase(last) == graph.edgesEnd());
}

TEST_F(GraphTest, EraseInvalidIteratorThrows) {
    StringGraph other{"A"};
    EXPECT_THROW(graph.erase(graph.cend()), InvalidIteratorException);
    EXPECT_THROW(graph.erase(graph.cedgesEnd()), InvalidIteratorException);
    EXPECT_THROW(graph.erase(other.cbegin()), InvalidIteratorException);
}
