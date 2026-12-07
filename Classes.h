// Classes.h - классы предметной области "Служба доставки еды"
#pragma once
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <ctime>
using namespace std;

namespace Delivery {  // собственное пространство имён

    //==================== Цвета консоли и оформление ====================

    enum ConsoleColor {
        CLR_BLACK = 0,
        CLR_DARK_BLUE = 1,
        CLR_DARK_GREEN = 2,
        CLR_DARK_CYAN = 3,
        CLR_DARK_RED = 4,
        CLR_DARK_PURPLE = 5,
        CLR_BROWN = 6,
        CLR_LIGHT_GRAY = 7,
        CLR_DARK_GRAY = 8,
        CLR_BLUE = 9,
        CLR_GREEN = 10,
        CLR_CYAN = 11,
        CLR_RED = 12,
        CLR_MAGENTA = 13,
        CLR_YELLOW = 14,
        CLR_WHITE = 15
    };

    void initConsoleColors();
    int getBgColor();
    int getTextColor();
    bool setThemeColors(int newBg, int newText);
    void resetThemeColors();
    void clearConsoleScreen();

    void setTempColor(int fg);
    void restoreDefaultColor();

    void printSuccess(const string& msg);
    void printError(const string& msg);
    void printWarning(const string& msg);
    void printInfo(const string& msg);
    void printBoxHeader(const string& title, int width = 62);
    void printDivider(int width = 62, char ch = '-');

    //==================== Собственные исключения ====================

    // Базовый класс исключений программы
    class DeliveryException : public exception {
    protected:
        string message;
    public:
        DeliveryException(const string& msg) : message(msg) {}
        const char* what() const noexcept override { return message.c_str(); }
    };

    // Ошибка введённых данных
    class InputException : public DeliveryException {
    public:
        InputException(const string& msg) : DeliveryException("Ошибка ввода: " + msg) {}
    };

    // Ошибка работы с файлом
    class FileException : public DeliveryException {
    public:
        FileException(const string& msg) : DeliveryException("Ошибка файла: " + msg) {}
    };

    // Запись не найдена
    class NotFoundException : public DeliveryException {
    public:
        NotFoundException(const string& msg) : DeliveryException("Не найдено: " + msg) {}
    };

    //==================== Вспомогательные функции ====================

    // Встроенная функция: пропуск остатка строки ввода (из листинга темы 4)
    inline void eatline() { while (cin.get() != '\n') continue; }

    vector<string> split(const string& line, char separator = ';');  // разбивает строку на поля
    string toLower(string text);               // перевод в нижний регистр (параметр по значению)
    bool isValidPhone(const string& phone);    // проверка формата +375XXXXXXXXX
    string inputString(const string& prompt);  // ввод непустой строки без символов ';' и ','
    string inputPassword(const string& prompt); // ввод пароля со звёздочками
    string formatTime(time_t moment, bool withDate = true);  // время в виде "дд.мм.гггг чч:мм"

    // Шаблон функции: ввод строго одного числа любого типа в диапазоне [minVal; maxVal] без пробелов
    template <class T>
    T inputNumber(const string& prompt, T minVal, T maxVal) {
        string line;
        while (true) {
            setTempColor(CLR_CYAN);
            cout << prompt;
            restoreDefaultColor();

            if (!getline(cin, line)) {
                if (cin.eof()) exit(0);
                cin.clear();
                continue;
            }
            if (line.empty()) {
                printError("Ошибка! Поле не может быть пустым. Введите число.");
                continue;
            }
            if (line.find(' ') != string::npos || line.find('\t') != string::npos) {
                printError("Ошибка! Введите одно число без пробелов.");
                continue;
            }
            if (line.find(',') != string::npos) {
                printError("Ошибка! Используйте точку вместо запятой.");
                continue;
            }

            istringstream iss(line);
            T value;
            char extra;
            if (!(iss >> value) || (iss >> extra)) {
                printError("Ошибка! Введите одно корректное число без лишних символов.");
                continue;
            }
            if (value < minVal || value > maxVal) {
                ostringstream msg;
                msg << "Ошибка! Введите число от " << minVal << " до " << maxVal << ".";
                printError(msg.str());
                continue;
            }
            return value;
        }
    }

