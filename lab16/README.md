# Лабораторная работа №16

## Титульный лист

**Дисциплина** – Алгоритмы и структуры данных  
**Тема** – Проектирование иерархии классов. Наследование и полиморфизм  
**Уровень** – продвинутый  
**Вариант** – 5  
**Студент** – Власенко Александр Андреевич  
**Группа** – ПИЖ-б-о-25-1  
**Год** – 2026

---

## 1. Цель работы

Освоить принципы объектно-ориентированного проектирования иерархий классов. Научиться использовать наследование для создания родственных типов. Освоить виртуальные методы и позднее связывание, изучить абстрактные классы и чисто виртуальные методы. Построить диаграмму классов UML и разработать проектное решение для выбранной предметной области.

## 2. Теоретическая часть

### 2.1. Наследование и абстрактный класс

Наследование позволяет описать общее поведение группы объектов в базовом классе. Производные классы получают его интерфейс и могут добавлять собственные методы или переопределять виртуальные. Например, стандарт, комфорт и люкс относятся к общему типу номера. Каждый хранит номер комнаты и предоставляет цену за ночь.

При открытом наследовании объект производного класса можно использовать через ссылку или указатель на базовый класс. Так выражается отношение «является разновидностью». При наследовании с `protected` открытые и защищённые члены базового класса становятся защищёнными, а при наследовании с `private` – закрытыми. Закрытые члены базового класса доступны косвенно через его методы.

Чисто виртуальный метод объявляется с `= 0`. Класс с таким методом абстрактен. Через него можно обращаться к производному объекту, который реализует все чисто виртуальные методы. В работе роль такого класса выполняет `Room`.

### 2.2. Полиморфизм и управление объектами

Позднее связывание выбирает реализацию виртуального метода по фактическому типу объекта во время выполнения. Например, при вызове `nightlyRate()` через ссылку `const Room&` для объекта `ComfortRoom` вернётся 4500. Спецификатор `override` позволяет компилятору проверить, что объявление действительно переопределяет виртуальный метод базового класса.

Отель хранит номера в `vector<unique_ptr<Room>>`. Каждый указатель владеет одним объектом. При удалении через указатель на базовый класс виртуальный деструктор обеспечивает вызов деструктора производного объекта, затем базовой части. Объекты освобождаются при уничтожении владельца.

### 2.3. Паттерн «Стратегия» и сериализация

Паттерн «Стратегия» отделяет взаимозаменяемые алгоритмы от объекта, который их использует. В данной программе `PricingStrategy` определяет общий метод расчёта скидки. `RegularPricing` возвращает нулевую скидку, а `LongStayPricing` рассчитывает скидку на проживание при сроке от семи ночей. Функция `pricingFor()` выбирает стратегию по номеру тарифа. Функция-фабрика `createRoom()` создаёт конкретный тип номера по коду.

Сериализация переводит состояние программы в формат, пригодный для сохранения. В файл записываются коды типов номеров и условия бронирований. При загрузке по коду типа создаётся нужный производный объект. Загрузка сначала проверяет все данные во временном объекте отеля. После успешного чтения файла этот объект заменяет текущие данные.

## 3. Постановка задачи

Разработать мини-систему управления отелем. В программе должны быть учёт номеров, бронирование, добавление услуг, расчёт стоимости, консольное меню, сохранение и загрузка данных. Вариант предусматривает применение наследования, полиморфизма и паттернов проектирования.

Реализованы три типа номеров с ценой 3000, 4500 или 6500 рублей за ночь. Для брони сохраняются номер комнаты, имя гостя, даты заезда и выезда, код тарифа, количества услуг и статус. Даты вводятся в формате `ГГГГ-ММ-ДД`. Ночи считаются от даты заезда до даты выезда и включают ночь перед выездом. Два бронирования одного номера могут граничить датой выезда и следующего заезда.

При оформлении выезда программа печатает счёт и закрывает бронь. Закрытая бронь хранится в истории вместе с исходным периодом. Обычный тариф оплачивается по полной цене, а тариф длительного проживания даёт скидку 10% на проживание от семи ночей. Завтрак, трансфер и прачечная включаются в счёт отдельно.

