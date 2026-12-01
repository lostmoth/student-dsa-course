#include <algorithm>
#include <array>
#include <chrono>
#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

using namespace std;

struct Edge {
    int u;
    int v;
    int weight;
};

struct SpanningForest {
    vector<Edge> edges;
    long long totalWeight = 0;

    void add(const Edge& edge) {
        edges.push_back(edge);
        totalWeight += edge.weight;
    }

    bool spans(int vertexCount) const {
        return vertexCount > 0 && edges.size() == static_cast<size_t>(vertexCount - 1);
    }
};

class DSU {
private:
    vector<int> parent;
    vector<int> rank;

public:
    explicit DSU(int size) : parent(size), rank(size, 0) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int vertex) {
        if (parent[vertex] != vertex)
            parent[vertex] = find(parent[vertex]);
        return parent[vertex];
    }

    bool unite(int u, int v) {
        int rootU = find(u);
        int rootV = find(v);
        if (rootU == rootV)
            return false;

        if (rank[rootU] < rank[rootV])
            swap(rootU, rootV);
        parent[rootV] = rootU;
        if (rank[rootU] == rank[rootV])
            rank[rootU]++;
        return true;
    }
};

class Graph {
private:
    static constexpr long long INF = numeric_limits<long long>::max();
    vector<vector<long long>> adj;
    vector<Edge> edges;