    // Районы Минска
    const int DISTRICT_COUNT = 9;
    extern const string DISTRICTS[DISTRICT_COUNT];
    bool isDistrict(const string& name);

    // Статусы заказа
    enum OrderStatus { WAITING, DELIVERING, DELIVERED, CANCELLED };

    inline string statusToString(int status) {
        switch (status) {
        case WAITING:    return "Ожидает курьера";
        case DELIVERING: return "В пути";
        case DELIVERED:  return "Доставлен";
        case CANCELLED:  return "Отменён";
        }
        return "?";
    }

    //==================== Справочник улиц ====================

    // Улица Минска, район, к которому она относится, и дома на ней.
    // Уровень 1 иерархии записей справочников: Street -> Restaurant -> Dish.
    // Общие для всех записей номер и название хранятся здесь, наследники добавляют свои поля.
    class Street {
    protected:
        int id;
        string name;             // название улицы (у наследников - название ресторана или блюда)
        string district;
        vector<string> houses;   // номера домов, в которые выполняется доставка
        // Конструктор для наследников: номер записи выдаёт сам наследник из своего счётчика
        Street(int id, const string& name) : id(id), name(name) {}
    private:
        static int nextId;       // статическое поле: следующий свободный номер улицы
        void setId(int newId);   // номер из файла
    public:
        static const int MIN_HOUSES = 10;   // минимальное число домов на улице

        Street() : id(0) {}
        Street(const string& name, const string& district, const vector<string>& houses);
        virtual ~Street() {}
        int getId() const { return id; }
        string getName() const { return name; }
        string getDistrict() const { return district; }
        const vector<string>& getHouses() const { return houses; }
        bool hasHouse(const string& house) const;
        void setName(const string& newName) { name = newName; }
        void setDistrict(const string& newDistrict);
        void setHouses(const vector<string>& newHouses);
        virtual void print() const;          // вывод на экран (переопределяется в наследниках)
        virtual string toLine() const;       // строка для записи в файл (переопределяется)
        static shared_ptr<Street> fromLine(const string& line);
    };

    //==================== Люди и пользователи ====================

    // Абстрактный класс "Человек" (уровень 1): общие данные любого человека в системе
    class Person {
    protected:
        int id;
        string name;           // ФИО
        string phone;
        static int nextId;     // статическое поле: следующий свободный номер
        void setId(int newId); // номер из файла
    public:
        Person(const string& name, const string& phone);      // новый человек
        Person(int id, const string& name, const string& phone); // из файла
        virtual ~Person() {}
        int getId() const { return id; }
        string getFullName() const { return name; }
        string getPhone() const { return phone; }
        virtual void print() const = 0;        // вывод на экран
        virtual string toLine() const = 0;     // строка для записи в файл
    };

    // Абстрактный класс "Пользователь" (уровень 2): человек с учётной записью
    class User : public Person {
    protected:
        string login;
        string passwordHash;   // хранится только хеш пароля
    public:
        User(const string& login, const string& password, const string& name, const string& phone);
        User(const vector<string>& fields);    // создание из строки файла
        virtual string getRole() const = 0;    // чисто виртуальная функция

        string getName() const { return login; }
        bool checkPassword(const string& password) const;

        static string hashPassword(const string& password);    // статический метод
        static shared_ptr<User> fromLine(const string& line);  // фабричный метод

        void print() const override;
        string toLine() const override;
    };

    // Клиент (уровень 3): адрес доставки состоит из улицы из справочника, дома и квартиры
    class Client : public User {
        string street;
        string house;
        int flat;              // 0 - частный дом
    public:
        Client(const string& login, const string& password, const string& name, const string& phone,
            const string& street, const string& house, int flat);
        Client(const vector<string>& fields);
        string getRole() const override { return "Клиент"; }
        string getStreet() const { return street; }
        string getAddress() const;
        void setAddress(const string& newStreet, const string& newHouse, int newFlat);
        void setStreet(const string& newStreet) { street = newStreet; }
        void print() const override;
        string toLine() const override;
    };