## 4. Диаграмма классов UML

![Рисунок 1. Диаграмма классов системы отеля](uml.png)

Пустые треугольники направлены от производных классов к абстрактным базовым классам. Закрашенные ромбы показывают владение номерами и записями о бронировании со стороны `Hotel`. Пунктирная стрелка обозначает зависимость от `PricingStrategy`. Отель вызывает стратегию при расчёте счёта через общий интерфейс.

## 5. Листинг программы

```cpp
#include <algorithm>
#include <array>
#include <chrono>
#include <clocale>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
namespace fs = filesystem;
using Date = chrono::sys_days;
using Money = long long;

// Базовый класс для всех типов номеров.
class Room {
    int number;

public:
    explicit Room(int number) : number(number) {}
    virtual ~Room() = default;

    int getNumber() const { return number; }
    virtual int type() const = 0;
    virtual const char* name() const = 0;
    virtual Money nightlyRate() const = 0;
};

// Стандартный номер.
class StandardRoom : public Room {
public:
    explicit StandardRoom(int number) : Room(number) {}

    int type() const override { return 1; }
    const char* name() const override { return "Стандарт"; }
    Money nightlyRate() const override { return 3000; }
};

// Номер повышенного комфорта.
class ComfortRoom : public Room {
public:
    explicit ComfortRoom(int number) : Room(number) {}

    int type() const override { return 2; }
    const char* name() const override { return "Комфорт"; }
    Money nightlyRate() const override { return 4500; }
};

// Номер категории люкс.
class SuiteRoom : public Room {
public:
    explicit SuiteRoom(int number) : Room(number) {}

    int type() const override { return 3; }
    const char* name() const override { return "Люкс"; }
    Money nightlyRate() const override { return 6500; }
};

// По коду типа выбираем класс номера.
unique_ptr<Room> createRoom(int type, int number) {
    switch (type) {
    case 1: return make_unique<StandardRoom>(number);
    case 2: return make_unique<ComfortRoom>(number);
    case 3: return make_unique<SuiteRoom>(number);
    default: throw invalid_argument("Неизвестный тип номера");
    }
}

// У каждого тарифа свой расчёт скидки.
class PricingStrategy {
public:
    virtual ~PricingStrategy() = default;
    virtual Money discount(Money lodging, int nights) const = 0;
};

// Обычный тариф без скидки.
class RegularPricing : public PricingStrategy {
public:
    Money discount(Money, int) const override { return 0; }
};

// Скидка 10% при проживании от семи ночей.
class LongStayPricing : public PricingStrategy {
public:
    Money discount(Money lodging, int nights) const override {
        return nights >= 7 ? lodging / 10 : 0;
    }
};

// Для каждого тарифа достаточно одного объекта.
const PricingStrategy& pricingFor(int plan) {
    static const RegularPricing regular;
    static const LongStayPricing longStay;
    switch (plan) {
    case 1: return regular;
    case 2: return longStay;
    default: throw invalid_argument("Неизвестный тариф");
    }
}

// Название услуги и цена за единицу.
struct Service {
    const char* name;
    Money price;
};

constexpr array<Service, 3> services{{
    {"Завтрак", 500},
    {"Трансфер", 1500},
    {"Прачечная", 400}
}};

// Разбираем дату в формате ГГГГ-ММ-ДД.
Date parseDate(const string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-' ||
        text.find_first_not_of("0123456789-") != string::npos ||
        count(text.begin(), text.end(), '-') != 2)
        throw invalid_argument("Введи дату в формате ГГГГ-ММ-ДД");

    int year = stoi(text.substr(0, 4));
    unsigned month = static_cast<unsigned>(stoi(text.substr(5, 2)));
    unsigned day = static_cast<unsigned>(stoi(text.substr(8, 2)));
    chrono::year_month_day date{chrono::year{year}, chrono::month{month}, chrono::day{day}};
    // Проверяем, есть ли такая дата в календаре.
    if (year == 0 || !date.ok())
        throw invalid_argument("Такой даты в календаре нет");
    return Date{date};
}

// Дополняем месяц и день нулями слева.
string formatDate(Date value) {
    chrono::year_month_day date{value};
    ostringstream out;
    out << setfill('0') << setw(4) << int(date.year()) << '-'
        << setw(2) << unsigned(date.month()) << '-' << setw(2) << unsigned(date.day());
    return out.str();
}

// Данные о проживании и заказанных услугах.
struct Booking {
    int roomNumber;
    string guest;
    Date checkIn;
    Date checkOut;
    int plan;
    array<int, services.size()> quantities{};
    bool closed = false;
};

// Счёт за проживание с учётом скидки и услуг.
struct Bill {
    int nights;
    Money lodging;
    Money discount;
    Money extras;

    Money total() const { return lodging - discount + extras; }
};

// Учёт номеров и бронирований отеля.
class Hotel {
    vector<unique_ptr<Room>> rooms;
    vector<Booking> bookings;

    // Ищем комнату по её номеру.
    const Room& getRoom(int number) const {
        for (const auto& room : rooms) {
            if (room->getNumber() == number)
                return *room;
        }
        throw invalid_argument("Номер не найден");
    }

    // Получаем ссылку для изменения брони.
    Booking& editBooking(int id) {
        getBooking(id);
        return bookings[id - 1];
    }

public:
    const auto& getRooms() const { return rooms; }
    const auto& getBookings() const { return bookings; }

    // Просмотр брони по её номеру.
    const Booking& getBooking(int id) const {
        // Нумерация броней начинается с единицы.
        if (id <= 0 || static_cast<size_t>(id) > bookings.size())
            throw invalid_argument("Бронь не найдена");
        return bookings[id - 1];
    }

    // Проверяем, что комнаты с таким номером ещё нет.
    void addRoom(int number, int type) {
        if (number <= 0)
            throw invalid_argument("Номер должен быть положительным");
        for (const auto& room : rooms) {
            if (room->getNumber() == number)
                throw invalid_argument("Этот номер уже существует");
        }
        rooms.push_back(createRoom(type, number));
    }

    // Создаём бронь и возвращаем её номер.
    int book(int number, const string& guest, Date checkIn, Date checkOut, int plan) {
        getRoom(number);
        pricingFor(plan);
        if (guest.find_first_not_of(" \t") == string::npos ||
            guest.find_first_of("\r\n") != string::npos)
            throw invalid_argument("Укажи имя гостя одной строкой");
        if (checkOut <= checkIn)
            throw invalid_argument("Дата выезда должна быть позже даты заезда");

        // День выезда может быть днём заезда следующего гостя.
        for (const Booking& existing : bookings) {
            if (existing.roomNumber == number &&
                checkIn < existing.checkOut && existing.checkIn < checkOut)
                throw invalid_argument("Номер занят в выбранные даты");
        }
        if (bookings.size() == static_cast<size_t>(numeric_limits<int>::max()))
            throw length_error("Слишком много бронирований");
        bookings.push_back({number, guest, checkIn, checkOut, plan});
        return static_cast<int>(bookings.size());
    }

    // Повторные заказы одной услуги суммируем.
    void addService(int id, int service, int quantity) {
        Booking& booking = editBooking(id);
        if (booking.closed)
            throw invalid_argument("Бронь уже закрыта");
        if (service <= 0 || static_cast<size_t>(service) > services.size() || quantity <= 0)
            throw invalid_argument("Нужны номер услуги и положительное количество");
        int& current = booking.quantities[service - 1];
        if (quantity > numeric_limits<int>::max() - current)
            throw overflow_error("Слишком большое количество услуг");
        current += quantity;
    }

    // Считаем стоимость без закрытия брони.
    Bill bill(int id) const {
        const Booking& booking = getBooking(id);
        int nights = static_cast<int>((booking.checkOut - booking.checkIn).count());
        Money lodging = getRoom(booking.roomNumber).nightlyRate() * nights;
        Money discount = pricingFor(booking.plan).discount(lodging, nights);
        // На услуги скидка не действует.
        Money extras = 0;
        for (size_t i = 0; i < services.size(); i++)
            extras += services[i].price * booking.quantities[i];
        return {nights, lodging, discount, extras};
    }

    // При выезде закрываем бронь и выдаём счёт.
    Bill checkout(int id) {
        Booking& booking = editBooking(id);
        if (booking.closed)
            throw invalid_argument("Бронь уже закрыта");
        Bill result = bill(id);
        booking.closed = true;
        return result;
    }
};

// Номера записываем перед бронями, чтобы загрузить их первыми.
void writeState(ostream& out, const Hotel& hotel) {
    out << "HOTEL 1\n" << hotel.getRooms().size() << '\n';
    for (const auto& room : hotel.getRooms())
        out << room->getNumber() << ' ' << room->type() << '\n';

    out << hotel.getBookings().size() << '\n';
    for (const Booking& booking : hotel.getBookings()) {
        out << booking.roomNumber << ' ' << quoted(booking.guest) << ' '
            << formatDate(booking.checkIn) << ' ' << formatDate(booking.checkOut) << ' '
            << booking.plan << ' ' << booking.closed;
        for (int quantity : booking.quantities)
            out << ' ' << quantity;
        out << '\n';
    }
}

// Восстанавливаем номера, брони и услуги из потока.
Hotel readState(istream& in) {
    string header;
    int version, count;
    if (!(in >> header >> version >> count) || header != "HOTEL" || version != 1 || count < 0)
        throw runtime_error("Неверный заголовок файла отеля");

    Hotel loaded;
    for (int i = 0; i < count; i++) {
        int number, type;
        if (!(in >> number >> type))
            throw runtime_error("Повреждены данные номера");
        loaded.addRoom(number, type);
    }

    if (!(in >> count) || count < 0)
        throw runtime_error("Неверное количество бронирований");
    for (int i = 0; i < count; i++) {
        int number, plan;
        bool closed;
        string guest, arrival, departure;
        if (!(in >> number >> quoted(guest) >> arrival >> departure >> plan >> closed))
            throw runtime_error("Повреждены данные бронирования");
        // При загрузке проверяем бронь так же, как при вводе.
        int id = loaded.book(number, guest, parseDate(arrival), parseDate(departure), plan);
        for (size_t j = 0; j < services.size(); j++) {
            int quantity;
            if (!(in >> quantity) || quantity < 0)
                throw runtime_error("Повреждены данные услуги");
            if (quantity > 0)
                loaded.addService(id, static_cast<int>(j) + 1, quantity);
        }
        if (closed)
            loaded.checkout(id);
    }
    in >> ws;
    if (!in.eof() || in.bad())
        throw runtime_error("Лишние данные в файле отеля");
    return loaded;
}

// Сначала записываем данные во временный файл.
void saveHotel(const Hotel& hotel, const fs::path& path) {
    fs::path tempFolder = path;
    tempFolder += ".saving-" + to_string(random_device{}());
    if (!fs::create_directory(tempFolder))
        throw runtime_error("Не удалось создать временную папку");
    fs::path temp = tempFolder / "data.txt";
    try {
        ofstream out(temp, ios::binary);
        if (!out)
            throw runtime_error("Не удалось открыть файл на запись");
        writeState(out, hotel);
        out.close();
        if (!out)
            throw runtime_error("Не удалось полностью записать данные");
        // Готовый файл заменяет предыдущую копию только после успешной записи.
        fs::rename(temp, path);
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

// Загружаем состояние отеля из файла.
void loadHotel(Hotel& hotel, const fs::path& path) {
    ifstream in(path, ios::binary);
    if (!in)
        throw runtime_error("Файл отеля не найден");
    // Текущие данные заменяются только после проверки всего файла.
    hotel = readState(in);
}

// Список номеров с ценой за ночь.
void printRooms(const Hotel& hotel) {
    if (hotel.getRooms().empty())
        cout << "Номеров пока нет.\n";
    for (const auto& room : hotel.getRooms()) {
        cout << "№ " << room->getNumber() << " | " << room->name()
            << " | " << room->nightlyRate() << " руб./ночь\n";
    }
}

// Показываем открытые и закрытые брони.
void printBookings(const Hotel& hotel) {
    if (hotel.getBookings().empty())
        cout << "Бронирований пока нет.\n";
    size_t id = 0;
    for (const Booking& booking : hotel.getBookings()) {
        cout << "Бронь № " << ++id << " | номер " << booking.roomNumber << " | " << booking.guest
            << " | " << formatDate(booking.checkIn) << " – " << formatDate(booking.checkOut)
            << " | " << (booking.closed ? "закрыта" : "открыта") << '\n';
    }
}

// Показываем стоимость проживания и заказанные услуги.
void printBill(const Hotel& hotel, int id, const Bill& bill) {
    const Booking& booking = hotel.getBooking(id);
    cout << "Счёт по брони № " << id << " | " << booking.guest << '\n';
    cout << "Ночей: " << bill.nights << " | Проживание: " << bill.lodging << " руб.\n";
    cout << "Скидка на проживание: " << bill.discount << " руб.\n";
    for (size_t i = 0; i < services.size(); i++) {
        if (booking.quantities[i] > 0)
            cout << services[i].name << " × " << booking.quantities[i] << '\n';
    }
    cout << "Услуги: " << bill.extras << " руб. | Итого: " << bill.total() << " руб.\n";
}

// Читаем строку целиком, включая пробелы.
string readLine(const char* prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line))
        throw runtime_error("Ввод закончился");
    return line;
}

// Принимаем одно целое число за раз.
int readInt(const char* prompt) {
    istringstream input(readLine(prompt));
    int value;
    char extra;
    if (!(input >> value) || (input >> extra))
        throw invalid_argument("Ожидалось одно целое число");
    return value;
}

// Пример бронирования на неделю без изменения основных данных.
void demo() {
    Hotel hotel;
    hotel.addRoom(101, 1);
    hotel.addRoom(205, 2);
    hotel.addRoom(301, 3);
    printRooms(hotel);
    Date start = parseDate("2026-12-20");
    Date end = parseDate("2026-12-27");
    int id = hotel.book(205, "Анна", start, end, 2);
    hotel.addService(id, 1, 2);
    hotel.addService(id, 2, 1);
    printBookings(hotel);
    printBill(hotel, id, hotel.checkout(id));
    printBookings(hotel);
}

// Меню управления отелем.
int main() {
    setlocale(LC_ALL, "");
    Hotel hotel;
    const fs::path file = "hotel.txt";
    cout << "========== УПРАВЛЕНИЕ ОТЕЛЕМ ==========\n";
    cout << "1. Номера\n2. Добавить номер\n3. Забронировать\n4. Добавить услугу\n"
        << "5. Показать счёт\n6. Оформить выезд\n7. Бронирования\n"
        << "8. Сохранить\n9. Загрузить\n10. Демонстрация\n0. Выход\n";

    while (true) {
        try {
            switch (readInt("\nКоманда: ")) {
            case 0:
                return 0;
            case 1:
                printRooms(hotel);
                break;
            case 2: {
                int number = readInt("Номер комнаты: ");
                int type = readInt("Тип (1 – стандарт, 2 – комфорт, 3 – люкс): ");
                hotel.addRoom(number, type);
                cout << "Номер добавлен.\n";
                break;
            }
            case 3: {
                int number = readInt("Номер комнаты: ");
                string guest = readLine("Имя гостя: ");
                Date checkIn = parseDate(readLine("Заезд (ГГГГ-ММ-ДД): "));
                Date checkOut = parseDate(readLine("Выезд (ГГГГ-ММ-ДД): "));
                int plan = readInt("Тариф (1 – обычный, 2 – скидка 10% от 7 ночей): ");
                int id = hotel.book(number, guest, checkIn, checkOut, plan);
                cout << "Создана бронь № " << id << ".\n";
                break;
            }
            case 4: {
                int id = readInt("Номер брони: ");
                for (size_t i = 0; i < services.size(); i++)
                    cout << i + 1 << ". " << services[i].name << " – " << services[i].price << " руб.\n";
                int service = readInt("Номер услуги: ");
                int count = readInt("Количество: ");
                hotel.addService(id, service, count);
                cout << "Услуга добавлена.\n";
                break;
            }
            case 5: {
                int id = readInt("Номер брони: ");
                printBill(hotel, id, hotel.bill(id));
                break;
            }
            case 6: {
                int id = readInt("Номер брони: ");
                printBill(hotel, id, hotel.checkout(id));
                cout << "Бронь закрыта.\n";
                break;
            }
            case 7:
                printBookings(hotel);
                break;
            case 8:
                saveHotel(hotel, file);
                cout << "Данные сохранены в hotel.txt.\n";
                break;
            case 9:
                loadHotel(hotel, file);
                cout << "Данные загружены из hotel.txt.\n";
                break;
            case 10:
                demo();
                break;
            default:
                cout << "Неизвестная команда.\n";
            }
        }
        catch (const exception& error) {
            if (cin.eof())
                return 0;
            cerr << "Ошибка: " << error.what() << '\n';
        }
    }
}
```

