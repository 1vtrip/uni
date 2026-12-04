#include <sstream>
#include <utility>

#include "GraphFixture.h"

// ---------- копирование и перемещение ----------

TEST_F(GraphTest, CopyIsIndependent) {
    StringGraph copy = graph;
    EXPECT_TRUE(copy == graph);
    copy.removeVertex("A");
    EXPECT_TRUE(graph.hasVertex("A"));
    EXPECT_EQ(graph.edgeCount(), 6u);
    EXPECT_EQ(joinEdges(graph.edgesBegin(), graph.edgesEnd()), "AB AC BC CD DA EB");
}

TEST_F(GraphTest, CopyKeepsOrder) {
    StringGraph copy(graph);
    EXPECT_EQ(joinValues(copy.begin(), copy.end()), "ABCDE");
    EXPECT_EQ(joinEdges(copy.edgesBegin(), copy.edgesEnd()), "AB AC BC CD DA EB");
}

TEST_F(GraphTest, MoveLeavesSourceEmpty) {
    StringGraph moved = std::move(graph);
    EXPECT_EQ(moved.vertexCount(), 5u);
    EXPECT_EQ(moved.edgeCount(), 6u);
    EXPECT_TRUE(graph.empty());            // после перемещения исходный граф пуст
}

TEST_F(GraphTest, CopyAssignment) {
    StringGraph target{"X", "Y"};
    target = graph;
    EXPECT_TRUE(target == graph);
    target.addVertex("F");
    EXPECT_FALSE(graph.hasVertex("F"));
}

TEST_F(GraphTest, MoveAssignment) {
    StringGraph target{"X"};
    target = std::move(graph);
    EXPECT_EQ(target.edgeCount(), 6u);
    EXPECT_FALSE(target.hasVertex("X"));
}

TEST_F(GraphTest, SelfAssignment) {
    StringGraph& sameGraph = graph;
    graph = sameGraph;
    EXPECT_EQ(graph.vertexCount(), 5u);
    EXPECT_EQ(graph.edgeCount(), 6u);
}

TEST_F(GraphTest, Swap) {
    StringGraph other{"X"};
    graph.swap(other);
    EXPECT_EQ(graph.vertexCount(), 1u);
    EXPECT_EQ(other.vertexCount(), 5u);
}

// ---------- сравнение ----------

TEST_F(GraphTest, EqualRegardlessOfInsertionOrder) {
    StringGraph other{"E", "D", "C", "B", "A"};
    other.addEdge("E", "B");
    other.addEdge("D", "A");
    other.addEdge("C", "D");
    other.addEdge("B", "C");
    other.addEdge("A", "C");
    other.addEdge("A", "B");
    EXPECT_TRUE(graph == other);
    EXPECT_FALSE(graph != other);
}

TEST_F(GraphTest, DifferentEdgesAreNotEqual) {
    StringGraph other = graph;
    other.removeEdge("A", "B");
    other.addEdge("B", "A");               // размеры те же, дуги разные
    EXPECT_FALSE(graph == other);
    EXPECT_TRUE(graph != other);
}

TEST_F(GraphTest, DifferentVerticesAreNotEqual) {
    StringGraph first{"A", "B"};
    StringGraph second{"A", "C"};
    EXPECT_TRUE(first != second);
    StringGraph bigger{"A", "B", "C"};
    EXPECT_TRUE(first != bigger);
}

TEST_F(GraphTest, OrderByVertexCountThenEdgeCount) {
    StringGraph fewerVertices{"A", "B"};
    StringGraph fewerEdges{"A", "B", "C", "D", "E"};
    EXPECT_TRUE(fewerVertices < graph);
    EXPECT_TRUE(fewerEdges < graph);
    EXPECT_TRUE(graph > fewerEdges);
    EXPECT_TRUE(fewerEdges <= graph);
    EXPECT_TRUE(graph >= fewerEdges);
    EXPECT_FALSE(graph < fewerEdges);
    EXPECT_FALSE(graph <= fewerEdges);
    EXPECT_FALSE(fewerEdges >= graph);
}

TEST_F(GraphTest, EqualGraphsAreNotLess) {
    StringGraph copy = graph;
    EXPECT_FALSE(copy < graph);
    EXPECT_FALSE(copy > graph);
    EXPECT_TRUE(copy <= graph);
    EXPECT_TRUE(copy >= graph);
}

// ---------- вывод ----------

TEST_F(GraphTest, OutputOperator) {
    std::ostringstream out;
    out << graph;
    EXPECT_EQ(out.str(), "Вершины (5): A B C D E\nДуги (6): A->B A->C B->C C->D D->A E->B");
}

TEST(GraphOutput, EmptyGraphAndIntGraph) {
    std::ostringstream emptyOut;
    emptyOut << StringGraph{};
    EXPECT_EQ(emptyOut.str(), "Вершины (0):\nДуги (0):");

    DirectedGraph<int> numbers{1, 2};
    numbers.addEdge(2, 1);
    std::ostringstream numbersOut;
    numbersOut << numbers;
    EXPECT_EQ(numbersOut.str(), "Вершины (2): 1 2\nДуги (1): 2->1");
}
