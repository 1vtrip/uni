# Лабораторная работа №4. Обобщённое программирование

Вариант 12.

- **Задание 1.** Обобщённые функции сортировки: Heapsort и Stooge sort.
- **Задание 2.** 2.1.12 — шаблон класса «ориентированный граф» на структуре Вирта
  (с однонаправленным итератором по смежным вершинам из 2.1.11).

## Сборка и запуск

```bash
cmake -B build
cmake --build build
./build/lab4                      # консольное меню
ctest --test-dir build            # unit-тесты (GoogleTest скачивается при первой сборке)
```

Покрытие (нужен `gcovr`):

```bash
cmake -B build/cov -DLAB4_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/cov && ctest --test-dir build/cov
gcovr -r . build/cov --filter 'src/sort/' --filter 'src/graph/' --print-summary
```

На macOS к `gcovr` добавить `--gcov-executable "xcrun llvm-cov gcov"`.

## Структура

| Файл | Содержимое |
|---|---|
| `src/sort/Sorting.h` | `heapSort`, `stoogeSort` — шаблоны по итераторам произвольного доступа и компаратору |
| `src/sort/Student.h/.cpp` | собственный класс для сортировки |
| `src/graph/DirectedGraph.h` | шаблон `DirectedGraph<T>` и вложенные итераторы |
| `src/graph/DirectedGraph.tpp` | определения методов, сравнения, `operator<<` |
| `src/graph/GraphExceptions.h` | исключения графа |
| `src/ui/` | консольное меню и безопасный ввод |
| `tests/` | unit-тесты GoogleTest |

## Сортировки

```cpp
template <typename RandomIt, typename Compare = std::less<>>
void heapSort(RandomIt first, RandomIt last, Compare comp = Compare{});
template <typename RandomIt, typename Compare = std::less<>>
void stoogeSort(RandomIt first, RandomIt last, Compare comp = Compare{});
```

Работают с массивами (`int a[]`) и `std::vector` любых типов, в том числе `Student`.
Порядок задаётся компаратором: `std::less<>`, `std::greater<>` или лямбдой.

| Алгоритм | Сложность | Доп. память | Устойчивость |
|---|---|---|---|
| Heapsort | O(n log n) | O(1) | нет |
| Stooge sort | O(n^2.71) | O(log n) — рекурсия | нет |

## Граф: структура Вирта

```
head ⇄ [A | in=1] ⇄ [B | in=2] ⇄ [C | in=2] ⇄ ...    ← ведущие (вершины)
          │              │
          ▼              ▼
        (→B) ⇄ (→C)    (→C)                          ← ведомые (исходящие дуги)
```

- Вершины («ведущие») — двусвязный список; у каждой счётчики входящих и исходящих дуг.
- У каждой вершины свой двусвязный список исходящих дуг («ведомых»); дуга хранит указатели на начало и конец.
- Значения вершин уникальны; петли и кратные дуги запрещены.
- Внутреннее устройство скрыто: доступ только через методы и итераторы.

Принятые определения:

- **степень вершины** — число входящих + число исходящих дуг;
- **степень дуги** a→b — число других дуг с общей вершиной: `(deg(a) − 1) + (deg(b) − 1)`;
- **смежные с v** — концы исходящих из v дуг; **инцидентные v** — входящие и исходящие дуги;
- **равенство графов** — совпадают множества вершин и дуг (порядок добавления не важен);
- **порядок `<`** — по числу вершин, затем по числу дуг;
- **итераторы** ведут себя как у `std::list`: добавление их не портит, удаление портит только
  итераторы на удалённый элемент.

## Итераторы

| Итератор | Перебирает | Категория | Версии |
|---|---|---|---|
| `vertex_iterator` | все вершины | bidirectional | const, reverse, const reverse |
| `edge_iterator` | все дуги, пара `(откуда, куда)` | bidirectional | const, reverse, const reverse |
| `incident_edge_iterator` | дуги, инцидентные вершине | bidirectional | const, reverse, const reverse |
| `adjacent_vertex_iterator` | вершины, смежные с вершиной | bidirectional | const, reverse, const reverse |
| `adjacent_forward_iterator` | вершины, смежные с вершиной | forward | const |

Методы: `begin/end`, `edgesBegin/edgesEnd`, `incidentBegin(v)/incidentEnd(v)`,
`adjacentBegin(v)/adjacentEnd(v)`, `adjacentForwardBegin(v)/adjacentForwardEnd(v)`
и их варианты с приставками `c`, `r`, `cr`. Удаление по итератору — `erase(it)`.

## Исключения

| Исключение | Когда |
|---|---|
| `GraphException` | базовое (наследник `std::logic_error`) |
| `VertexNotFoundException` | вершины нет |
| `EdgeNotFoundException` | дуги нет |
| `DuplicateVertexException` | вершина уже есть |
| `DuplicateEdgeException` | дуга уже есть |
| `SelfLoopException` | петля a→a |
| `InvalidIteratorException` | разыменование, `++` или `erase` по `end()`, итератор другого графа |

## CI

`.github/workflows/ppois-lab4.yml`: сборка, тесты, покрытие > 90 % (`gcovr`), статический анализ
(`cppcheck`); при изменениях в `main` собранная программа публикуется в Releases (`lab4-latest`).
