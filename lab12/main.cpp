#include <algorithm>
#include <array>
#include <chrono>
#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using namespace std;

using Distance = long long;
constexpr Distance INF = numeric_limits<Distance>::max() / 2;
constexpr Distance NEG_INF = -INF;

void checkVertex(int vertex, int vertexCount) {
    if (vertex < 0 || vertex >= vertexCount)
        throw out_of_range("Vertex is out of range");
}

struct DijkstraResult {
    vector<Distance> dist;
    vector<int> prev;

    vector<int> pathTo(int target) const {
        checkVertex(target, static_cast<int>(dist.size()));
        vector<int> path;
        if (dist[target] == INF)
            return path;

        for (int vertex = target; vertex != -1; vertex = prev[vertex])
            path.push_back(vertex);
        reverse(path.begin(), path.end());
        return path;
    }
};

struct FloydResult {
    vector<vector<Distance>> dist;
    vector<vector<int>> next;
    bool hasNegativeCycle = false;

    vector<int> path(int from, int to) const {
        int n = static_cast<int>(dist.size());
        checkVertex(from, n);
        checkVertex(to, n);
        if (dist[from][to] == INF || dist[from][to] == NEG_INF)
            return {};

        vector<int> route{from};
        while (from != to) {
            from = next[from][to];
            route.push_back(from);
        }
        return route;
    }
};

class Graph {
private:
    vector<vector<Distance>> adj;
    bool hasNegativeEdge = false;

public:
    explicit Graph(int vertexCount) {
        if (vertexCount < 0)
            throw invalid_argument("Vertex count must be non-negative");
        adj.assign(vertexCount, vector<Distance>(vertexCount, INF));
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    Graph(Graph&&) = default;
    Graph& operator=(Graph&&) = default;

    int size() const {
        return static_cast<int>(adj.size());
    }

    void addEdge(int u, int v, int weight) {
        checkVertex(u, size());
        checkVertex(v, size());
        // Если рёбер между вершинами несколько, храним минимальный вес
        adj[u][v] = adj[v][u] = min(adj[u][v], static_cast<Distance>(weight));
        if (weight < 0)
            hasNegativeEdge = true;
    }

    DijkstraResult dijkstra(int start) const {
        const int n = size();
        checkVertex(start, n);
        if (hasNegativeEdge)
            throw invalid_argument("Dijkstra requires non-negative weights");

        DijkstraResult result{vector<Distance>(n, INF), vector<int>(n, -1)};
        vector<bool> processed(n, false);
        result.dist[start] = 0;

        for (int step = 0; step < n; step++) {
            int u = -1;
            for (int v = 0; v < n; v++) {
                if (!processed[v] && (u == -1 || result.dist[v] < result.dist[u]))
                    u = v;
            }
            if (u == -1 || result.dist[u] == INF)
                break;

            processed[u] = true;
            for (int v = 0; v < n; v++) {
                if (processed[v] || adj[u][v] == INF)
                    continue;

                Distance candidate = result.dist[u] + adj[u][v];
                if (candidate < result.dist[v]) {
                    result.dist[v] = candidate;
                    result.prev[v] = u;
                }
            }
        }

        return result;
    }

    FloydResult floydWarshall() const {
        const int n = size();
        FloydResult result{adj, vector<vector<int>>(n, vector<int>(n, -1))};

        for (int i = 0; i < n; i++) {
            result.dist[i][i] = min(result.dist[i][i], 0LL);
            for (int j = 0; j < n; j++) {
                if (result.dist[i][j] != INF)
                    result.next[i][j] = j;
            }
        }

        for (int k = 0; k < n; k++) {
            for (int i = 0; i < n; i++) {
                if (result.dist[i][k] == INF)
                    continue;

                for (int j = 0; j < n; j++) {
                    if (result.dist[k][j] == INF)
                        continue;

                    // При отрицательных циклах промежуточные суммы могут сильно уменьшаться
                    Distance candidate = max(NEG_INF, result.dist[i][k] + result.dist[k][j]);
                    if (candidate < result.dist[i][j]) {
                        result.dist[i][j] = candidate;
                        result.next[i][j] = result.next[i][k];
                    }
                }
            }
        }

        vector<int> negativeVertices;
        for (int k = 0; k < n; k++) {
            if (result.dist[k][k] < 0)
                negativeVertices.push_back(k);
        }
        result.hasNegativeCycle = !negativeVertices.empty();

        // Конечного минимума нет, если по пути можно пройти отрицательный цикл
        for (int k : negativeVertices) {
            for (int i = 0; i < n; i++) {
                if (result.dist[i][k] == INF)
                    continue;

                for (int j = 0; j < n; j++) {
                    if (result.dist[k][j] != INF) {
                        result.dist[i][j] = NEG_INF;
                        result.next[i][j] = -1;
                    }
                }
            }
        }

        return result;
    }
};

void printDistance(Distance distance) {
    if (distance == INF)
        cout << "INF";
    else if (distance == NEG_INF)
        cout << "-INF";
    else
        cout << distance;
}

void printMatrix(const vector<vector<Distance>>& matrix) {
    cout << setw(5) << "";
    for (size_t j = 0; j < matrix.size(); j++)
        cout << setw(6) << j;
    cout << '\n';

    for (size_t i = 0; i < matrix.size(); i++) {
        cout << setw(3) << i << " |";
        for (Distance distance : matrix[i]) {
            cout << setw(6);
            printDistance(distance);
        }
        cout << '\n';
    }
}

void printPath(const char* label, Distance distance, const vector<int>& path) {
    cout << label << ": ";
    if (distance == INF) {
        cout << "вершина недостижима\n";
        return;
    }
    if (distance == NEG_INF) {
        cout << "нет конечного минимума из-за отрицательного цикла\n";
        return;
    }

    for (size_t i = 0; i < path.size(); i++) {
        if (i != 0)
            cout << " -> ";
        cout << path[i];
    }
    cout << " | вес " << distance << '\n';
}

void showPaths() {
    cout << "========== ВОССТАНОВЛЕНИЕ ПУТЕЙ ==========\n";
    Graph graph(6);
    graph.addEdge(0, 1, 8);
    graph.addEdge(1, 4, 8);
    graph.addEdge(0, 2, 1);
    graph.addEdge(2, 3, 0);
    graph.addEdge(3, 4, 1);

    cout << "Рёбра (веса): 0–1 (8), 1–4 (8), 0–2 (1), 2–3 (0), 3–4 (1).\n";
    cout << "Вершина 5 изолирована.\n";
    auto dijkstra = graph.dijkstra(0);
    auto floyd = graph.floydWarshall();
    printPath("Дейкстра 0 -> 4", dijkstra.dist[4], dijkstra.pathTo(4));
    printPath("Флойд–Уоршелл 0 -> 4", floyd.dist[0][4], floyd.path(0, 4));
    printPath("Дейкстра 0 -> 5", dijkstra.dist[5], dijkstra.pathTo(5));
    printPath("Флойд–Уоршелл 0 -> 5", floyd.dist[0][5], floyd.path(0, 5));
    printPath("Флойд–Уоршелл 0 -> 0", floyd.dist[0][0], floyd.path(0, 0));
    cout << "Матрица Флойда–Уоршелла:\n";
    printMatrix(floyd.dist);
}

void showNegativeCycle() {
    cout << "\n========== ОТРИЦАТЕЛЬНЫЙ ЦИКЛ ==========\n";
    Graph graph(5);
    graph.addEdge(0, 1, -2);
    graph.addEdge(1, 2, 4);
    graph.addEdge(3, 4, 7);
    cout << "Рёбра (веса): 0–1 (-2), 1–2 (4), 3–4 (7).\n";

    auto result = graph.floydWarshall();
    cout << "Отрицательный цикл обнаружен: " << result.hasNegativeCycle << '\n';
    cout << "INF – пути нет, -INF – нет конечного минимума.\n";
    printMatrix(result.dist);
    printPath("Флойд–Уоршелл 0 -> 2", result.dist[0][2], result.path(0, 2));
    printPath("Флойд–Уоршелл 3 -> 4", result.dist[3][4], result.path(3, 4));

    try {
        graph.dijkstra(0);
    }
    catch (const invalid_argument& error) {
        cout << "Дейкстра: " << error.what() << '\n';
    }
}

Graph makeRandomGraph(int n, mt19937& generator) {
    Graph graph(n);
    bernoulli_distribution addExtraEdge(0.35);
    uniform_int_distribution<int> weight(0, 99);
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            // Соседние вершины образуют цепочку, остальные рёбра случайны
            if (v == u + 1 || addExtraEdge(generator))
                graph.addEdge(u, v, weight(generator));
        }
    }
    return graph;
}

