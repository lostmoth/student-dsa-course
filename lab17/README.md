# Лабораторная работа №17

## Титульный лист

**Дисциплина** – Алгоритмы и структуры данных  
**Тема** – Реализация мини-проекта с использованием алгоритмов и структур данных  
**Уровень** – продвинутый  
**Вариант** – 5  
**Студент** – Власенко Александр Андреевич  
**Группа** – ПИЖ-б-о-25-1  
**Год** – 2026

---

## 1. Цель работы

Реализовать мини-проект с иерархией классов, полиморфным хранением объектов, сортировкой и поиском. Освоить сохранение и загрузку данных, обработку исключений и взаимодействие с программой через консольное меню. Подготовить проект к демонстрации и защите.

## 2. Теоретическая часть

### 2.1. Полиморфизм и контейнер STL

Абстрактный класс `Shape` определяет общий интерфейс фигур. Производные классы `Circle`, `Rectangle` и `Triangle` реализуют виртуальные методы площади и периметра. При вызове метода через указатель на `Shape` используется реализация фактического типа фигуры.

Коллекция хранит элементы в `vector<unique_ptr<Shape>>`. У каждой фигуры один владелец. При удалении элемента уничтожается его `unique_ptr`, который освобождает объект через виртуальный деструктор `Shape`. При сортировке перемещаются указатели, а объекты фигур остаются по прежним адресам.

Для сортировки применяется `std::sort`. Компараторы вызывают виртуальный метод площади или периметра. Сортировка занимает `O(n log n)` сравнений. Поиск проверяет все фигуры и занимает `O(n)` времени. Для найденных фигур хранится список ссылок в виде невладеющих указателей.

### 2.2. Сериализация

Сериализация преобразует состояние коллекции в данные, пригодные для записи в файл. Десериализация читает файл и восстанавливает объекты. В текстовом формате видны код типа и размеры каждой фигуры. Для двоичного формата нужно дополнительно определить представление чисел, размеры полей и порядок байтов. Адреса объектов действуют только в памяти запущенного процесса, поэтому для восстановления фигуры записываются её тип и размеры.

В проекте заголовок `SHAPES 1 3` означает первую версию формата и три записи. Запись `1 2` задаёт круг радиуса 2, а `2 1 8` – прямоугольник со сторонами 1 и 8. Код 3 соответствует треугольнику, у которого записываются три стороны. Площадь и периметр вычисляются после восстановления фигуры.

Чтобы сохранить исходные значения `double`, файл записывается с точностью `max_digits10`. Сначала создаётся временная копия файла, и только после успешной записи и закрытия потока она заменяет прежний файл. При загрузке текущая коллекция заменяется после чтения всех записей и проверки их размеров.

### 2.3. Исключения и RAII

Код, в котором может возникнуть ошибка, выполняется в блоке `try`. При ошибке `throw` передаёт управление подходящему обработчику `catch`. При выходе из областей видимости вызываются деструкторы локальных объектов. Поэтому потоки закрываются, а `unique_ptr` освобождают фигуры даже при прерванной операции. Этот подход называется RAII.

Программа перехватывает исключения по константной ссылке. Обработчик числового ввода предлагает повторить запрос, а обработчик меню выводит причину ошибки и продолжает работу. Ошибка сохранения позволяет указать другое имя файла.

## 3. Постановка задачи

Реализовать мини-систему «Коллекция фигур» для продвинутого варианта 5. В коллекцию можно добавлять круги, прямоугольники и треугольники. Требуется сортировка по площади и периметру, поиск по типу и площади, сохранение и загрузка из текстового файла, обработка ошибок и консольное меню. Также предусмотрено удаление по номеру из текущего списка.

Поиск по площади принимает диапазон с обеими границами. При сравнении учитывается относительная погрешность машинного представления чисел, чтобы значение на границе диапазона не пропускалось из-за округления вычислений. Для фигур проверяются положительные конечные размеры, а у треугольника дополнительно проверяется неравенство треугольника.

## 4. Диаграмма классов UML

![Рисунок 1. Диаграмма классов коллекции фигур](uml.png)

Пустой треугольник у `Shape` обозначает наследование. Закрашенный ромб у `ShapeCollection` показывает владение объектами фигур. Кратность `0..*` означает, что коллекция может быть пустой или содержать несколько фигур.

