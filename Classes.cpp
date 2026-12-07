// Classes.cpp - реализация классов предметной области
#include "Classes.h"
#include <cctype>
#include <cstdlib>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>     // _getch() - чтение символа без вывода на экран
#endif

namespace Delivery {

    //==================== управление цветами консоли ====================

    static int g_bgColor = CLR_BLACK;
    static int g_textColor = CLR_WHITE;

    static void applyConsoleAttr(int bg, int fg) {
#ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            WORD attr = (WORD)(((bg & 0x0F) << 4) | (fg & 0x0F));
            SetConsoleTextAttribute(hOut, attr);
        }
#else
        static const int ansiFg[16] = { 30, 34, 32, 36, 31, 35, 33, 37, 90, 94, 92, 96, 91, 95, 93, 97 };
        static const int ansiBg[16] = { 40, 44, 42, 46, 41, 45, 43, 47, 100, 104, 102, 106, 101, 105, 103, 107 };
        cout << "\033[" << ansiBg[bg & 0x0F] << ";" << ansiFg[fg & 0x0F] << "m" << flush;
#endif
    }

    void initConsoleColors() {
        applyConsoleAttr(g_bgColor, g_textColor);
    }

    int getBgColor() {
        return g_bgColor;
    }

    int getTextColor() {
        return g_textColor;
    }

    void clearConsoleScreen() {
#ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            CONSOLE_SCREEN_BUFFER_INFO csbi;
            if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
                DWORD cellCount = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;
                DWORD count = 0;
                COORD homeCoords = { 0, 0 };
                WORD attr = (WORD)(((g_bgColor & 0x0F) << 4) | (g_textColor & 0x0F));
                FillConsoleOutputCharacterA(hOut, ' ', cellCount, homeCoords, &count);
                FillConsoleOutputAttribute(hOut, attr, cellCount, homeCoords, &count);
                SetConsoleCursorPosition(hOut, homeCoords);
                SetConsoleTextAttribute(hOut, attr);
                return;
            }
        }
        system("cls");
#else
        applyConsoleAttr(g_bgColor, g_textColor);
        cout << "\033[2J\033[H" << flush;