    void checkVertex(int vertex) const {
        if (vertex < 0 || vertex >= size())
            throw out_of_range("Vertex is out of range");
    }

public:
    explicit Graph(int vertexCount) {
        if (vertexCount < 0)
            throw invalid_argument("Vertex count must be non-negative");
        adj.assign(vertexCount, vector<long long>(vertexCount, INF));
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    Graph(Graph&&) = default;
    Graph& operator=(Graph&&) = default;

    int size() const {
        return static_cast<int>(adj.size());
    }

    size_t edgeCount() const {
        return edges.size();
    }

    bool addEdge(int u, int v, int weight) {
        checkVertex(u);
        checkVertex(v);
        if (u == v || adj[u][v] != INF)
            return false;

        if (u > v)
            swap(u, v);
        edges.push_back({u, v, weight});
        adj[u][v] = adj[v][u] = weight;
        return true;
    }

    SpanningForest prim() const {
        const int n = size();
        vector<long long> minEdge(n, INF);
        vector<int> parent(n, -1);
        vector<bool> inTree(n, false);
        SpanningForest result;
        if (n != 0)
            minEdge[0] = 0;

        for (int step = 0; step < n; step++) {
            int u = -1;
            for (int v = 0; v < n; v++) {
                if (!inTree[v] && (u == -1 || minEdge[v] < minEdge[u]))
                    u = v;
            }

            inTree[u] = true;
            // Если связи с предыдущими вершинами нет, начинаем новую компоненту
            if (parent[u] != -1)
                result.add({parent[u], u, static_cast<int>(minEdge[u])});

            for (int v = 0; v < n; v++) {
                if (!inTree[v] && adj[u][v] < minEdge[v]) {
                    minEdge[v] = adj[u][v];
                    parent[v] = u;
                }
            }
        }

        return result;
    }

    SpanningForest kruskal() const {
        vector<Edge> sorted = edges;
        sort(sorted.begin(), sorted.end(), [](const Edge& a, const Edge& b) {
            return tie(a.weight, a.u, a.v) < tie(b.weight, b.u, b.v);
        });

        DSU dsu(size());
        SpanningForest result;
        for (const Edge& edge : sorted) {
            // Общий корень означает, что концы ребра уже соединены
            if (dsu.unite(edge.u, edge.v)) {
                result.add(edge);
                if (result.spans(size()))
                    break;
            }
        }

        return result;
    }

    vector<vector<int>> components() const {
        DSU dsu(size());
        for (const Edge& edge : edges)
            dsu.unite(edge.u, edge.v);

        vector<vector<int>> groups(size());
        for (int v = 0; v < size(); v++)
            groups[dsu.find(v)].push_back(v);

        groups.erase(remove_if(groups.begin(), groups.end(), [](const vector<int>& group) {
            return group.empty();
        }), groups.end());
        return groups;
    }
};

char city(int vertex) {
    return static_cast<char>('A' + vertex);
}

void printRoad(const Edge& edge) {
    cout << "  " << city(edge.u) << "–" << city(edge.v) << " (вес " << edge.weight << ")\n";
}

void printNetwork(const char* label, const SpanningForest& tree) {
    cout << label << " | стоимость " << tree.totalWeight << '\n';
    for (const Edge& edge : tree.edges)
        printRoad(edge);
}

void showRoadNetwork() {
    const array<Edge, 7> roads{{
        {0, 1, 4}, {0, 2, 3}, {1, 2, 2}, {1, 3, 2},
        {2, 4, 3}, {3, 4, 5}, {4, 5, 5}
    }};

    cout << "========== ЗАДАЧА О ДОРОГАХ ==========\n";
    cout << "Города: A, B, C, D, E, F. Возможные дороги:\n";
    Graph graph(6);
    for (const Edge& road : roads) {
        graph.addEdge(road.u, road.v, road.weight);
        printRoad(road);
    }

    auto prim = graph.prim();
    auto kruskal = graph.kruskal();
    if (!prim.spans(graph.size()) || !kruskal.spans(graph.size()) || prim.totalWeight != kruskal.totalWeight)
        throw logic_error("MST results differ");

    cout << "\nДороги для строительства:\n";
    printNetwork("Прим", prim);
    printNetwork("Краскал", kruskal);
    cout << "Минимальная стоимость: " << prim.totalWeight << '\n';

    cout << "\n========== НЕСВЯЗНАЯ СЕТЬ ==========\n";
    cout << "Убрали дорогу E–F.\n";
    Graph disconnected(6);
    for (size_t i = 0; i + 1 < roads.size(); i++)
        disconnected.addEdge(roads[i].u, roads[i].v, roads[i].weight);

    cout << "Прим, общий остов: " << disconnected.prim().spans(disconnected.size()) << '\n';
    cout << "Краскал, общий остов: " << disconnected.kruskal().spans(disconnected.size()) << '\n';
    auto groups = disconnected.components();
    cout << "Компонент связности: " << groups.size() << '\n';
    for (size_t i = 0; i < groups.size(); i++) {
        cout << i + 1 << ':';
        for (int vertex : groups[i])
            cout << ' ' << city(vertex);
        cout << '\n';
    }
}

Graph makeRandomGraph(int n, bool dense, mt19937& generator) {
    Graph graph(n);
    uniform_int_distribution<int> weight(1, 100);
    // Цепочка гарантирует связность, остальные рёбра берём без повторений
    for (int v = 1; v < n; v++)
        graph.addEdge(v - 1, v, weight(generator));

    vector<pair<int, int>> candidates;
    for (int u = 0; u < n; u++) {
        for (int v = u + 2; v < n; v++)
            candidates.emplace_back(u, v);
    }
    shuffle(candidates.begin(), candidates.end(), generator);

    size_t allEdges = n > 1 ? static_cast<size_t>(n) * (n - 1) / 2 : 0;
    size_t target = dense ? allEdges * 3 / 5 : min(allEdges, static_cast<size_t>(n) * 2);
    for (size_t i = 0; graph.edgeCount() < target; i++) {
        auto [u, v] = candidates[i];
        graph.addEdge(u, v, weight(generator));
    }
    return graph;
}

double median(array<double, 5> times) {
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

void showBenchmark() {
    cout << "\n========== СРАВНЕНИЕ ПРОИЗВОДИТЕЛЬНОСТИ ==========\n";
    cout << "Медиана пяти запусков, мкс. Вес обоих остовов сверяется.\n";
    cout << setw(6) << "V" << setw(8) << "E" << setw(11) << "Graph"
        << setw(13) << "Prim" << setw(13) << "Kruskal" << setw(10) << "Weight" << '\n';
    cout << fixed << setprecision(2);

    mt19937 generator(42);
    for (int n : {100, 300, 500}) {
        for (bool dense : {false, true}) {
            Graph graph = makeRandomGraph(n, dense, generator);
            array<double, 5> primTimes{}, kruskalTimes{};
            long long weight = 0;

            for (size_t trial = 0; trial < primTimes.size(); trial++) {
                auto begin = chrono::steady_clock::now();
                auto prim = graph.prim();
                auto middle = chrono::steady_clock::now();
                auto kruskal = graph.kruskal();
                auto end = chrono::steady_clock::now();

                if (!prim.spans(n) || !kruskal.spans(n) || prim.totalWeight != kruskal.totalWeight)
                    throw logic_error("MST results differ");

                weight = prim.totalWeight;
                primTimes[trial] = chrono::duration<double, micro>(middle - begin).count();
                kruskalTimes[trial] = chrono::duration<double, micro>(end - middle).count();
            }

            cout << setw(6) << n << setw(8) << graph.edgeCount() << setw(11) << (dense ? "dense" : "sparse")
                << setw(13) << median(primTimes) << setw(13) << median(kruskalTimes) << setw(10) << weight << '\n';
        }
    }
}

int main() {
    setlocale(LC_ALL, "");
    cout << boolalpha;
    showRoadNetwork();
    showBenchmark();
    return 0;
}
