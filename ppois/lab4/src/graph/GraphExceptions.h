#pragma once
#include <stdexcept>
#include <string>

/**
 * @brief Базовое исключение графа.
 * @details Все ошибки графа наследуются от него, поэтому их можно поймать одним
 *          catch (const GraphException&). Наследуется от std::logic_error:
 *          это ошибки в логике вызова (неверные аргументы), а не сбои среды.
 */
class GraphException : public std::logic_error {
public:
    /** @brief Создаёт исключение с текстом ошибки. */
    explicit GraphException(const std::string& message) : std::logic_error(message) {}
};

/** @brief Вершины с таким значением нет в графе. */
class VertexNotFoundException : public GraphException {
public:
    explicit VertexNotFoundException(const std::string& message) : GraphException(message) {}
};

/** @brief Дуги между заданными вершинами нет в графе. */
class EdgeNotFoundException : public GraphException {
public:
    explicit EdgeNotFoundException(const std::string& message) : GraphException(message) {}
};

/** @brief Вершина с таким значением уже есть (значения вершин уникальны). */
class DuplicateVertexException : public GraphException {
public:
    explicit DuplicateVertexException(const std::string& message) : GraphException(message) {}
};

/** @brief Такая дуга уже есть (кратные дуги запрещены). */
class DuplicateEdgeException : public GraphException {
public:
    explicit DuplicateEdgeException(const std::string& message) : GraphException(message) {}
};

/** @brief Попытка добавить петлю — дугу из вершины в неё же. */
class SelfLoopException : public GraphException {
public:
    explicit SelfLoopException(const std::string& message) : GraphException(message) {}
};

/** @brief Недопустимая операция с итератором: разыменование или удаление по end(). */
class InvalidIteratorException : public GraphException {
public:
    explicit InvalidIteratorException(const std::string& message) : GraphException(message) {}
};