## 6. Результаты работы

![Рисунок 2. Демонстрация учёта номеров, бронирования, услуг и расчёта](screenshots/output.png)

После выбора команды `10` программа вывела три номера. В демонстрации создана бронь № 1 на номер 205 «Комфорт» для Анны с 20 по 27 декабря 2026 года. Гость остановился на семь ночей. В счёт включены два завтрака и один трансфер.

| Позиция счёта | Расчёт | Сумма, руб. |
|---|---|---:|
| Проживание | 7 × 4500 | 31 500 |
| Скидка на проживание | 10% от 31 500 | 3150 |
| Завтраки | 2 × 500 | 1000 |
| Трансфер | 1 × 1500 | 1500 |
| Итого | 31 500 − 3150 + 1000 + 1500 | **30 850** |

При выезде статус изменился с «открыта» на «закрыта». На снимке консоль отобразила знак умножения в строках услуг как `?`. Количества услуг и итог счёта видны в выводе.

В отдельном запуске проверены ручное добавление номеров, запрет пересекающихся бронирований и разрешение соседних периодов. После повторного сохранения и перезапуска из `hotel.txt` восстановлены бронирования, статусы и суммы счетов. Проверено, что ошибка чтения повреждённого файла сохраняет данные текущего отеля. Дополнительно проверены неверная дата, високосный день, повторный номер, неизвестная услуга и изменение закрытой брони. Программа собрана в Visual Studio 2022 с C++20 и `/W4 /WX`.