    // Абстрактный класс "Сотрудник" (уровень 3): пользователь, работающий в службе доставки
    class Employee : public User {
    protected:
        time_t hiredTime;      // дата приёма на работу (0 - неизвестна)
    public:
        Employee(const string& login, const string& password, const string& name, const string& phone);
        Employee(const vector<string>& fields, bool hasHiredTime);
        time_t getHiredTime() const { return hiredTime; }
        void print() const override;
        string toLine() const override;
    };

    // Курьер (уровень 4)
    class Courier : public Employee {
        bool busy;           // занят доставкой
        int deliveredCount;  // выполнено доставок
    public:
        Courier(const string& login, const string& password, const string& name, const string& phone);
        Courier(const vector<string>& fields);
        string getRole() const override { return "Курьер"; }
        bool isBusy() const { return busy; }
        void setBusy(bool value) { busy = value; }
        void addDelivery() { deliveredCount++; }
        void print() const override;
        string toLine() const override;
    };

    // Администратор (уровень 4)
    class Administrator : public Employee {
    public:
        Administrator(const string& login, const string& password, const string& name, const string& phone);
        Administrator(const vector<string>& fields);
        string getRole() const override { return "Администратор"; }
    };

    //==================== Рестораны и блюда ====================

    // Ресторан (уровень 2): запись справочника с адресом и телефоном.
    // Номер и название наследует от Street, с самой улицей связан по её названию (поле street).
    class Restaurant : public Street {
        string street;            // улица из справочника (по ней определяется район)
        string house;
        string phone;
        static int nextId;        // следующий свободный номер ресторана
        void setId(int newId);
    public:
        Restaurant() {}           // пустой объект для чтения из файла
        Restaurant(const string& name, const string& street, const string& house, const string& phone);
        string getStreet() const { return street; }
        string getAddress() const { return street + ", " + house; }
        void setAddress(const string& newStreet, const string& newHouse);
        void setStreet(const string& newStreet) { street = newStreet; }
        void setPhone(const string& value);
        void print() const override;
        string toLine() const override;
        static shared_ptr<Restaurant> fromLine(const string& line);

        // Перегрузка операторов ввода/вывода
        friend ostream& operator<<(ostream& os, const Restaurant& restaurant);
        friend istream& operator>>(istream& is, Restaurant& restaurant);
    };

    // Блюдо (уровень 3): позиция меню конкретного ресторана (поле restaurantId).
    // Номер и название наследует от Street через Restaurant
    class Dish : public Restaurant {
        string category;
        double price;
        int restaurantId;
        static int nextId;        // следующий свободный номер блюда
        void setId(int newId);
    public:
        Dish() : price(0), restaurantId(0) {}  // пустой объект для чтения из файла
        Dish(const string& name, const string& category, double price, int restaurantId);
        double getPrice() const { return price; }
        int getRestaurantId() const { return restaurantId; }
        void setName(string value) { name = value; }   // передача по значению
        void setCategory(const string& value) { category = value; }
        void setPrice(double value);
        void print() const override;
        string toLine() const override;
        static shared_ptr<Dish> fromLine(const string& line);

        // Дружественные функции: перегрузка операторов
        friend ostream& operator<<(ostream& os, const Dish& dish);
        friend istream& operator>>(istream& is, Dish& dish);
        friend bool operator<(const Dish& d1, const Dish& d2);   // сравнение по названию
    };

    //==================== Корзина и заказ ====================

    // Позиция корзины и заказа: ресторан, название и цена запоминаются на момент выбора
    struct OrderItem {
        int restaurantId;
        string restaurantName;
        string dishName;
        double price;
        int quantity;
    };