#endif
    }

    bool setThemeColors(int newBg, int newText) {
        if (newBg < 0 || newBg > 15 || newText < 0 || newText > 15)
            return false;
        if (newBg == newText)
            return false;
        g_bgColor = newBg;
        g_textColor = newText;
        applyConsoleAttr(g_bgColor, g_textColor);
        clearConsoleScreen();
        return true;
    }

    void resetThemeColors() {
        g_bgColor = CLR_BLACK;
        g_textColor = CLR_WHITE;
        applyConsoleAttr(g_bgColor, g_textColor);
        clearConsoleScreen();
    }

    void setTempColor(int fg) {
        int actualFg = fg & 0x0F;
        // если выбранный акцентный цвет совпадает с фоном, оставляем основной цвет текста
        if (actualFg == g_bgColor)
            actualFg = g_textColor;
        applyConsoleAttr(g_bgColor, actualFg);
    }

    void restoreDefaultColor() {
        applyConsoleAttr(g_bgColor, g_textColor);
    }

    void printSuccess(const string& msg) {
        setTempColor(CLR_GREEN);
        cout << "[OK] " << msg << "\n";
        restoreDefaultColor();
    }

    void printError(const string& msg) {
        setTempColor(CLR_RED);
        cout << "[!] " << msg << "\n";
        restoreDefaultColor();
    }

    void printWarning(const string& msg) {
        setTempColor(CLR_YELLOW);
        cout << "[*] " << msg << "\n";
        restoreDefaultColor();
    }

    void printInfo(const string& msg) {
        setTempColor(CLR_CYAN);
        cout << msg << "\n";
        restoreDefaultColor();
    }

    void printDivider(int width, char ch) {
        setTempColor(CLR_DARK_GRAY);
        cout << "+" << string(width - 2, ch) << "+\n";
        restoreDefaultColor();
    }

    void printBoxHeader(const string& title, int width) {
        int inner = width - 2;
        int padLeft = (inner - (int)title.size()) / 2;
        if (padLeft < 1) padLeft = 1;
        int padRight = inner - padLeft - (int)title.size();
        if (padRight < 0) padRight = 0;

        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << "+" << string(inner, '=') << "+\n";
        cout << "|";
        setTempColor(CLR_YELLOW);
        cout << string(padLeft, ' ') << title << string(padRight, ' ');
        setTempColor(CLR_CYAN);
        cout << "|\n";
        cout << "+" << string(inner, '=') << "+\n";
        restoreDefaultColor();
    }

    //==================== вспомогательные функции ====================

    const string DISTRICTS[DISTRICT_COUNT] = {
         "Центральный", "Советский", "Первомайский", "Партизанский", "Заводской",
         "Ленинский", "Октябрьский", "Московский", "Фрунзенский"
    };

    bool isDistrict(const string& name) {
        for (int i = 0; i < DISTRICT_COUNT; i++)
            if (DISTRICTS[i] == name)
                return true;
        return false;
    }

    vector<string> split(const string& line, char separator) {
        vector<string> fields;
        istringstream instr(line);    // строковый поток 
        string field;
        while (getline(instr, field, separator))
            fields.push_back(field);
        return fields;
    }

    string toLower(string text) {
        for (size_t i = 0; i < text.size(); i++)
            text[i] = (char)tolower((unsigned char)text[i]);
        return text;
    }

    bool isValidPhone(const string& phone) {
        if (phone.size() != 13 || phone.substr(0, 4) != "+375")
            return false;
        for (size_t i = 4; i < phone.size(); i++)
            if (!isdigit((unsigned char)phone[i]))
                return false;
        return true;
    }

    string inputString(const string& prompt) {
        string text;
        while (true) {
            setTempColor(CLR_CYAN);
            cout << prompt;
            restoreDefaultColor();

            getline(cin, text);
            if (cin.eof()) exit(0);

            bool onlySpaces = true;
            for (size_t i = 0; i < text.size(); i++) {
                if (!isspace((unsigned char)text[i])) {
                    onlySpaces = false;
                    break;
                }
            }

            if (text.empty() || onlySpaces)
                printError("Ошибка! Строка не может быть пустой.");
            else if (text.find(';') != string::npos || text.find(',') != string::npos)
                printError("Ошибка! Нельзя использовать символы ';' и ','.");
            else
                return text;
        }
    }

    // ввод пароля: вместо символов на экране выводятся звёздочки
    string inputPassword(const string& prompt) {
        setTempColor(CLR_CYAN);
        cout << prompt;
        restoreDefaultColor();

        string password;
#ifdef _WIN32
        int ch;
        while ((ch = _getch()) != '\r') {        // Enter
            if (ch == 0 || ch == 224) {         // стрелки и функциональные клавиши
                _getch();
                continue;
            }
            if (ch == '\b') {                   // Backspace - стереть последний символ
                if (!password.empty()) {
                    password.erase(password.size() - 1);
                    cout << "\b \b";
                }
            }
            else {
                password += (char)ch;
                cout << '*';
            }
        }
#else
        // macOS / Linux: отключаем отображение символов и построчный ввод в терминале
        system("stty -echo -icanon 2>/dev/null");
        char ch;
        while (cin.get(ch) && ch != '\n') {
            if (ch == 127 || ch == '\b') {
                if (!password.empty()) {
                    password.erase(password.size() - 1);
                    cout << "\b \b" << flush;
                }
            }
            else {
                password += ch;
                cout << '*' << flush;
            }
        }
        system("stty echo icanon 2>/dev/null");
        if (cin.eof()) exit(0);
#endif
        cout << endl;
        return password;
    }

    string formatTime(time_t moment, bool withDate) {
        if (moment == 0)
            return "-";
        tm parts;
#ifdef _WIN32
        localtime_s(&parts, &moment);
#else
        localtime_r(&moment, &parts);
#endif
        char buffer[32];
        strftime(buffer, sizeof(buffer), withDate ? "%d.%m.%Y %H:%M" : "%H:%M", &parts);
        return buffer;
    }

    //==================== Street ====================

    // дома по умолчанию: используются, если в строке файла дома не указаны
    static vector<string> defaultHouses() {
        return split("1,2,3,4,5,7,9,10,12,15,18,21,25,29,36", ',');
    }

    int Street::nextId = 1;

    void Street::setId(int newId) {
        id = newId;
        if (newId >= nextId)       // следующий новый номер будет больше всех прочитанных
            nextId = newId + 1;
    }

    Street::Street(const string& name, const string& district, const vector<string>& houses)
        : id(nextId++), name(name), district(district), houses(houses) {
        if (!isDistrict(district))
            throw InputException("неизвестный район \"" + district + "\"");
        if ((int)houses.size() < MIN_HOUSES)
            throw InputException("на улице должно быть не менее " + to_string(MIN_HOUSES) + " домов");
    }

    void Street::setDistrict(const string& newDistrict) {
        if (!isDistrict(newDistrict))
            throw InputException("неизвестный район \"" + newDistrict + "\"");
        district = newDistrict;
    }

    void Street::setHouses(const vector<string>& newHouses) {
        if ((int)newHouses.size() < MIN_HOUSES)
            throw InputException("на улице должно быть не менее " + to_string(MIN_HOUSES) + " домов");
        houses = newHouses;
    }

    bool Street::hasHouse(const string& house) const {
        for (size_t i = 0; i < houses.size(); i++)
            if (houses[i] == house)
                return true;
        return false;
    }

    void Street::print() const {
        cout << setw(24) << name << " | " << setw(15) << district << " | домов: " << houses.size();
    }

    // строка файла: id;улица;район;дома через запятую
    string Street::toLine() const {
        string line = to_string(id) + ";" + name + ";" + district + ";";
        for (size_t i = 0; i < houses.size(); i++) {
            if (i > 0)
                line += ",";
            line += houses[i];
        }
        return line;
    }

    shared_ptr<Street> Street::fromLine(const string& line) {
        vector<string> f = split(line);
        if ((f.size() != 3 && f.size() != 4) || !isDistrict(f[2]))
            throw FileException("неверная строка улицы");
        shared_ptr<Street> street = make_shared<Street>();
        street->setId(stoi(f[0]));
        street->name = f[1];
        street->district = f[2];
        // файл прошлой версии без домов - подставляем дома по умолчанию
        street->houses = f.size() == 4 ? split(f[3], ',') : defaultHouses();
        if ((int)street->houses.size() < MIN_HOUSES)
            throw FileException("на улице меньше " + to_string(MIN_HOUSES) + " домов");
        return street;
    }

    //==================== рerson ====================

    int Person::nextId = 1;

    Person::Person(const string& name, const string& phone) : id(nextId++), name(name), phone(phone) {
        if (!isValidPhone(phone))
            throw InputException("телефон должен быть в формате +375XXXXXXXXX");
    }

    Person::Person(int id, const string& name, const string& phone) : name(name), phone(phone) {
        setId(id);
    }

    void Person::setId(int newId) {
        id = newId;
        if (newId >= nextId)       // следующий новый номер будет больше всех прочитанных
            nextId = newId + 1;
    }

    //==================== user ====================

    User::User(const string& login, const string& password, const string& name, const string& phone)
        : Person(name, phone), login(login) {
        if (login.size() < 3)
            throw InputException("логин должен содержать не менее 3 символов");
        if (password.size() < 4)
            throw InputException("пароль должен содержать не менее 4 символов");
        passwordHash = hashPassword(password);
    }

    // cтрока файла: роль;id;логин;хеш;ФИО;телефон;...
    User::User(const vector<string>& f)
        : Person(stoi(f[1]), f[4], f[5]), login(f[2]), passwordHash(f[3]) {
    }

    // хеширование пароля (алгоритм djb2)
    string User::hashPassword(const string& password) {
        unsigned long long hash = 5381;
        for (size_t i = 0; i < password.size(); i++)
            hash = hash * 33 + (unsigned char)password[i];
        return to_string(hash);
    }

    bool User::checkPassword(const string& password) const {
        return hashPassword(password) == passwordHash;
    }

    // фабричный метод: по роли из файла создаёт объект нужного класса
    shared_ptr<User> User::fromLine(const string& line) {
        vector<string> f = split(line);
        if (f.size() == 9 && f[0] == "Клиент")
            return make_shared<Client>(f);
        if ((f.size() == 9 || f.size() == 8) && f[0] == "Курьер")
            return make_shared<Courier>(f);
        if ((f.size() == 7 || f.size() == 6) && f[0] == "Администратор")
            return make_shared<Administrator>(f);
        throw FileException("неверная строка пользователя");
    }

    void User::print() const {
        cout << "| " << setw(4) << id << " | " << setw(11) << login << " | " << setw(26) << name
            << " | " << setw(14) << phone << " | " << setw(14) << getRole() << " | ";
    }

    string User::toLine() const {
        return getRole() + ";" + to_string(id) + ";" + login + ";" + passwordHash + ";"
            + name + ";" + phone;
    }

    //==================== Client ====================

    Client::Client(const string& login, const string& password, const string& name,
        const string& phone, const string& street, const string& house, int flat)
        : User(login, password, name, phone), street(street), house(house), flat(flat) {
    }

    // ...;улица;дом;квартира
    Client::Client(const vector<string>& f) : User(f), street(f[6]), house(f[7]), flat(stoi(f[8])) {}

    string Client::getAddress() const {
        string text = street + ", д. " + house;
        if (flat > 0)
            text += ", кв. " + to_string(flat);
        return text;
    }

    void Client::setAddress(const string& newStreet, const string& newHouse, int newFlat) {
        street = newStreet;
        house = newHouse;
        flat = newFlat;
    }

    void Client::print() const {
        User::print();
        cout << setw(34) << getAddress() << " |";
    }

    string Client::toLine() const {
        return User::toLine() + ";" + street + ";" + house + ";" + to_string(flat);
    }

    //==================== Employee ====================

    // дата приёма - текущий момент
    Employee::Employee(const string& login, const string& password, const string& name, const string& phone)
        : User(login, password, name, phone), hiredTime(time(nullptr)) {
    }

    // ...;дата приёма (секунды от 1970 г.)
    Employee::Employee(const vector<string>& f, bool hasHiredTime)
        : User(f), hiredTime(hasHiredTime ? (time_t)stoll(f[6]) : 0) {
    }

    void Employee::print() const {
        User::print();
        string info = "в штате с " + formatTime(hiredTime, true).substr(0, 10);
        cout << setw(34) << info << " |";
    }

    string Employee::toLine() const {
        return User::toLine() + ";" + to_string((long long)hiredTime);
    }

    //==================== Courier ====================

    Courier::Courier(const string& login, const string& password, const string& name, const string& phone)
        : Employee(login, password, name, phone), busy(false), deliveredCount(0) {
    }

    // ...;дата приёма;занят;доставок
    Courier::Courier(const vector<string>& f)
        : Employee(f, f.size() == 9), busy(f[f.size() - 2] == "1"),
        deliveredCount(stoi(f[f.size() - 1])) {
    }

    void Courier::print() const {
        User::print();
        string info = string(busy ? "занят" : "свободен") + ", доставок: " + to_string(deliveredCount);
        cout << setw(34) << info << " |";
    }

    string Courier::toLine() const {
        return Employee::toLine() + ";" + (busy ? "1" : "0") + ";" + to_string(deliveredCount);
    }

    //==================== Administrator ====================

    Administrator::Administrator(const string& login, const string& password,
        const string& name, const string& phone)
        : Employee(login, password, name, phone) {
    }

    Administrator::Administrator(const vector<string>& f) : Employee(f, f.size() == 7) {}

    //==================== Restaurant ====================

    int Restaurant::nextId = 1;

    void Restaurant::setId(int newId) {
        id = newId;
        if (newId >= nextId)
            nextId = newId + 1;
    }

    Restaurant::Restaurant(const string& name, const string& street, const string& house,
        const string& phone)
        : Street(nextId++, name), street(street), house(house) {   // номер и название - в базовом классе
        setPhone(phone);
    }

    void Restaurant::setPhone(const string& value) {
        if (!isValidPhone(value))
            throw InputException("телефон должен быть в формате +375XXXXXXXXX");
        phone = value;
    }

    void Restaurant::setAddress(const string& newStreet, const string& newHouse) {
        street = newStreet;
        house = newHouse;
    }

    void Restaurant::print() const {
        cout << *this;    // используется перегруженный operator<<
    }

    string Restaurant::toLine() const {
        return to_string(id) + ";" + name + ";" + street + ";" + house + ";" + phone;
    }

    shared_ptr<Restaurant> Restaurant::fromLine(const string& line) {
        shared_ptr<Restaurant> restaurant = make_shared<Restaurant>();
        istringstream instr(line);
        instr >> *restaurant;           // перегруженный operator>>
        if (instr.fail())               // контроль ошибок потока
            throw FileException("неверная строка ресторана");
        return restaurant;
    }

    ostream& operator<<(ostream& os, const Restaurant& r) {
        os << "| " << setw(4) << r.id << " | " << setw(18) << r.name
            << " | " << setw(14) << r.phone << " | " << setw(26) << r.getAddress() << " |";
        return os;
    }

    // Чтение ресторана из строки файла: id;название;улица;дом;телефон
    istream& operator>>(istream& is, Restaurant& r) {
        string line;
        getline(is, line);
        vector<string> f = split(line);
        if (f.size() != 5 && f.size() != 6) {
            is.setstate(ios::failbit);
            return is;
        }
        try {
            r.setId(stoi(f[0]));
        }
        catch (const exception&) {
            is.setstate(ios::failbit);
            return is;
        }
        r.name = f[1];
        r.street = f[2];
        r.house = f[3];
        r.phone = f[4];
        return is;
    }

    //==================== Dish ====================

    int Dish::nextId = 1;

    void Dish::setId(int newId) {
        id = newId;
        if (newId >= nextId)
            nextId = newId + 1;
    }

    Dish::Dish(const string& name, const string& category, double price, int restaurantId)
        : category(category), restaurantId(restaurantId) {
        id = nextId++;          // номер и название хранятся в базовом классе Street
        this->name = name;
        setPrice(price);
    }

    void Dish::setPrice(double value) {
        if (value <= 0)
            throw InputException("цена должна быть больше нуля");
        price = value;
    }

    void Dish::print() const {
        cout << *this;    // используется перегруженный operator<<
    }

    string Dish::toLine() const {
        ostringstream outstr;
        outstr << id << ";" << name << ";" << category << ";"
            << fixed << setprecision(2) << price << ";" << restaurantId;
        return outstr.str();
    }

    shared_ptr<Dish> Dish::fromLine(const string& line) {
        shared_ptr<Dish> dish = make_shared<Dish>();
        istringstream instr(line);
        instr >> *dish;                 // перегруженный operator>>
        if (instr.fail())               // контроль ошибок потока
            throw FileException("неверная строка блюда");
        return dish;
    }

    ostream& operator<<(ostream& os, const Dish& dish) {
        os << "| " << setw(4) << dish.id << " | " << setw(22) << dish.name
            << " | " << setw(13) << dish.category << " | " << setw(8) << dish.price << " | ";
        return os;
    }

    // Чтение блюда из строки файла: id;название;категория;цена;id ресторана
    istream& operator>>(istream& is, Dish& dish) {
        string line;
        getline(is, line);
        vector<string> f = split(line);
        if (f.size() != 5) {
            is.setstate(ios::failbit);
            return is;
        }
        try {
            dish.setId(stoi(f[0]));
            dish.price = stod(f[3]);
            dish.restaurantId = stoi(f[4]);
        }
        catch (const exception&) {
            is.setstate(ios::failbit);
            return is;
        }
        dish.name = f[1];
        dish.category = f[2];
        return is;
    }

    bool operator<(const Dish& d1, const Dish& d2) {
        return toLower(d1.name) < toLower(d2.name);
    }

    //==================== Cart ====================

    void Cart::add(const OrderItem& item) {
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i].restaurantId == item.restaurantId && items[i].dishName == item.dishName) {
                items[i].quantity += item.quantity;
                return;
            }
        }
        items.push_back(item);
    }

    void Cart::add(const Dish& dish, const string& restaurantName, int quantity) {
        OrderItem item;
        item.restaurantId = dish.getRestaurantId();
        item.restaurantName = restaurantName;
        item.dishName = dish.getName();
        item.price = dish.getPrice();
        item.quantity = quantity;
        add(item);
    }

    void Cart::remove(int number) {
        if (number < 1 || number >(int)items.size())
            throw NotFoundException("позиция корзины № " + to_string(number));
        items.erase(items.begin() + (number - 1));
    }

    double Cart::getSum() const {
        double sum = 0;
        for (size_t i = 0; i < items.size(); i++)
            sum += items[i].price * items[i].quantity;
        return sum;
    }

    vector<int> Cart::getRestaurantIds() const {
        vector<int> ids;
        for (size_t i = 0; i < items.size(); i++) {
            bool found = false;
            for (size_t j = 0; j < ids.size(); j++)
                if (ids[j] == items[i].restaurantId)
                    found = true;
            if (!found)
                ids.push_back(items[i].restaurantId);
        }
        return ids;
    }

    ostream& operator<<(ostream& os, const Cart& cart) {
        if (cart.items.empty()) {
            os << "Корзина пуста.\n";
            return os;
        }
        string border = "+----+------------------+----------------------+---------+--------+----------+\n";
        os << border;
        os << "| " << left << setw(2) << "№" << " | " << setw(16) << "Ресторан"
            << " | " << setw(20) << "Блюдо" << " | " << setw(7) << "Цена"
            << " | " << setw(6) << "Кол-во" << " | " << setw(8) << "Сумма" << " |\n";
        os << border;
        for (size_t i = 0; i < cart.items.size(); i++) {
            const OrderItem& it = cart.items[i];
            os << "| " << setw(2) << i + 1 << " | " << setw(16) << it.restaurantName
                << " | " << setw(20) << it.dishName << " | " << setw(7) << it.price
                << " | " << setw(6) << it.quantity << " | " << setw(8) << it.price * it.quantity << " |\n";
        }
        os << border;
        os << "Сумма блюд: " << cart.getSum() << " BYN | Ресторанов: "
            << cart.getRestaurantIds().size() << "\n";
        return os;
    }

    //==================== Order ====================

    const double Order::BASE_PRICE = 5.0;
    const double Order::EXTRA_RESTAURANT = 3.0;
    const int Order::FAR_PERCENT = 10;
    const int Order::BASE_MINUTES = 40;
    const int Order::EXTRA_MINUTES = 15;

    double Order::calcMultiFee(int restaurantCount) {
        return restaurantCount > 1 ? (restaurantCount - 1) * EXTRA_RESTAURANT : 0.0;
    }

    double Order::calcFarFee(double farSum) {
        return farSum * FAR_PERCENT / 100.0;
    }

    int Order::calcMinutes(int restaurantCount) {
        return BASE_MINUTES + (restaurantCount > 1 ? (restaurantCount - 1) * EXTRA_MINUTES : 0);
    }

    int Order::nextId = 1;

    void Order::setId(int newId) {
        id = newId;
        if (newId >= nextId)
            nextId = newId + 1;
    }

    Order::Order(int clientId, const string& address, const string& district,
        const Cart& cart, double farFee)
        : id(nextId++), clientId(clientId), courierId(0), status(WAITING), address(address), district(district),
        basePrice(BASE_PRICE), multiFee(calcMultiFee((int)cart.getRestaurantIds().size())),
        farFee(farFee), deliveryMinutes(calcMinutes((int)cart.getRestaurantIds().size())),
        createdTime(time(nullptr)), takenTime(0), closedTime(0), items(cart.getItems()) {
        if (items.empty())
            throw InputException("корзина пуста");
    }

    Order::Order(const vector<string>& f)
        : id(0), clientId(stoi(f[1])), courierId(stoi(f[2])), status(stoi(f[3])),
        address(f[4]), district(f[5]), basePrice(stod(f[6])), multiFee(stod(f[7])),
        farFee(stod(f[8])), deliveryMinutes(stoi(f[9])), createdTime((time_t)stoll(f[10])),
        takenTime((time_t)stoll(f[11])), closedTime((time_t)stoll(f[12])) {
        setId(stoi(f[0]));
        int count = stoi(f[13]);
        if (count < 1 || (int)f.size() != 14 + count * 5)
            throw FileException("неверное число позиций заказа");
        for (int i = 0; i < count; i++) {
            OrderItem item;
            item.restaurantId = stoi(f[14 + i * 5]);
            item.restaurantName = f[15 + i * 5];
            item.dishName = f[16 + i * 5];
            item.price = stod(f[17 + i * 5]);
            item.quantity = stoi(f[18 + i * 5]);
            items.push_back(item);
        }
    }

    double Order::getSum() const {
        double sum = 0;
        for (size_t i = 0; i < items.size(); i++)
            sum += items[i].price * items[i].quantity;
        return sum;
    }

    double Order::getDeliveryPrice() const {
        return basePrice + multiFee + farFee;
    }

    double Order::getTotal() const {
        return getSum() + getDeliveryPrice();
    }

    double Order::getSumOf(int restaurantId) const {
        double sum = 0;
        for (size_t i = 0; i < items.size(); i++)
            if (items[i].restaurantId == restaurantId)
                sum += items[i].price * items[i].quantity;
        return sum;
    }

    vector<int> Order::getRestaurantIds() const {
        vector<int> ids;
        for (size_t i = 0; i < items.size(); i++) {
            bool found = false;
            for (size_t j = 0; j < ids.size(); j++)
                if (ids[j] == items[i].restaurantId)
                    found = true;
            if (!found)
                ids.push_back(items[i].restaurantId);
        }
        return ids;
    }

    string Order::getRestaurantsText() const {
        string text;
        vector<int> ids = getRestaurantIds();
        for (size_t j = 0; j < ids.size(); j++)
            for (size_t i = 0; i < items.size(); i++)
                if (items[i].restaurantId == ids[j]) {
                    if (!text.empty())
                        text += ", ";
                    text += items[i].restaurantName;
                    break;
                }
        return text;
    }

    void Order::setStatus(int newStatus) {
        bool allowed = (status == WAITING && (newStatus == DELIVERING || newStatus == CANCELLED))
            || (status == DELIVERING && newStatus == DELIVERED);
        if (!allowed)
            throw DeliveryException("Нельзя сменить статус \"" + statusToString(status)
                + "\" на \"" + statusToString(newStatus) + "\"");
        status = newStatus;
        if (newStatus == DELIVERING)
            takenTime = time(nullptr);
        else
            closedTime = time(nullptr);
    }

    time_t Order::getArrivalTime() const {
        if (takenTime == 0)
            return 0;
        return takenTime + deliveryMinutes * 60;
    }

    void Order::printCheck(ostream& os) const {
        string border = "+------------------+----------------------+---------+--------+----------+\n";
        os << "\n+=======================================================================+\n";
        os << "|                            ЧЕК ЗАКАЗА № " << left << setw(30) << id << "|\n";
        os << "+=======================================================================+\n";
        os << "Оформлен:       " << formatTime(createdTime) << "\n";
        os << "Адрес доставки: " << address << " (" << district << " район)\n";
        os << "Статус:         " << statusToString(status) << "\n";
        os << border;
        os << "| " << setw(16) << "Ресторан" << " | " << setw(20) << "Блюдо"
            << " | " << setw(7) << "Цена" << " | " << setw(6) << "Кол-во"
            << " | " << setw(8) << "Сумма" << " |\n";
        os << border;
        for (size_t i = 0; i < items.size(); i++) {
            os << "| " << setw(16) << items[i].restaurantName << " | " << setw(20) << items[i].dishName
                << " | " << setw(7) << items[i].price << " | " << setw(6) << items[i].quantity
                << " | " << setw(8) << items[i].price * items[i].quantity << " |\n";
        }
        os << border;
        os << "Сумма блюд:                            " << getSum() << " BYN\n";
        os << "Доставка:                              " << basePrice << " BYN\n";
        if (multiFee > 0)
            os << "Доплата за несколько ресторанов:       " << multiFee << " BYN\n";
        if (farFee > 0)
            os << "Доплата за доставку из другого района: " << farFee << " BYN\n";
        os << "-------------------------------------------------------------------------\n";
        os << "ИТОГО К ОПЛАТЕ:                        " << getTotal() << " BYN\n";
        os << "+=======================================================================+\n";
    }

    void Order::printTracking(ostream& os, const string& courierInfo) const {
        os << "\n+----------------------------------------------------------------+\n";
        os << "|                 ОТСЛЕЖИВАНИЕ ЗАКАЗА № " << left << setw(25) << id << "|\n";
        os << "+----------------------------------------------------------------+\n";
        os << "Рестораны: " << getRestaurantsText() << "\n";
        os << "Адрес:     " << address << " (" << district << " район)\n";
        os << "Сумма:     " << getTotal() << " BYN\n\n";
        os << "[x] Заказ оформлен          " << formatTime(createdTime) << "\n";
        if (status == CANCELLED) {
            os << "[x] Заказ отменён           " << formatTime(closedTime) << "\n";
            return;
        }
        if (takenTime == 0) {
            os << "[ ] Передан курьеру         ожидает свободного курьера\n";
            os << "[ ] Доставлен               время в пути после передачи курьеру - около "
                << deliveryMinutes << " мин.\n";
            return;
        }
        os << "[x] Передан курьеру         " << formatTime(takenTime) << "\n";
        os << "    Курьер: " << courierInfo << "\n";
        if (status == DELIVERED)
            os << "[x] Доставлен               " << formatTime(closedTime) << "\n";
        else
            os << "[ ] Доставлен               ожидается около " << formatTime(getArrivalTime(), false) << "\n";
    }

    void Order::print() const {
        cout << "| " << setw(4) << id << " | " << setw(16) << statusToString(status)
            << " | " << setw(9) << getTotal() << " | " << setw(34) << address << " |";
    }

    string Order::toLine() const {
        ostringstream outstr;
        outstr << id << ";" << clientId << ";" << courierId << ";" << status << ";"
            << address << ";" << district << ";" << fixed << setprecision(2)
            << basePrice << ";" << multiFee << ";" << farFee << ";" << deliveryMinutes << ";"
            << (long long)createdTime << ";" << (long long)takenTime << ";" << (long long)closedTime << ";"
            << items.size();
        for (size_t i = 0; i < items.size(); i++)
            outstr << ";" << items[i].restaurantId << ";" << items[i].restaurantName << ";"
            << items[i].dishName << ";" << items[i].price << ";" << items[i].quantity;
        return outstr.str();
    }

    shared_ptr<Order> Order::fromLine(const string& line) {
        vector<string> f = split(line);
        if (f.size() < 19)
            throw FileException("неверная строка заказа");
        return make_shared<Order>(f);
    }

    //==================== RevenueReport ====================

    RevenueReport::RevenueReport(int size) : size(size) {
        names = new string[size];     // динамическое выделение памяти
        revenue = new double[size];
        count = new int[size];
        for (int i = 0; i < size; i++) {
            revenue[i] = 0;
            count[i] = 0;
        }
    }

    RevenueReport::~RevenueReport() {
        delete[] names;               // освобождение памяти
        delete[] revenue;
        delete[] count;
    }

    void RevenueReport::setName(int index, const string& name) {
        names[index] = name;
    }

    void RevenueReport::addOrder(int index, double sum) {
        revenue[index] += sum;
        count[index]++;
    }

    double RevenueReport::getTotal() const {
        double total = 0;
        for (int i = 0; i < size; i++)
            total += revenue[i];
        return total;
    }

    ostream& operator<<(ostream& os, const RevenueReport& report) {
        string border = "+----------------------+----------+--------------+\n";
        os << left << fixed << setprecision(2);
        os << "ОТЧЁТ О ВЫРУЧКЕ РЕСТОРАНОВ (доставленные заказы)\n";
        os << border;
        os << "| " << setw(20) << "Ресторан" << " | " << setw(8) << "Заказов"
            << " | " << setw(12) << "Выручка, BYN" << " |\n";
        os << border;
        for (int i = 0; i < report.size; i++) {
            os << "| " << setw(20) << report.names[i] << " | " << setw(8) << report.count[i]
                << " | " << setw(12) << report.revenue[i] << " |\n";
        }
        os << border;
        os << "Итого выручка: " << report.getTotal() << " BYN\n";
        return os;
    }

}