#include <algorithm>
#include <array>
#include <chrono>
#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Вес и ценность одного предмета
struct Item {
    int weight;
    int value;
};

using KnapsackTable = vector<vector<long long>>;
using LcsTable = vector<vector<size_t>>;

// Общая проверка данных для задачи о рюкзаке
void checkKnapsackInput(const vector<Item>& items, int capacity) {
    if (capacity < 0)
        throw invalid_argument("Вместимость должна быть неотрицательной");
    for (const Item& item : items) {
        if (item.weight < 0)
            throw invalid_argument("Вес предмета должен быть неотрицательным");
    }
}

// Рюкзак 0/1 с одной строкой таблицы
long long knapsack1D(const vector<Item>& items, int capacity) {
    checkKnapsackInput(items, capacity);
    vector<long long> dp(static_cast<size_t>(capacity) + 1, 0);

    for (const Item& item : items) {
        // Идём с конца, чтобы не взять один предмет дважды
        for (int w = capacity; w >= item.weight; w--)
            dp[w] = max(dp[w], dp[w - item.weight] + item.value);
    }
    return dp.back();
}

// Полная таблица нужна для восстановления набора предметов
KnapsackTable buildKnapsackTable(const vector<Item>& items, int capacity) {
    checkKnapsackInput(items, capacity);
    KnapsackTable dp(items.size() + 1, vector<long long>(static_cast<size_t>(capacity) + 1, 0));

    for (size_t i = 1; i < dp.size(); i++) {
        const Item& item = items[i - 1];
        size_t weight = static_cast<size_t>(item.weight);
        for (size_t w = 0; w < dp[i].size(); w++) {
            // Сначала пропускаем предмет, потом пробуем его взять
            dp[i][w] = dp[i - 1][w];
            if (weight <= w)
                dp[i][w] = max(dp[i][w], dp[i - 1][w - weight] + item.value);
        }
    }
    return dp;
}

// По таблице находим индексы выбранных предметов
vector<size_t> recoverItems(const vector<Item>& items, const KnapsackTable& dp) {
    vector<size_t> indices;
    size_t w = dp.front().size() - 1;
    for (size_t i = items.size(); i > 0; i--) {
        // Если ценность выросла, предмет попал в рюкзак
        if (dp[i][w] != dp[i - 1][w]) {
            indices.push_back(i - 1);
            w -= items[i - 1].weight;
        }
    }
    reverse(indices.begin(), indices.end());
    return indices;
}

// Рекурсивный поиск длины LCS без кэша
size_t lcsRecursive(const string& x, const string& y, size_t i, size_t j) {
    if (i == 0 || j == 0)
        return 0;
    if (x[i - 1] == y[j - 1])
        return 1 + lcsRecursive(x, y, i - 1, j - 1);
    // Пробуем отбросить последний символ X или Y
    return max(lcsRecursive(x, y, i - 1, j), lcsRecursive(x, y, i, j - 1));
}

constexpr size_t Uncomputed = numeric_limits<size_t>::max();

// Запоминаем ответ для каждой пары префиксов
size_t lcsMemo(const string& x, const string& y, size_t i, size_t j, LcsTable& memo) {
    if (i == 0 || j == 0)
        return 0;

    // Через ссылку записываем ответ сразу в таблицу
    size_t& result = memo[i][j];
    if (result != Uncomputed)
        return result;

    if (x[i - 1] == y[j - 1])
        result = 1 + lcsMemo(x, y, i - 1, j - 1, memo);
    else
        result = max(lcsMemo(x, y, i - 1, j, memo), lcsMemo(x, y, i, j - 1, memo));
    return result;
}

// Готовим таблицу для рекурсии с мемоизацией
size_t lcsMemoized(const string& x, const string& y) {
    LcsTable memo(x.size() + 1, vector<size_t>(y.size() + 1, Uncomputed));
    return lcsMemo(x, y, x.size(), y.size(), memo);
}