    // Корзина клиента: блюда можно добавлять из разных ресторанов.
    // Композиция: корзина владеет своими позициями OrderItem, без корзины они не существуют.
    class Cart {
        vector<OrderItem> items;
    public:
        // Перегрузка методов: добавление готовой позиции ...
        void add(const OrderItem& item);
        // ... и добавление блюда с указанием ресторана и количества
        void add(const Dish& dish, const string& restaurantName, int quantity);
        void remove(int number);              // номер позиции в списке (с 1)
        void clear() { items.clear(); }
        bool isEmpty() const { return items.empty(); }
        int size() const { return (int)items.size(); }
        double getSum() const;
        vector<int> getRestaurantIds() const; // разные рестораны в корзине
        const vector<OrderItem>& getItems() const { return items; }
        friend ostream& operator<<(ostream& os, const Cart& cart);
    };

    // Заказ клиента. Связь с Client по номеру (clientId), с курьером по номеру (courierId).
    // Композиция: заказ владеет своими позициями OrderItem.
    class Order {
        int id;
        int clientId;
        int courierId;       // 0 - курьер не назначен
        int status;
        string address;
        string district;     // район доставки
        double basePrice;    // базовая стоимость доставки
        double multiFee;     // доплата за дополнительные рестораны
        double farFee;       // доплата за доставку из другого района
        int deliveryMinutes; // время в пути по прогнозу
        time_t createdTime;  // когда оформлен
        time_t takenTime;    // когда передан курьеру (0 - ещё не передан)
        time_t closedTime;   // когда доставлен или отменён (0 - ещё нет)
        vector<OrderItem> items;
        static int nextId;   // следующий свободный номер заказа
        void setId(int newId);
    public:
        // Тарифы доставки (статические константы)
        static const double BASE_PRICE;        // базовая стоимость доставки
        static const double EXTRA_RESTAURANT;  // за каждый дополнительный ресторан
        static const int FAR_PERCENT;          // % от суммы блюд из другого района
        static const int BASE_MINUTES;         // время доставки из одного ресторана
        static const int EXTRA_MINUTES;        // + минут за каждый дополнительный ресторан

        // Расчёт доплат и времени (статические методы)
        static double calcMultiFee(int restaurantCount);
        static double calcFarFee(double farSum);
        static int calcMinutes(int restaurantCount);

        Order(int clientId, const string& address, const string& district,
            const Cart& cart, double farFee);
        Order(const vector<string>& fields);

        double getSum() const;            // сумма блюд
        double getDeliveryPrice() const;  // доставка со всеми доплатами
        double getTotal() const;          // итого к оплате
        double getSumOf(int restaurantId) const;  // сумма блюд одного ресторана
        vector<int> getRestaurantIds() const;
        string getRestaurantsText() const;        // названия ресторанов через запятую
        void setStatus(int newStatus);
        void setCourier(int id) { courierId = id; }
        time_t getArrivalTime() const;    // прогноз времени прибытия курьера

        int getId() const { return id; }
        int getClientId() const { return clientId; }
        int getCourierId() const { return courierId; }
        int getStatus() const { return status; }
        string getAddress() const { return address; }
        string getDistrict() const { return district; }

        void printCheck(ostream& os) const;                           // чек в консоль или в файл
        void printTracking(ostream& os, const string& courierInfo) const;  // отслеживание заказа
        void print() const;
        string toLine() const;
        static shared_ptr<Order> fromLine(const string& line);
    };

    //==================== Отчёт о выручке ====================

    // Отчёт строится по доставленным заказам (см. DeliverySystem::revenueReport).
    // Массивы выделяются динамически в конструкторе и освобождаются в деструкторе
    class RevenueReport {
        string* names;     // названия ресторанов
        double* revenue;   // выручка каждого ресторана
        int* count;        // количество доставленных заказов
        int size;
    public:
        RevenueReport(int size);
        ~RevenueReport();
        RevenueReport(const RevenueReport&) = delete;             // копирование запрещено,
        RevenueReport& operator=(const RevenueReport&) = delete;  // чтобы память не удалилась дважды
        void setName(int index, const string& name);
        void addOrder(int index, double sum);
        double getTotal() const;
        friend ostream& operator<<(ostream& os, const RevenueReport& report);
    };

}