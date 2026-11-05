#include <algorithm>
#include <array>
#include <chrono>
#include <clocale>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

class AVLTree {
private:
    struct Node {
        int key;
        int height = 1;
        Node* left = nullptr;
        Node* right = nullptr;

        explicit Node(int value) : key(value) {}
    };

    Node* root = nullptr;

    static int height(const Node* node) {
        return node == nullptr ? 0 : node->height;
    }

    static int balanceFactor(const Node* node) {
        return height(node->left) - height(node->right);
    }

    static void updateHeight(Node* node) {
        node->height = 1 + max(height(node->left), height(node->right));
    }

    static Node* rotateRight(Node* node) {
        Node* pivot = node->left;
        node->left = pivot->right;
        pivot->right = node;
        updateHeight(node);
        updateHeight(pivot);
        return pivot;
    }

    static Node* rotateLeft(Node* node) {
        Node* pivot = node->right;
        node->right = pivot->left;
        pivot->left = node;
        updateHeight(node);
        updateHeight(pivot);
        return pivot;
    }

    static Node* balance(Node* node) {
        updateHeight(node);
        int factor = balanceFactor(node);

        if (factor > 1) {
            if (balanceFactor(node->left) < 0)
                node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        if (factor < -1) {
            if (balanceFactor(node->right) > 0)
                node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    static Node* insert(Node* node, int key) {
        if (node == nullptr)
            return new Node(key);

        if (key < node->key)
            node->left = insert(node->left, key);
        else if (key > node->key)
            node->right = insert(node->right, key);
        else
            return node;

        return balance(node);
    }

    static Node* remove(Node* node, int key, bool& removed) {
        if (node == nullptr)
            return nullptr;

        if (key < node->key)
            node->left = remove(node->left, key, removed);
        else if (key > node->key)
            node->right = remove(node->right, key, removed);
        else {
            removed = true;
            // На место удалённого узла поднимается его потомок
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = node->left != nullptr ? node->left : node->right;
                delete node;
                return child;
            }

            const Node* successor = node->right;
            while (successor->left != nullptr)
                successor = successor->left;
            node->key = successor->key;
            node->right = remove(node->right, node->key, removed);
        }

        return balance(node);
    }

    static void print(const Node* node, int depth) {
        if (node == nullptr)
            return;

        print(node->right, depth + 1);
        cout << string(depth * 4, ' ') << node->key << " (h=" << node->height
            << ", bf=" << balanceFactor(node) << ")\n";
        print(node->left, depth + 1);
    }

    static void destroy(Node* node) {
        if (node == nullptr)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    ~AVLTree() {
        destroy(root);
    }

    void insert(int key) {
        root = insert(root, key);
    }

    bool search(int key) const {
        const Node* node = root;
        while (node != nullptr && node->key != key)
            node = key < node->key ? node->left : node->right;
        return node != nullptr;
    }

    bool remove(int key) {
        bool removed = false;
        root = remove(root, key, removed);
        return removed;
    }

    void print() const {
        if (root == nullptr)
            cout << "(пусто)\n";
        else
            print(root, 0);
    }
};

class BST {
private:
    struct Node {
        int key;
        Node* left = nullptr;
        Node* right = nullptr;

        explicit Node(int value) : key(value) {}
    };

    Node* root = nullptr;

public:
    BST() = default;
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    ~BST() {
        // При освобождении выводим узлы из левых поддеревьев к корню
        while (root != nullptr) {
            if (root->left != nullptr) {
                Node* left = root->left;
                root->left = left->right;
                left->right = root;
                root = left;
            }
            else {
                Node* next = root->right;
                delete root;
                root = next;
            }
        }
    }

    void insert(int key) {
        Node** link = &root;
        while (*link != nullptr) {
            Node* node = *link;
            if (key == node->key)
                return;
            link = key < node->key ? &node->left : &node->right;
        }
        *link = new Node(key);
    }

    bool search(int key) const {
        const Node* node = root;
        while (node != nullptr && node->key != key)
            node = key < node->key ? node->left : node->right;
        return node != nullptr;
    }
};

class Trie {
private:
    struct Node {
        array<unique_ptr<Node>, 26> children{};
        bool isWord = false;
    };

    Node root;
    size_t count = 0;

    static bool validWord(const string& word) {
        return !word.empty() && all_of(word.begin(), word.end(), [](char ch) {
            return ch >= 'a' && ch <= 'z';
        });
    }

    const Node* findPath(const string& text) const {
        const Node* node = &root;
        for (char ch : text) {
            if (ch < 'a' || ch > 'z')
                return nullptr;
            node = node->children[ch - 'a'].get();
            if (node == nullptr)
                return nullptr;
        }
        return node;
    }

    static bool insert(Node& node, const string& word, size_t index) {
        if (index == word.size()) {
            if (node.isWord)
                return false;
            node.isWord = true;
            return true;
        }

        auto& child = node.children[word[index] - 'a'];
        if (child)
            return insert(*child, word, index + 1);

        // Присоединяем новую ветку после её полного построения
        auto branch = make_unique<Node>();
        insert(*branch, word, index + 1);
        child = move(branch);
        return true;
    }

    static bool remove(Node& node, const string& word, size_t index) {
        if (index == word.size()) {
            if (!node.isWord)
                return false;
            node.isWord = false;
            return true;
        }

        auto& child = node.children[word[index] - 'a'];
        if (!child || !remove(*child, word, index + 1))
            return false;

        if (!child->isWord && none_of(child->children.begin(), child->children.end(),
            [](const unique_ptr<Node>& next) { return next != nullptr; }))
            child.reset();

        return true;
    }

public:
    Trie() = default;
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    bool insert(const string& word) {
        if (!validWord(word) || !insert(root, word, 0))
            return false;
        count++;
        return true;
    }

    bool search(const string& word) const {
        const Node* node = findPath(word);
        return node != nullptr && node->isWord;
    }

    bool startsWith(const string& prefix) const {
        if (prefix.empty())
            return count != 0;
        return findPath(prefix) != nullptr;
    }

    bool remove(const string& word) {
        if (!validWord(word) || !remove(root, word, 0))
            return false;
        count--;
        return true;
    }

    size_t size() const {
        return count;
    }
};

void showRotation(const char* title, initializer_list<int> keys) {
    AVLTree tree;
    cout << title << " | вставка";
    for (int key : keys) {
        tree.insert(key);
        cout << ' ' << key;
    }
    cout << '\n';
    tree.print();
}

void showAVL() {
    cout << "========== ПОВОРОТЫ AVL ==========\n";
    cout << "h – высота, bf – фактор баланса. Правые ветви сверху.\n";
    showRotation("Правый (LL)", {30, 20, 10});
    showRotation("Левый (RR)", {10, 20, 30});
    showRotation("Левый-правый (LR)", {30, 10, 20});
    showRotation("Правый-левый (RL)", {10, 30, 20});

    cout << "\n========== УДАЛЕНИЕ В AVL ==========\n";
    AVLTree tree;
    for (int key : {30, 20, 40, 10, 25, 35, 5, 27})
        tree.insert(key);
    cout << "До удаления 40 (его единственный потомок – 35):\n";
    tree.print();
    cout << "Поиск 40: " << tree.search(40) << '\n';
    cout << "Удалили 40: " << tree.remove(40) << '\n';
    cout << "После удаления и балансировки:\n";
    tree.print();
    cout << "Поиск 40: " << tree.search(40) << '\n';
    cout << "Поиск 35: " << tree.search(35) << '\n';
}

void showTrie() {
    cout << "\n========== ПРЕФИКСНОЕ ДЕРЕВО ==========\n";
    Trie trie;
    for (const char* word : {"car", "cart", "cat", "dog"})
        trie.insert(word);
    cout << "Вставили car, cart, cat, dog. Слов: " << trie.size() << '\n';
    cout << "Повторная вставка car: " << trie.insert("car") << '\n';
    cout << "Поиск ca: " << trie.search("ca") << ", префикс ca: " << trie.startsWith("ca") << '\n';
    cout << "Удалили car: " << trie.remove("car") << ", слов: " << trie.size() << '\n';
    cout << "Поиск car: " << trie.search("car") << ", поиск cart: " << trie.search("cart") << '\n';
    cout << "Удалили cart: " << trie.remove("cart") << ", слов: " << trie.size() << '\n';
    cout << "Поиск cat: " << trie.search("cat") << ", префикс car: " << trie.startsWith("car") << '\n';
    cout << "Удаление отсутствующего car: " << trie.remove("car") << ", слов: " << trie.size() << '\n';
    cout << "Вставка DOG (вне a-z): " << trie.insert("DOG") << '\n';
}

struct Timing {
    double insertion;
    double search;
};

template <typename Tree>
Timing measure(const vector<int>& keys, const vector<int>& queries) {
    Tree tree;
    auto start = chrono::steady_clock::now();
    for (int key : keys)
        tree.insert(key);
    auto inserted = chrono::steady_clock::now();
    size_t found = 0;
    for (int key : queries)
        found += tree.search(key);
    auto searched = chrono::steady_clock::now();

    if (found != keys.size())
        throw logic_error("Unexpected number of successful searches");

    return {chrono::duration<double, micro>(inserted - start).count(),
        chrono::duration<double, micro>(searched - inserted).count()};
}

double median(array<double, 5> samples) {
    sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

void compareTrees(const vector<int>& keys, const vector<int>& queries, const char* order) {
    array<double, 5> bstInsert{}, bstSearch{}, avlInsert{}, avlSearch{};
    for (size_t i = 0; i < bstInsert.size(); i++) {
        Timing bst{}, avl{};
        if (i % 2 == 0) {
            bst = measure<BST>(keys, queries);
            avl = measure<AVLTree>(keys, queries);
        }
        else {
            avl = measure<AVLTree>(keys, queries);
            bst = measure<BST>(keys, queries);
        }
        bstInsert[i] = bst.insertion;
        bstSearch[i] = bst.search;
        avlInsert[i] = avl.insertion;
        avlSearch[i] = avl.search;
    }

    cout << left << setw(8) << keys.size() << setw(16) << order
        << right << setw(14) << median(bstInsert) << setw(14) << median(avlInsert)
        << setw(14) << median(bstSearch) << setw(14) << median(avlSearch) << '\n';
}

void showBenchmark() {
    cout << "\n========== СРАВНЕНИЕ BST И AVL ==========\n";
    cout << "Медиана пяти запусков, мкс. На поиск 2*N запросов, половина успешных.\n";
    cout << left << setw(8) << "N" << setw(16) << "Order"
        << right << setw(14) << "BST insert" << setw(14) << "AVL insert"
        << setw(14) << "BST search" << setw(14) << "AVL search" << '\n';
    cout << fixed << setprecision(1);

    mt19937 generator(42);
    for (int n : {1000, 5000, 10000}) {
        vector<int> sorted(n);
        for (int i = 0; i < n; i++)
            sorted[i] = 2 * i;
        vector<int> random = sorted;
        shuffle(random.begin(), random.end(), generator);

        // Чётные ключи присутствуют в деревьях, нечётные отсутствуют
        vector<int> queries(2 * n);
        iota(queries.begin(), queries.end(), 0);
        shuffle(queries.begin(), queries.end(), generator);

        compareTrees(random, queries, "random");
        compareTrees(sorted, queries, "sorted");
    }
}

int main() {
    setlocale(LC_ALL, "");
    cout << boolalpha;
    showAVL();
    showTrie();
    showBenchmark();
    return 0;
}