## 7. Ответы на контрольные вопросы

**1. Что такое наследование? Какие виды наследования есть в C++? –** Наследование позволяет объявить производный класс на основе базового. Производный объект включает базовую часть, может использовать доступные члены базового класса и добавлять своё поведение. В C++ указатели доступа при наследовании – `public`, `protected` и `private`. Они определяют доступность унаследованных открытых и защищённых членов и возможность преобразования к базовому типу. C++ также допускает наследование от нескольких базовых классов.

**2. Что такое открытое (public) наследование? Какое отношение оно реализует? –** При открытом наследовании открытые члены базового класса остаются открытыми, защищённые – защищёнными. Объект производного класса можно передать туда, где ожидается указатель или ссылка на базовый класс. Это отношение «является разновидностью» (is a). Например, `ComfortRoom` является разновидностью `Room`.

**3. Что такое виртуальный метод? Для чего он нужен? –** Виртуальный метод объявляется с `virtual` и допускает переопределение в производном классе. При обычном вызове через указатель или ссылку на базовый класс реализация выбирается по фактическому типу объекта. Так один цикл может обрабатывать разные виды номеров через `Room` и получать нужную цену за ночь.

**4. Что такое чисто виртуальный метод и абстрактный класс? –** Чисто виртуальный метод обозначается `= 0`. Класс, в котором остаётся хотя бы один чисто виртуальный метод, является абстрактным. Для создания объекта производного класса требуется предоставить реализации всех таких методов. Абстрактный класс можно использовать как тип ссылки или указателя на конкретный объект.