## 5. Листинг программы

```cpp
#include <algorithm>
#include <array>
#include <charconv>
#include <clocale>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <numbers>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using namespace std;
namespace fs = filesystem;

// Коды фигур для меню и файла.
enum class ShapeType { circle = 1, rectangle, triangle };

// Название фигуры для вывода на экран.
const char* typeName(ShapeType type) {
    switch (type) {
    case ShapeType::circle: return "Круг";
    case ShapeType::rectangle: return "Прямоугольник";
    case ShapeType::triangle: return "Треугольник";
    }
    throw invalid_argument("Неизвестный тип фигуры");
}

// Проверка радиуса или длины стороны.
void checkLength(double value) {
    if (!isfinite(value) || value <= 0)
        throw out_of_range("Размер должен быть конечным и положительным");
}

// Проверяем, что площадь и периметр укладываются в диапазон double.
void checkMeasures(double area, double perimeter) {
    if (!isfinite(area) || !isfinite(perimeter) || area <= 0 || perimeter <= 0)
        throw out_of_range("Площадь или периметр вне диапазона double");
}

// Общий интерфейс для всех фигур.
class Shape {
public:
    virtual ~Shape() = default;
    virtual ShapeType type() const = 0;
    virtual double area() const = 0;
    virtual double perimeter() const = 0;
    virtual void writeDimensions(ostream& out) const = 0;
};

// Круг задаётся радиусом.
class Circle : public Shape {
    double radius;

public:
    explicit Circle(double radius) : radius(radius) {
        checkLength(radius);
        checkMeasures(area(), perimeter());
    }

    ShapeType type() const override { return ShapeType::circle; }
    double area() const override { return numbers::pi * radius * radius; }
    double perimeter() const override { return 2 * numbers::pi * radius; }
    void writeDimensions(ostream& out) const override { out << radius; }
};

// Прямоугольник задаётся шириной и высотой.
class Rectangle : public Shape {
    double width, height;

public:
    Rectangle(double width, double height) : width(width), height(height) {
        checkLength(width);
        checkLength(height);
        checkMeasures(area(), perimeter());
    }

    ShapeType type() const override { return ShapeType::rectangle; }
    double area() const override { return width * height; }
    double perimeter() const override { return 2 * (width + height); }
    void writeDimensions(ostream& out) const override { out << width << ' ' << height; }
};

// Треугольник по трём сторонам.
class Triangle : public Shape {
    array<double, 3> sides;

public:
    Triangle(double a, double b, double c) : sides{a, b, c} {
        for (double side : sides)
            checkLength(side);
        // Самая длинная сторона должна быть меньше суммы двух других.
        sort(sides.begin(), sides.end(), greater<double>{});
        if (sides[2] <= sides[0] - sides[1])
            throw out_of_range("Из этих сторон нельзя составить треугольник");
        checkMeasures(area(), perimeter());
    }

    ShapeType type() const override { return ShapeType::triangle; }
    double area() const override {
        const auto [a, b, c] = sides;
        // Формула Герона для сторон a >= b >= c с устойчивым порядком вычислений.
        return sqrt(a + (b + c)) * (sqrt(c - (a - b)) / 2)
            * sqrt(c + (a - b)) * (sqrt(a + (b - c)) / 2);
    }
    double perimeter() const override { return sides[0] + sides[1] + sides[2]; }
    void writeDimensions(ostream& out) const override {
        out << sides[0] << ' ' << sides[1] << ' ' << sides[2];
    }
};

// Фигуры разных типов храним в одном векторе.
class ShapeCollection {
    vector<unique_ptr<Shape>> items;

    // Проверяем, что в коллекции есть хотя бы одна фигура.
    void requireItems() const {
        if (items.empty())
            throw logic_error("Коллекция пуста");
    }

    // Общий поиск по заданному условию.
    template <typename Predicate>
    vector<const Shape*> find(Predicate matches) const {
        requireItems();
        // Возвращаем указатели, сами фигуры остаются в коллекции.
        vector<const Shape*> result;
        for (const auto& item : items) {
            if (matches(*item))
                result.push_back(item.get());
        }
        return result;
    }

public:
    const auto& getItems() const { return items; }

    // Передаём фигуру во владение коллекции.
    void add(unique_ptr<Shape> shape) {
        if (!shape)
            throw invalid_argument("Фигура отсутствует");
        items.push_back(move(shape));
    }

    // Удаляем фигуру по номеру в текущем списке.
    void remove(size_t position) {
        requireItems();
        if (position == 0 || position > items.size())
            throw out_of_range("Фигуры с таким номером нет");
        items.erase(items.begin() + static_cast<ptrdiff_t>(position - 1));
    }

    // При сортировке переставляем только указатели.
    void sortByArea() {
        requireItems();
        sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
            return a->area() < b->area();
        });
    }

    // Сортируем по возрастанию периметра.
    void sortByPerimeter() {
        requireItems();
        sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
            return a->perimeter() < b->perimeter();
        });
    }

    // Отбираем фигуры одного типа.
    vector<const Shape*> findByType(ShapeType type) const {
        return find([type](const Shape& shape) { return shape.type() == type; });
    }

    // Ищем по площади, включая обе границы.
    vector<const Shape*> findByArea(double minArea, double maxArea) const {
        if (minArea > maxArea)
            throw out_of_range("Минимальная площадь больше максимальной");
        return find([=](const Shape& shape) {
            double value = shape.area();
            // На границах диапазона учитываем погрешность округления.
            constexpr double tolerance = 8 * numeric_limits<double>::epsilon();
            return minArea - value <= minArea * tolerance
                && value - maxArea <= maxArea * tolerance;
        });
    }
};

// Создаём фигуру по типу и набору размеров.
unique_ptr<Shape> createShape(ShapeType type, const array<double, 3>& dimensions) {
    switch (type) {
    case ShapeType::circle: return make_unique<Circle>(dimensions[0]);
    case ShapeType::rectangle: return make_unique<Rectangle>(dimensions[0], dimensions[1]);
    case ShapeType::triangle: return make_unique<Triangle>(dimensions[0], dimensions[1], dimensions[2]);
    }
    throw invalid_argument("Неизвестный тип фигуры");
}

// Сколько размеров нужно прочитать для одной фигуры.
int dimensionCount(ShapeType type) {
    switch (type) {
    case ShapeType::circle: return 1;
    case ShapeType::rectangle: return 2;
    case ShapeType::triangle: return 3;
    }
    throw invalid_argument("Неизвестный тип фигуры");
}

// Сохраняем достаточно цифр, чтобы точно восстановить размеры.
void writeCollection(ostream& out, const ShapeCollection& collection) {
    out << "SHAPES 1 " << collection.getItems().size() << '\n'
        << setprecision(numeric_limits<double>::max_digits10);
    for (const auto& shape : collection.getItems()) {
        out << static_cast<int>(shape->type()) << ' ';
        shape->writeDimensions(out);
        out << '\n';
    }
}

// После заголовка читаем по одной фигуре в строке.
ShapeCollection readCollection(istream& in) {
    string line, magic, extra;
    if (!getline(in, line))
        throw runtime_error("В файле отсутствует заголовок");
    istringstream header(line);
    int version, count;
    if (!(header >> magic >> version >> count) || magic != "SHAPES" || version != 1
        || count < 0 || (header >> extra))
        throw runtime_error("Неверный заголовок файла фигур");

    ShapeCollection loaded;
    for (int i = 0; i < count; i++) {
        if (!getline(in, line))
            throw runtime_error("Запись фигуры отсутствует");
        istringstream record(line);
        int code;
        if (!(record >> code) || code < 1 || code > 3)
            throw runtime_error("Неизвестный тип фигуры в записи " + to_string(i + 1));
        auto type = static_cast<ShapeType>(code);
        array<double, 3> dimensions{};
        for (int j = 0; j < dimensionCount(type); j++) {
            if (!(record >> dimensions[j]))
                throw runtime_error("Неверный размер в записи " + to_string(i + 1));
        }
        if (record >> extra)
            throw runtime_error("Лишние данные в записи " + to_string(i + 1));
        try {
            loaded.add(createShape(type, dimensions));
        }
        catch (const out_of_range& error) {
            // Добавляем к ошибке номер записи из файла.
            throw runtime_error("Запись " + to_string(i + 1) + ": " + error.what());
        }
    }
    in >> ws;
    if (!in.eof() || in.bad())
        throw runtime_error("Лишние данные в конце файла или ошибка чтения");
    return loaded;
}

// Сначала сохраняем коллекцию во временный файл.
void saveCollection(const ShapeCollection& collection, const fs::path& path) {
    fs::path tempFolder = path;
    tempFolder += ".saving-" + to_string(random_device{}());
    error_code error;
    if (!fs::create_directory(tempFolder, error))
        throw runtime_error("Не удалось создать временную папку для записи");
    fs::path temp = tempFolder / "data.txt";
    try {
        ofstream out(temp);
        if (!out)
            throw runtime_error("Не удалось открыть файл на запись");
        writeCollection(out, collection);
        out.close();
        if (!out)
            throw runtime_error("Не удалось полностью записать данные");
        // Существующий файл заменяется только после успешной записи.
        fs::rename(temp, path, error);
        if (error)
            throw runtime_error("Не удалось заменить файл по указанному пути");
    }
    catch (...) {
        error_code ignored;
        fs::remove(temp, ignored);
        fs::remove(tempFolder, ignored);
        throw;
    }
    error_code ignored;
    fs::remove(tempFolder, ignored);
}

// Загружаем фигуры из выбранного файла.
void loadCollection(ShapeCollection& collection, const fs::path& path) {
    ifstream in(path);
    if (!in)
        throw runtime_error("Не удалось открыть файл с фигурами");
    // Повреждённый файл не изменяет текущую коллекцию.
    collection = readCollection(in);
}

// Размеры, площадь и периметр одной фигуры.
void printShape(const Shape& shape) {
    cout << typeName(shape.type()) << " | размеры: ";
    shape.writeDimensions(cout);
    cout << " | площадь: " << shape.area() << " | периметр: " << shape.perimeter() << '\n';
}

// Нумеруем фигуры в текущем порядке.
void printCollection(const ShapeCollection& collection) {
    const auto& items = collection.getItems();
    if (items.empty())
        throw logic_error("Коллекция пуста");
    for (size_t i = 0; i < items.size(); i++) {
        cout << i + 1 << ". ";
        printShape(*items[i]);
    }
}

// Выводим число совпадений и сами фигуры.
void printFound(const vector<const Shape*>& items) {
    cout << "Найдено фигур: " << items.size() << '\n';
    for (const Shape* item : items)
        printShape(*item);
}

// Читаем строку целиком, чтобы не потерять пробелы в пути.
string readLine(const char* prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line))
        throw runtime_error("Ввод закончился");
    return line;
}

// Повторяем ввод, пока не получим число в заданном диапазоне.
template <typename T>
T readNumber(const char* prompt, T minimum, T maximum) {
    while (true) {
        try {
            string line = readLine(prompt);
            size_t start = line.find_first_not_of(" \t\r");
            if (start == string::npos)
                throw invalid_argument("Введи число");
            const char* first = line.data() + start;
            const char* last = line.data() + line.find_last_not_of(" \t\r") + 1;
            T value{};
            // Проверяем, что после числа нет лишних символов.
            auto [end, error] = from_chars(first, last, value);
            if (error == errc::invalid_argument || end != last)
                throw invalid_argument("Введи число целиком");
            if (error == errc::result_out_of_range || !(value >= minimum && value <= maximum))
                throw out_of_range("Число вне допустимого диапазона");
            return value;
        }
        catch (const logic_error& error) {
            cerr << "Ошибка: " << error.what() << ". Повтори ввод.\n";
        }
    }
}

// Выбор типа фигуры по номеру из меню.
ShapeType readType() {
    return static_cast<ShapeType>(readNumber("Тип (1 – круг, 2 – прямоугольник, 3 – треугольник): ", 1, 3));
}

// При ошибке в размерах тип фигуры сохраняется.
unique_ptr<Shape> readShape() {
    ShapeType type = readType();
    double minLength = numeric_limits<double>::denorm_min();
    double maxLength = numeric_limits<double>::max();
    array<const char*, 3> prompts{"Первая сторона: ", "Вторая сторона: ", "Третья сторона: "};
    if (type == ShapeType::circle)
        prompts[0] = "Радиус: ";
    if (type == ShapeType::rectangle) {
        prompts[0] = "Ширина: ";
        prompts[1] = "Высота: ";
    }
    cout << "Дробные числа вводи через точку.\n";
    while (true) {
        array<double, 3> dimensions{};
        for (int i = 0; i < dimensionCount(type); i++)
            dimensions[i] = readNumber(prompts[i], minLength, maxLength);
        try {
            return createShape(type, dimensions);
        }
        catch (const out_of_range& error) {
            cerr << "Ошибка: " << error.what() << ". Повтори ввод размеров.\n";
        }
    }
}

// После ошибки записи можно выбрать другой файл.
void saveFromMenu(const ShapeCollection& collection) {
    while (true) {
        string filename = readLine("Файл для сохранения (Enter – отмена): ");
        if (filename.empty())
            return;
        try {
            saveCollection(collection, filename);
            cout << "Коллекция сохранена в " << filename << ".\n";
            return;
        }
        catch (const runtime_error& error) {
            cerr << "Ошибка сохранения: " << error.what() << ". Выбери другое имя файла.\n";
        }
    }
}

// Пример сортировки и поиска на четырёх фигурах.
void demo() {
    ShapeCollection collection;
    collection.add(make_unique<Triangle>(3, 4, 5));
    collection.add(make_unique<Rectangle>(1, 8));
    collection.add(make_unique<Circle>(2));
    collection.add(make_unique<Circle>(1));

    cout << "\n========== СОРТИРОВКА ПО ПЛОЩАДИ ==========\n";
    collection.sortByArea();
    printCollection(collection);
    cout << "\n========== СОРТИРОВКА ПО ПЕРИМЕТРУ ==========\n";
    collection.sortByPerimeter();
    printCollection(collection);

    cout << "\n========== ПОИСК КРУГОВ ==========\n";
    printFound(collection.findByType(ShapeType::circle));
    cout << "\n========== ПОИСК ПО ПЛОЩАДИ ОТ 6 ДО 8 ==========\n";
    printFound(collection.findByArea(6, 8));
}

// Меню для работы с коллекцией.
int main() {
    setlocale(LC_ALL, "");
    cout << setprecision(8);
    ShapeCollection collection;
    cout << "========== КОЛЛЕКЦИЯ ФИГУР ==========\n"
        << "1. Добавить фигуру\n2. Показать коллекцию\n3. Удалить фигуру\n"
        << "4. Сортировать по площади\n5. Сортировать по периметру\n"
        << "6. Найти по типу\n7. Найти по площади\n8. Сохранить\n9. Загрузить\n"
        << "10. Демонстрация\n0. Выход\n";

    while (true) {
        try {
            switch (readNumber("\nКоманда: ", 0, 10)) {
            case 0:
                return 0;
            case 1:
                collection.add(readShape());
                cout << "Фигура добавлена.\n";
                break;
            case 2:
                printCollection(collection);
                break;
            case 3: {
                int position = readNumber("Номер фигуры в списке: ", 1, numeric_limits<int>::max());
                collection.remove(static_cast<size_t>(position));
                cout << "Фигура удалена.\n";
                break;
            }
            case 4:
                collection.sortByArea();
                printCollection(collection);
                break;
            case 5:
                collection.sortByPerimeter();
                printCollection(collection);
                break;
            case 6:
                printFound(collection.findByType(readType()));
                break;
            case 7: {
                double maximum = numeric_limits<double>::max();
                double minArea = readNumber("Площадь от: ", 0.0, maximum);
                double maxArea = readNumber("Площадь до: ", minArea, maximum);
                printFound(collection.findByArea(minArea, maxArea));
                break;
            }
            case 8:
                saveFromMenu(collection);
                break;
            case 9: {
                string filename = readLine("Файл для загрузки (Enter – отмена): ");
                if (!filename.empty()) {
                    loadCollection(collection, filename);
                    cout << "Загружено фигур: " << collection.getItems().size() << '\n';
                }
                break;
            }
            case 10:
                demo();
                break;
            }
        }
        catch (const exception& error) {
            if (!cin)
                return cin.eof() ? 0 : 1;
            cerr << "Ошибка: " << error.what() << '\n';
        }
    }
}
```

