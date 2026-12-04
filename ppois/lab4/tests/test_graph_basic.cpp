#include "GraphFixture.h"

// ---------- пустой граф ----------

TEST(GraphEmpty, NewGraphIsEmpty) {
    StringGraph graph;
    EXPECT_TRUE(graph.empty());
    EXPECT_EQ(graph.vertexCount(), 0u);
    EXPECT_EQ(graph.edgeCount(), 0u);
    EXPECT_TRUE(graph.begin() == graph.end());
    EXPECT_TRUE(graph.edgesBegin() == graph.edgesEnd());
}

TEST(GraphEmpty, InitializerListAddsVertices) {
    DirectedGraph<int> graph{1, 2, 3};
    EXPECT_FALSE(graph.empty());
    EXPECT_EQ(graph.vertexCount(), 3u);
    EXPECT_EQ(graph.edgeCount(), 0u);
}

// ---------- вершины ----------

TEST_F(GraphTest, CountsAfterSetUp) {
    EXPECT_EQ(graph.vertexCount(), 5u);
    EXPECT_EQ(graph.edgeCount(), 6u);
}

TEST_F(GraphTest, AddVertex) {
    graph.addVertex("F");
    EXPECT_TRUE(graph.hasVertex("F"));
    EXPECT_EQ(graph.vertexCount(), 6u);
    EXPECT_EQ(graph.degree("F"), 0u);
}

TEST_F(GraphTest, HasVertex) {
    EXPECT_TRUE(graph.hasVertex("A"));
    EXPECT_FALSE(graph.hasVertex("Z"));
}

TEST_F(GraphTest, AddDuplicateVertexThrows) {
    EXPECT_THROW(graph.addVertex("A"), DuplicateVertexException);
    EXPECT_EQ(graph.vertexCount(), 5u);
}

// ---------- дуги ----------

TEST_F(GraphTest, HasEdgeRespectsDirection) {
    EXPECT_TRUE(graph.hasEdge("A", "B"));
    EXPECT_FALSE(graph.hasEdge("B", "A"));
}

TEST_F(GraphTest, HasEdgeWithMissingVertexIsFalse) {
    EXPECT_FALSE(graph.hasEdge("A", "Z"));
    EXPECT_FALSE(graph.hasEdge("Z", "A"));
}

TEST_F(GraphTest, AddEdgeErrors) {
    EXPECT_THROW(graph.addEdge("A", "Z"), VertexNotFoundException);
    EXPECT_THROW(graph.addEdge("Z", "A"), VertexNotFoundException);
    EXPECT_THROW(graph.addEdge("A", "A"), SelfLoopException);
    EXPECT_THROW(graph.addEdge("A", "B"), DuplicateEdgeException);
    EXPECT_EQ(graph.edgeCount(), 6u);
}

TEST_F(GraphTest, AllExceptionsAreGraphExceptions) {
    EXPECT_THROW(graph.addEdge("A", "A"), GraphException);
    EXPECT_THROW(graph.removeVertex("Z"), std::logic_error);
}

// ---------- степени ----------

TEST_F(GraphTest, VertexDegrees) {
    EXPECT_EQ(graph.inDegree("C"), 2u);    // A->C, B->C
    EXPECT_EQ(graph.outDegree("C"), 1u);   // C->D
    EXPECT_EQ(graph.degree("C"), 3u);
    EXPECT_EQ(graph.inDegree("E"), 0u);
    EXPECT_EQ(graph.outDegree("E"), 1u);
}

TEST_F(GraphTest, EdgeDegree) {
    // A->C: у A ещё A->B и D->A (2), у C ещё B->C и C->D (2)
    EXPECT_EQ(graph.edgeDegree("A", "C"), 4u);
    // E->B: у E других дуг нет (0), у B ещё A->B и B->C (2)
    EXPECT_EQ(graph.edgeDegree("E", "B"), 2u);
}

TEST_F(GraphTest, DegreeErrors) {
    EXPECT_THROW(graph.inDegree("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.outDegree("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.degree("Z"), VertexNotFoundException);
    EXPECT_THROW(graph.edgeDegree("B", "A"), EdgeNotFoundException);
    EXPECT_THROW(graph.edgeDegree("A", "Z"), VertexNotFoundException);
}

// ---------- удаление ----------

TEST_F(GraphTest, RemoveEdge) {
    graph.removeEdge("A", "C");
    EXPECT_FALSE(graph.hasEdge("A", "C"));
    EXPECT_EQ(graph.edgeCount(), 5u);
    EXPECT_EQ(graph.outDegree("A"), 1u);
    EXPECT_EQ(graph.inDegree("C"), 1u);
}

TEST_F(GraphTest, RemoveFirstMiddleAndLastEdgeOfVertex) {
    graph.addEdge("A", "D");               // у A теперь A->B A->C A->D
    graph.removeEdge("A", "C");            // середина списка
    graph.removeEdge("A", "B");            // начало
    graph.removeEdge("A", "D");            // конец
    EXPECT_EQ(graph.outDegree("A"), 0u);
    EXPECT_EQ(joinEdges(graph.edgesBegin(), graph.edgesEnd()), "BC CD DA EB");
}

TEST_F(GraphTest, RemoveEdgeErrors) {
    EXPECT_THROW(graph.removeEdge("B", "A"), EdgeNotFoundException);
    EXPECT_THROW(graph.removeEdge("A", "Z"), VertexNotFoundException);
}

TEST_F(GraphTest, RemoveVertexRemovesIncomingAndOutgoingEdges) {
    graph.removeVertex("C");               // дуги A->C, B->C, C->D
    EXPECT_FALSE(graph.hasVertex("C"));
    EXPECT_EQ(graph.vertexCount(), 4u);
    EXPECT_EQ(graph.edgeCount(), 3u);
    EXPECT_EQ(graph.outDegree("A"), 1u);
    EXPECT_EQ(graph.outDegree("B"), 0u);
    EXPECT_EQ(graph.inDegree("D"), 0u);
}

TEST_F(GraphTest, RemoveFirstAndLastVertex) {
    graph.removeVertex("A");
    graph.removeVertex("E");
    EXPECT_EQ(joinValues(graph.begin(), graph.end()), "BCD");
    EXPECT_EQ(joinValues(graph.rbegin(), graph.rend()), "DCB");
}

TEST_F(GraphTest, RemoveAllVertices) {
    for (const char* name : {"C", "A", "E", "B", "D"}) {
        graph.removeVertex(name);
    }
    EXPECT_TRUE(graph.empty());
    EXPECT_EQ(graph.edgeCount(), 0u);
    graph.addVertex("X");                  // после удаления всего граф снова работает
    EXPECT_EQ(joinValues(graph.begin(), graph.end()), "X");
}

TEST_F(GraphTest, RemoveMissingVertexThrows) {
    EXPECT_THROW(graph.removeVertex("Z"), VertexNotFoundException);
}

TEST_F(GraphTest, Clear) {
    graph.clear();
    EXPECT_TRUE(graph.empty());
    EXPECT_EQ(graph.edgeCount(), 0u);
    EXPECT_FALSE(graph.hasVertex("A"));
}