```cpp
virtual Money nightlyRate() const = 0;
```

**5. Почему деструктор базового класса должен быть виртуальным? –** Виртуальный деструктор нужен, когда производный объект уничтожают через указатель на базовый класс. Без него обычное удаление таким способом приводит к неопределённому поведению. В программе `unique_ptr<Room>` удаляет объект через базовый указатель, поэтому у `Room` объявлен виртуальный деструктор.

**6. Что такое позднее связывание (динамический полиморфизм)? –** При позднем связывании реализация виртуального метода выбирается во время выполнения по динамическому типу объекта. Например, ссылка типа `Room&` может ссылаться на `StandardRoom` или `SuiteRoom`. Один вызов `nightlyRate()` даст разную цену в зависимости от того, какой объект находится за ссылкой.

**7. Как переопределить метод в производном классе? Что такое override? –** В производном классе объявляют метод, соответствующий виртуальному методу базового класса по имени, параметрам и квалификаторам. Спецификатор `override` требует от компилятора проверить переопределение. Например, забытый `const` в данном случае приведёт к ошибке компиляции.

```cpp
Money nightlyRate() const override {
    return 4500;
}
```

**8. Что такое RTTI? Как работает dynamic_cast? –** RTTI означает информацию о типах во время выполнения. Для полиморфных классов `dynamic_cast` проверяет, можно ли обращаться к объекту через указанный производный тип. Если преобразование указателя невозможно, результатом будет `nullptr`. Если невозможно преобразовать ссылку, выбрасывается `std::bad_cast`. Например, следующий указатель будет действителен только при обращении к объекту типа `SuiteRoom` или его наследнику.