## 6. Результаты работы

![Рисунок 2. Сортировка и поиск фигур](screenshots/output.png)

Команда 10 запустила демонстрацию на четырёх фигурах. Значения в таблице соответствуют выводу программы.

| Фигура | Площадь | Периметр | Место по площади | Место по периметру |
|---|---:|---:|---:|---:|
| Круг радиуса 1 | 3,1415927 | 6,2831853 | 1 | 1 |
| Треугольник со сторонами 3, 4 и 5 | 6 | 12 | 2 | 2 |
| Прямоугольник со сторонами 1 и 8 | 8 | 18 | 3 | 4 |
| Круг радиуса 2 | 12,566371 | 12,566371 | 4 | 3 |

Поиск по типу вывел два круга. Поиск по площади от 6 до 8 включительно нашёл треугольник и прямоугольник. Площади этих фигур совпадают с границами диапазона.

Программа собрана в Visual Studio 2022 на C++20 с параметрами `/W4 /WX`. В отдельных запусках проверены удаление, повторное сохранение, загрузка после перезапуска и пустой файл коллекции с корректным заголовком. Файл после повторной записи совпал с исходным побайтно. При попытке загрузить повреждённый файл текущий список фигур сохранился. Проверены нечисловой ввод, выход за диапазон, неверные стороны треугольника и невозможность записи по указанному пути.

