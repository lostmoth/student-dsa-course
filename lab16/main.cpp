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