// Считаем длины LCS от коротких префиксов к длинным
LcsTable buildLcsTable(const string& x, const string& y) {
    // В dp[i][j] храним длину LCS для префиксов длины i и j
    LcsTable dp(x.size() + 1, vector<size_t>(y.size() + 1, 0));
    for (size_t i = 1; i <= x.size(); i++) {
        for (size_t j = 1; j <= y.size(); j++) {
            if (x[i - 1] == y[j - 1])
                dp[i][j] = dp[i - 1][j - 1] + 1;
            else
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    return dp;
}

// Восстанавливаем одну из возможных LCS
string recoverLcs(const string& x, const string& y, const LcsTable& dp) {
    size_t i = x.size();
    size_t j = y.size();
    string result;
    result.reserve(dp[i][j]);

    // Собираем подпоследовательность с конца
    while (i > 0 && j > 0) {
        if (x[i - 1] == y[j - 1]) {
            result.push_back(x[i - 1]);
            i--;
            j--;
        }
        else if (dp[i - 1][j] > dp[i][j - 1])
            i--;
        else
            j--;
    }
    reverse(result.begin(), result.end());
    return result;
}

// Печать таблицы с номерами строк и столбцов
template <typename T>
void printTable(const vector<vector<T>>& dp, const char* axes) {
    int width = static_cast<int>(max({to_string(dp.size() - 1).size(),
        to_string(dp.front().size() - 1).size(), to_string(dp.back().back()).size(), size_t{3}})) + 1;

    cout << setw(width) << axes << " |";
    for (size_t j = 0; j < dp.front().size(); j++)
        cout << setw(width) << j;
    cout << '\n';

    for (size_t i = 0; i < dp.size(); i++) {
        cout << setw(width) << i << " |";
        for (T value : dp[i])
            cout << setw(width) << value;
        cout << '\n';
    }
}

// Читаем строку целиком вместе с пробелами
string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line))
        throw runtime_error("Ввод закончился раньше времени");
    return line;
}

// В строке должно быть ровно одно целое число
int readInt(const string& prompt) {
    istringstream input(readLine(prompt));
    int number;
    char extra;
    if (!(input >> number) || (input >> extra))
        throw invalid_argument("Ожидалось одно целое число");
    return number;
}

// Сравниваем оба решения и выводим содержимое рюкзака
void showKnapsack() {
    cout << "========== РЮКЗАК 0/1 ==========\n";
    int count = readInt("Количество предметов: ");
    int capacity = readInt("Вместимость рюкзака: ");
    if (count < 0 || capacity < 0)
        throw invalid_argument("Количество предметов и вместимость должны быть неотрицательными");

    vector<Item> items;
    for (int i = 0; i < count; i++) {
        istringstream input(readLine("Предмет " + to_string(i) + " (вес и ценность): "));
        Item item{};
        char extra;
        if (!(input >> item.weight >> item.value) || (input >> extra))
            throw invalid_argument("Ожидались два целых числа через пробел");
        if (item.weight < 0)
            throw invalid_argument("Вес предмета должен быть неотрицательным");
        items.push_back(item);
    }

    long long best = knapsack1D(items, capacity);
    auto dp = buildKnapsackTable(items, capacity);
    if (best != dp.back().back())
        throw logic_error("Результаты 1D и 2D различаются");

    cout << "\nМаксимальная ценность (1D): " << best << '\n';
    cout << "Таблица ДП (i – число предметов, w – лимит веса):\n";
    printTable(dp, "i\\w");

    auto selected = recoverItems(items, dp);
    cout << "Выбранные предметы (индексы с нуля):";
    if (selected.empty())
        cout << " нет";
    int totalWeight = 0;
    for (size_t index : selected) {
        cout << ' ' << index;
        totalWeight += items[index].weight;
    }
    cout << "\nСуммарный вес: " << totalWeight << " из " << capacity << '\n';
}