## 7. Анализ использования исключений

| Ситуация | Тип исключения | Действие программы |
|---|---|---|
| Нечисловой ввод | `std::invalid_argument` | Повторяет запрос числа |
| Размер или команда вне допустимого диапазона | `std::out_of_range` | Повторяет запрос, при неверных сторонах треугольника повторяет ввод размеров |
| Удаление по номеру, которого нет в списке | `std::out_of_range` | Выводит сообщение и возвращается к меню |
| Просмотр, сортировка, поиск или удаление в пустой коллекции | `std::logic_error` | Сообщает, что коллекция пуста |
| Ошибка открытия или чтения файла | `std::runtime_error` | Выводит причину, текущая коллекция сохраняется |
| Ошибка записи или замены файла | `std::runtime_error` | Выводит причину и предлагает указать другое имя |

При ошибке проверки параметров фигуры в файле перехватывается `out_of_range` и создаётся `runtime_error` с номером записи. Это позволяет узнать, какая запись повредилась. Обработчик `catch (...)` при сохранении очищает временные файлы и повторно передаёт исходное исключение через `throw;`.

## 8. Ответы на контрольные вопросы

**1. Что такое сериализация? Для чего она нужна? –** Сериализация – преобразование состояния программы в представление, которое можно сохранить или передать. При десериализации по записанным данным восстанавливаются объекты. В проекте это позволяет продолжать работу с той же коллекцией фигур после перезапуска.

