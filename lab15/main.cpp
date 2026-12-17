#include <algorithm>
#include <clocale>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Строим префикс-функцию для образца.
vector<size_t> prefixFunction(const string& pattern) {
    vector<size_t> pi(pattern.size(), 0);

    for (size_t i = 1; i < pattern.size(); i++) {
        size_t j = pi[i - 1];
        // Ищем более короткий префикс, который можно продолжить.
        while (j > 0 && pattern[i] != pattern[j])
            j = pi[j - 1];

        if (pattern[i] == pattern[j])
            j++;
        pi[i] = j;
    }
    return pi;
}

// Префикс-функция и позиции найденных вхождений.
struct SearchResult {
    vector<size_t> prefix;
    vector<size_t> positions;
};

// Поиск всех вхождений образца методом КМП.
SearchResult kmpSearch(const string& text, const string& pattern) {
    SearchResult result;
    result.prefix = prefixFunction(pattern);
    if (pattern.empty() || pattern.size() > text.size())
        return result;

    size_t j = 0;
    for (size_t i = 0; i < text.size(); i++) {
        // При несовпадении сдвигаем только образец.
        while (j > 0 && text[i] != pattern[j])
            j = result.prefix[j - 1];

        if (text[i] == pattern[j])
            j++;

        if (j == pattern.size()) {
            result.positions.push_back(i + 1 - pattern.size());
            // Сохраняем совпавший конец для поиска с перекрытием.
            j = result.prefix[j - 1];
        }
    }
    return result;
}

// Объединяем два множества без повторов.
set<int> unionSets(const set<int>& first, const set<int>& second) {
    set<int> result;
    // Оба множества уже отсортированы.
    set_union(first.begin(), first.end(), second.begin(), second.end(),
        inserter(result, result.end()));
    return result;
}

// Читаем строку, сохраняя пробелы.
string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line))
        throw runtime_error("Ввод закончился раньше времени");
    return line;
}

// Одна строка задаёт одно множество.
set<int> readSet(const string& prompt) {
    istringstream input(readLine(prompt));
    set<int> values;
    string token;
    while (input >> token) {
        istringstream entry(token);
        int value;
        char extra;
        // Отсекаем записи вроде 12abc.
        if (!(entry >> value) || (entry >> extra))
            throw invalid_argument("Элементы множества должны быть целыми числами через пробел");
        values.insert(value);
    }
    return values;
}

// Общий вывод для вектора и множества.
template <typename Range>
void printValues(const Range& values) {
    cout << '[';
    bool first = true;
    for (const auto& value : values) {
        if (!first)
            cout << ", ";
        cout << value;
        first = false;
    }
    cout << "]\n";
}

// Поиск подстроки и объединение множеств.
int main() {
    setlocale(LC_ALL, "");
    try {
        cout << "========== ПОИСК ПОДСТРОКИ КМП ==========\n";
        string text = readLine("Текст: ");
        string pattern = readLine("Образец: ");
        auto result = kmpSearch(text, pattern);

        cout << "\nПрефикс-функция образца: ";
        printValues(result.prefix);
        cout << "Позиции вхождений (байтовые индексы с нуля): ";
        printValues(result.positions);
        cout << "Количество вхождений: " << result.positions.size() << '\n';

        cout << "\n========== ОБЪЕДИНЕНИЕ МНОЖЕСТВ ==========\n";
        cout << "Введи целые числа через пробел. Пустая строка задаёт пустое множество.\n";
        auto first = readSet("Множество A: ");
        auto second = readSet("Множество B: ");

        cout << "\nA: ";
        printValues(first);
        cout << "B: ";
        printValues(second);
        cout << "Объединение A и B: ";
        printValues(unionSets(first, second));
    }
    catch (const exception& error) {
        cerr << "\nОшибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