// Выводим таблицу, длину LCS и саму подпоследовательность
void showLcs() {
    cout << "\n========== LCS ==========\n";
    cout << "Для ввода используй печатные символы ASCII. Пробелы учитываются.\n";
    string x = readLine("Строка X: ");
    string y = readLine("Строка Y: ");
    auto isPrintableAscii = [](unsigned char ch) { return ch >= 32 && ch <= 126; };
    if (!all_of(x.begin(), x.end(), isPrintableAscii) || !all_of(y.begin(), y.end(), isPrintableAscii))
        throw invalid_argument("Для этой реализации требуются печатные символы ASCII");

    auto dp = buildLcsTable(x, y);
    cout << "\nТаблица ДП (i и j – длины префиксов X и Y):\n";
    printTable(dp, "i\\j");
    size_t length = dp.back().back();
    cout << "Длина LCS: " << length << '\n';
    cout << "LCS: \"" << recoverLcs(x, y, dp) << "\"\n";

    if (x.size() <= 12 && y.size() <= 12) {
        size_t recursive = lcsRecursive(x, y, x.size(), y.size());
        if (recursive != length)
            throw logic_error("Рекурсивная и табличная длины LCS различаются");
        cout << "Длина LCS по обычной рекурсии: " << recursive << '\n';
    }
}

// Медиана пяти замеров
double median(array<double, 5> times) {
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

// Сравниваем три способа вычисления длины LCS
void measureLcs(const char* label, const string& x, const string& y) {
    array<double, 5> recursiveTimes{}, memoTimes{}, tableTimes{};
    size_t length = 0;

    for (size_t trial = 0; trial < recursiveTimes.size(); trial++) {
        auto start = chrono::steady_clock::now();
        size_t recursive = lcsRecursive(x, y, x.size(), y.size());
        auto afterRecursive = chrono::steady_clock::now();
        size_t memoized = lcsMemoized(x, y);
        auto afterMemo = chrono::steady_clock::now();
        auto dp = buildLcsTable(x, y);
        auto afterTable = chrono::steady_clock::now();

        // Сверку результатов в замер не включаем
        length = dp.back().back();
        if (recursive != length || memoized != length)
            throw logic_error("Способы вычисления LCS дали разные длины");

        recursiveTimes[trial] = chrono::duration<double, micro>(afterRecursive - start).count();
        memoTimes[trial] = chrono::duration<double, micro>(afterMemo - afterRecursive).count();
        tableTimes[trial] = chrono::duration<double, micro>(afterTable - afterMemo).count();
    }

    cout << left << setw(12) << label << right << setw(5) << x.size() << setw(5) << y.size()
        << setw(9) << length << setw(13) << median(recursiveTimes)
        << setw(13) << median(memoTimes) << setw(13) << median(tableTimes) << '\n';
}

// Тесты для строк с общими символами и без них
void showBenchmark() {
    cout << "\n========== СРАВНЕНИЕ ПОДХОДОВ LCS ==========\n";
    cout << "Медиана пяти запусков, мкс. Измеряется вычисление длины.\n";
    cout << "Mixed: ABCBDAB и BDCABA. Disjoint: строки из A и из B.\n";
    cout << left << setw(12) << "Case" << right << setw(5) << "m" << setw(5) << "n"
        << setw(9) << "Length" << setw(13) << "Recursive" << setw(13) << "Memoized" << setw(13) << "Table" << '\n';
    cout << fixed << setprecision(2);
    measureLcs("Mixed", "ABCBDAB", "BDCABA");
    // У рекурсии без кэша оставляем короткие тестовые строки
    for (int length : {6, 9, 12})
        measureLcs("Disjoint", string(length, 'A'), string(length, 'B'));
}

// Сначала решаем обе задачи, затем запускаем замеры
int main() {
    setlocale(LC_ALL, "");
    try {
        showKnapsack();
        showLcs();
        showBenchmark();
    }
    catch (const exception& error) {
        cerr << "\nОшибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