```cpp
const SuiteRoom* suite = dynamic_cast<const SuiteRoom*>(&room);
```

**9. Как вызвать метод базового класса из производного? –** Имя метода квалифицируют именем базового класса с помощью `::`. Внутри метода класса `ComfortRoom` вызов выглядит так. Явная квалификация выбирает реализацию указанного класса, в том числе для виртуального метода.

```cpp
int number = Room::getNumber();
```

**10. Что такое диаграмма классов UML? Какие основные элементы? –** Это схема структуры классов и отношений между ними. Класс изображается блоком с именем, полями и методами. Символы `+` и `−` обозначают открытый и закрытый доступ. Пустой треугольник показывает наследование, пустой ромб – агрегацию, закрашенный – композицию, а пунктирная стрелка – зависимость. Кратность показывает, сколько объектов может участвовать в связи, например `0..*` номеров у одного объекта отеля.

**11. Что такое паттерн «Стратегия»? Где он применяется? –** «Стратегия» определяет общий интерфейс для нескольких алгоритмов, каждый из которых реализован отдельно. Клиент выбирает алгоритм и вызывает его через интерфейс. Это подходит для расчёта тарифов, сортировки или других задач с несколькими взаимозаменяемыми способами вычисления. В данной работе через `PricingStrategy` выбирается обычный расчёт или скидка за длительное проживание.

**12. Что такое виртуальный деструктор? Почему он важен? –** Это деструктор, объявленный с `virtual`. Он позволяет корректно уничтожать производный объект через указатель на базовый класс. Вызов начинается с деструктора производного класса, затем уничтожается базовая часть. Таким образом освобождаются ресурсы, принадлежащие обеим частям объекта.

```cpp
virtual ~Room() = default;
```

## 8. Выводы

Я построил иерархию номеров с абстрактным классом `Room` и тремя производными типами. Использовал виртуальные методы для получения названия, кода типа и стоимости номера через общий интерфейс. Для скидок реализовал паттерн «Стратегия» и отразил структуру системы на диаграмме UML.

Программа зарегистрировала бронь, добавила услуги и рассчитала итоговую стоимость 30 850 рублей. Я проверил ограничения по датам, закрытие брони и восстановление данных из текстового файла после перезапуска.

## 9. Ссылка на Git-репозиторий

[Репозиторий student-dsa-course](https://github.com/lostmoth/student-dsa-course)