void showComparison(mt19937& generator) {
    cout << "\n========== СВЕРКА РАССТОЯНИЙ НА 20 ВЕРШИНАХ ==========\n";
    const int n = 20;
    Graph graph = makeRandomGraph(n, generator);
    uniform_int_distribution<int> pick(0, n - 1);
    int start = pick(generator);

    auto dijkstra = graph.dijkstra(start);
    auto floyd = graph.floydWarshall();
    cout << "Случайная стартовая вершина: " << start << '\n';
    cout << "Вершины:    ";
    for (int v = 0; v < n; v++)
        cout << setw(4) << v;
    cout << "\nDijkstra:   ";
    for (Distance distance : dijkstra.dist)
        cout << setw(4) << distance;
    cout << "\nFloyd:      ";
    for (Distance distance : floyd.dist[start])
        cout << setw(4) << distance;
    cout << "\nВсе расстояния совпали: " << (dijkstra.dist == floyd.dist[start]) << '\n';
}

double median(array<double, 5> times) {
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

void showBenchmark(mt19937& generator) {
    cout << "\n========== ЗАМЕРЫ ВРЕМЕНИ ==========\n";
    cout << "Медиана пяти запусков, мкс. Дейкстра – один старт, Флойд – все пары.\n";
    cout << right << setw(6) << "V" << setw(10) << "Start"
        << setw(16) << "Dijkstra" << setw(16) << "Floyd-Warshall" << '\n';
    cout << fixed << setprecision(2);

    for (int n : {10, 20, 50, 100}) {
        Graph graph = makeRandomGraph(n, generator);
        uniform_int_distribution<int> pick(0, n - 1);
        int start = pick(generator);
        array<double, 5> dijkstraTimes{}, floydTimes{};

        for (size_t trial = 0; trial < dijkstraTimes.size(); trial++) {
            auto begin = chrono::steady_clock::now();
            auto dijkstra = graph.dijkstra(start);
            auto middle = chrono::steady_clock::now();
            auto floyd = graph.floydWarshall();
            auto end = chrono::steady_clock::now();

            if (dijkstra.dist != floyd.dist[start])
                throw logic_error("Distance results differ");

            dijkstraTimes[trial] = chrono::duration<double, micro>(middle - begin).count();
            floydTimes[trial] = chrono::duration<double, micro>(end - middle).count();
        }

        cout << setw(6) << n << setw(10) << start
            << setw(16) << median(dijkstraTimes) << setw(16) << median(floydTimes) << '\n';
    }
}

int main() {
    setlocale(LC_ALL, "");
    cout << boolalpha;
    showPaths();
    showNegativeCycle();

    mt19937 generator(42);
    showComparison(generator);
    showBenchmark(generator);
    return 0;
}