**2. Какие способы сериализации в C++ вы знаете? –** Поля объекта можно последовательно записывать в текстовом виде, например в собственном формате или JSON. В двоичном формате значения записываются в виде байтов по выбранным правилам. Библиотеки сериализации автоматизируют часть работы, включая описание полей и чтение. В данной программе используется текстовый формат с номером версии.

**3. В чём преимущества и недостатки текстовой сериализации? –** Текстовый файл читается обычным редактором, его удобно проверять и исправлять вручную. Текст обычно занимает больше места и требует преобразования строк в числа при чтении. Для сохранения вещественных значений необходимо выбрать достаточную точность записи.

**4. В чём преимущества и недостатки бинарной сериализации? –** Двоичные данные часто занимают меньше места и обходятся без преобразования чисел в строки. Их сложнее проверить вручную. Для переноса между платформами нужно явно задать размер полей, порядок байтов и версию формата. При восстановлении сложного объекта отдельно читаются его логические данные, включая содержимое строк и контейнеров.

**5. Что такое исключение? Для чего нужен механизм исключений? –** Исключение передаёт выполнение обработчику, когда операция не может продолжиться нормально. Ошибка может быть обнаружена внутри функции, а обработана на уровне вызова, где понятно, как продолжить работу. Например, функция загрузки сообщает о повреждённом файле, а меню показывает сообщение и даёт выбрать следующую команду.

