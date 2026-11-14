#include <algorithm>
#include <array>
#include <clocale>
#include <iostream>
#include <queue>
#include <stack>
#include <stdexcept>
#include <vector>

using namespace std;

struct Path {
    vector<int> vertices;
    long long totalWeight = 0;
};

class Graph {
private:
    struct Edge {
        int to;
        int weight;
    };

    struct BFSResult {
        vector<int> order;
        vector<int> parent;
        vector<int> incomingWeight;
    };

    vector<vector<Edge>> adj;

    void checkVertex(int vertex) const {
        if (vertex < 0 || vertex >= static_cast<int>(adj.size()))
            throw out_of_range("Vertex is out of range");
    }

    void visitDFS(int vertex, vector<bool>& visited, vector<int>& order) const {
        visited[vertex] = true;
        order.push_back(vertex);

        for (const Edge& edge : adj[vertex]) {
            if (!visited[edge.to])
                visitDFS(edge.to, visited, order);
        }
    }

    BFSResult runBFS(int start) const {
        checkVertex(start);
        BFSResult result;
        result.parent.assign(adj.size(), -1);
        result.incomingWeight.resize(adj.size());

        queue<int> pending;
        result.parent[start] = start;
        pending.push(start);

        while (!pending.empty()) {
            int vertex = pending.front();
            pending.pop();
            result.order.push_back(vertex);

            for (const Edge& edge : adj[vertex]) {
                // Запоминаем вершину при первом добавлении в очередь
                if (result.parent[edge.to] == -1) {
                    result.parent[edge.to] = vertex;
                    result.incomingWeight[edge.to] = edge.weight;
                    pending.push(edge.to);
                }
            }
        }

        return result;
    }

public:
    explicit Graph(int vertexCount) {
        if (vertexCount < 0)
            throw invalid_argument("Vertex count must be non-negative");
        adj.resize(vertexCount);
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    bool addEdge(int u, int v, int weight) {
        checkVertex(u);
        checkVertex(v);
        if (u == v)
            return false;

        for (const Edge& edge : adj[u]) {
            if (edge.to == v)
                return false;
        }

        adj[u].push_back({v, weight});
        try {
            adj[v].push_back({u, weight});
        }
        catch (...) {
            adj[u].pop_back();
            throw;
        }
        return true;
    }

    bool removeEdge(int u, int v) {
        checkVertex(u);
        checkVertex(v);

        auto forward = find_if(adj[u].begin(), adj[u].end(),
            [v](const Edge& edge) { return edge.to == v; });
        if (forward == adj[u].end())
            return false;

        auto backward = find_if(adj[v].begin(), adj[v].end(),
            [u](const Edge& edge) { return edge.to == u; });
        adj[u].erase(forward);
        adj[v].erase(backward);
        return true;
    }

    vector<int> dfsRecursive(int start) const {
        checkVertex(start);
        vector<bool> visited(adj.size(), false);
        vector<int> order;
        visitDFS(start, visited, order);
        return order;
    }

    vector<int> dfsIterative(int start) const {
        checkVertex(start);

        struct Frame {
            int vertex;
            size_t nextNeighbor;
        };

        vector<bool> visited(adj.size(), false);
        vector<int> order;
        stack<Frame> pending;
        visited[start] = true;
        order.push_back(start);
        pending.push({start, 0});

        while (!pending.empty()) {
            Frame& frame = pending.top();
            if (frame.nextNeighbor == adj[frame.vertex].size()) {
                pending.pop();
                continue;
            }

            int neighbor = adj[frame.vertex][frame.nextNeighbor++].to;
            if (!visited[neighbor]) {
                // Номер соседа в кадре сохраняется до возврата из ветви
                visited[neighbor] = true;
                order.push_back(neighbor);
                pending.push({neighbor, 0});
            }
        }

        return order;
    }

    vector<int> bfs(int start) const {
        return runBFS(start).order;
    }

    vector<vector<int>> components() const {
        vector<vector<int>> groups;
        vector<bool> visited(adj.size(), false);

        for (int vertex = 0; vertex < static_cast<int>(adj.size()); vertex++) {
            if (!visited[vertex]) {
                groups.emplace_back();
                visitDFS(vertex, visited, groups.back());
            }
        }
        return groups;
    }

    Path shortestPathByEdges(int start, int end) const {
        checkVertex(end);
        BFSResult result = runBFS(start);
        Path path;
        if (result.parent[end] == -1)
            return path;

        // Идём от цели к старту по цепочке предков
        for (int vertex = end; vertex != start; vertex = result.parent[vertex]) {
            path.vertices.push_back(vertex);
            path.totalWeight += result.incomingWeight[vertex];
        }
        path.vertices.push_back(start);
        reverse(path.vertices.begin(), path.vertices.end());
        return path;
    }

    void print() const {
        for (size_t u = 0; u < adj.size(); u++) {
            cout << u << ':';
            if (adj[u].empty())
                cout << " нет соседей";
            for (const Edge& edge : adj[u])
                cout << ' ' << edge.to << " (вес " << edge.weight << ')';
            cout << '\n';
        }
    }
};

void printSequence(const vector<int>& vertices) {
    for (size_t i = 0; i < vertices.size(); i++) {
        if (i != 0)
            cout << " -> ";
        cout << vertices[i];
    }
    cout << '\n';
}

void printPath(const Graph& graph, int start, int end) {
    Path path = graph.shortestPathByEdges(start, end);
    cout << start << " -> " << end;
    if (path.vertices.empty()) {
        cout << ": пути нет\n";
        return;
    }

    cout << " | число рёбер: " << path.vertices.size() - 1
        << " | сумма весов: " << path.totalWeight << " | ";
    printSequence(path.vertices);
}

int main() {
    setlocale(LC_ALL, "");
    cout << boolalpha;

    const int vertexCount = 8;
    const array<array<int, 3>, 6> edges{{
        {0, 1, 8}, {0, 2, 1}, {1, 4, 8}, {2, 3, 1}, {3, 4, 1}, {5, 6, 3}
    }};
    Graph graph(vertexCount);
    for (const auto& [u, v, weight] : edges)
        graph.addEdge(u, v, weight);

    cout << "========== СПИСОК СМЕЖНОСТИ ==========\n";
    cout << "Вершин: " << vertexCount << ", рёбер: " << edges.size() << '\n';
    graph.print();

    const int start = 0;
    cout << "\n========== ОБХОДЫ ИЗ ВЕРШИНЫ " << start << " ==========\n";
    cout << "DFS (рекурсивный): ";
    printSequence(graph.dfsRecursive(start));
    cout << "DFS (итеративный): ";
    printSequence(graph.dfsIterative(start));
    cout << "BFS: ";
    printSequence(graph.bfs(start));

    cout << "\n========== КОМПОНЕНТЫ СВЯЗНОСТИ ==========\n";
    auto groups = graph.components();
    cout << "Количество компонент: " << groups.size() << '\n';
    for (size_t i = 0; i < groups.size(); i++) {
        cout << "Компонента " << i + 1 << ": ";
        printSequence(groups[i]);
    }

    cout << "\n========== КРАТЧАЙШИЕ ПУТИ ПО ЧИСЛУ РЁБЕР ==========\n";
    printPath(graph, start, 4);
    printPath(graph, start, 7);
    printPath(graph, start, start);
    cout << "Удаление ребра 0–1: " << graph.removeEdge(0, 1) << '\n';
    cout << "Путь после удаления: ";
    printPath(graph, start, 4);
    cout << "Повторное удаление: " << graph.removeEdge(0, 1) << '\n';

    cout << "\n========== ГРАНИЧНЫЕ СЛУЧАИ ==========\n";
    Graph empty(0);
    cout << "Компонент в пустом графе: " << empty.components().size() << '\n';
    cout << "Повторное добавление ребра 0–2: " << graph.addEdge(0, 2, 1) << '\n';
    cout << "Добавление петли в вершине 0: " << graph.addEdge(0, 0, 1) << '\n';
    try {
        graph.bfs(vertexCount);
    }
    catch (const out_of_range& error) {
        cout << "Обход из несуществующей вершины " << vertexCount << ": " << error.what() << '\n';
    }

    return 0;
}