**6. Какие конструкции используются для работы с исключениями (try, catch, throw)? –** В `try` помещают операции, которые могут завершиться исключением. `throw` возбуждает исключение, а `catch` обрабатывает подходящий тип. Внутри обработчика `throw;` передаёт исходное исключение дальше.

**7. В чём разница между catch (const std::exception& e) и catch (...)? –** Первый обработчик принимает стандартное исключение или объект производного класса и позволяет получить сообщение с помощью `what()`. Второй принимает исключение любого типа. Параметра в нём нет, поэтому сообщение через `what()` напрямую получить нельзя. В проекте такой обработчик используется для очистки временных файлов перед повторной передачей ошибки.

**8. Какие стандартные классы исключений вы знаете? –** `std::exception` – базовый класс стандартных исключений. `std::logic_error` охватывает логические ошибки, а `std::invalid_argument` и `std::out_of_range` описывают неверный аргумент и значение вне диапазона. `std::runtime_error` используется для ошибок, определяемых при выполнении. `std::bad_alloc` сообщает о невозможности выделить память.

**9. Как создать собственный класс исключения? –** Можно унаследоваться от подходящего стандартного класса и передать ему сообщение в конструкторе. Это позволяет перехватывать как конкретный тип ошибки, так и общий тип `std::exception`.

```cpp
class FileFormatError : public std::runtime_error {
public:
    explicit FileFormatError(const std::string& message)
        : std::runtime_error(message) {}
};
```

**10. Почему деструкторы не должны выбрасывать исключения? –** Деструкторы вызываются в том числе при раскрутке стека после ошибки. Если в этот момент наружу выйдет ещё одно исключение, программа может завершиться через `std::terminate()`. Выход исключения из деструктора с `noexcept` также вызывает завершение. Ошибки, которые пользователь должен увидеть, стоит обнаруживать при явном завершении операции, например после закрытия файла записи.

**11. Как обрабатывать ошибки ввода данных пользователем с помощью исключений? –** Удобно прочитать целую строку и проверить, что она целиком соответствует ожидаемому числу. Нечисловую строку можно отклонить через `invalid_argument`, а значение вне границ – через `out_of_range`. Обработчик печатает причину и повторяет запрос. В проекте чтение строки позволяет пропустить ошибочный ввод за один шаг.

**12. Как обрабатывать ошибки при работе с файлами с помощью исключений? –** Проверять открытие файла, считывание каждого поля и состояние потока после записи и закрытия. При ошибке передавать `runtime_error` с пояснением. При загрузке сначала заполнить временную коллекцию и перенести её в рабочую после всех проверок. При сохранении можно сначала записать временный файл и затем заменить прежний.

**13. Что такое RAII? Как он связан с исключениями? –** RAII связывает владение ресурсом с временем жизни объекта. Объект-владелец получает ресурс при создании или присваивании и освобождает его при уничтожении. При исключении локальные владельцы также уничтожаются, поэтому открытый поток закрывается, а `unique_ptr` удаляет принадлежащую ему фигуру.

**14. Как обрабатывать ошибки выделения памяти (std::bad_alloc)? –** `std::bad_alloc` можно перехватить по константной ссылке там, где программа может безопасно сообщить об ошибке, отменить загрузку, освободить временные данные или завершиться. В этой работе временные данные освобождаются владельцами по RAII, а обработчик меню выводит сообщение полученного стандартного исключения.

**15. В каких ситуациях в вашем проекте используются исключения? –** Они используются при нечисловом вводе, выходе за диапазон, неверной геометрии фигуры, попытке удалить отсутствующую фигуру или обратиться к пустой коллекции. Исключения также сообщают об ошибках открытия, чтения и записи файлов. Типы и действия программы перечислены в разделе 7.

## 9. Выводы

Я реализовал полиморфную коллекцию фигур на основе абстрактного класса `Shape` и трёх производных классов. Проверил сортировку по площади и периметру, поиск по типу и по диапазону площади. Для хранения и восстановления коллекции реализовал текстовый формат, а для ошибок ввода, доступа к коллекции и работы с файлами использовал исключения. Все операции доступны через консольное меню.

## 10. Ссылка на Git-репозиторий

[Репозиторий student-dsa-course](https://github.com/lostmoth/student-dsa-course)
