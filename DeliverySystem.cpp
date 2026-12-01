// DeliverySystem.cpp - реализация меню и операций программы
#include "DeliverySystem.h"
#include <queue>

namespace Delivery {

    //==================== Вспомогательные функции оформления ====================

    static void printMenuOption(int num, const string& text, int width = 56) {
        ostringstream numStr;
        numStr << setw(2) << right << num << ". ";
        string prefix = numStr.str();
        int inner = width - 2;
        int pad = inner - (int)prefix.size() - (int)text.size() - 1;
        if (pad < 0) pad = 0;

        setTempColor(CLR_CYAN);
        cout << "| ";
        setTempColor(num == 0 ? CLR_RED : CLR_YELLOW);
        cout << prefix;
        restoreDefaultColor();
        cout << text << string(pad, ' ');
        setTempColor(CLR_CYAN);
        cout << "|\n";
        restoreDefaultColor();
    }

    static void printMenuFooter(int width = 56) {
        setTempColor(CLR_CYAN);
        cout << "+" << string(width - 2, '=') << "+\n";
        restoreDefaultColor();
    }

    static string colorName(int c) {
        static const char* names[16] = {
             "Чёрный", "Тёмно-синий", "Тёмно-зелёный", "Тёмно-голубой",
             "Тёмно-красный", "Фиолетовый", "Коричневый", "Светло-серый",
             "Тёмно-серый", "Синий", "Зелёный", "Бирюзовый",
             "Красный", "Розовый", "Жёлтый", "Белый"
        };
        if (c >= 0 && c < 16) return names[c];
        return "?";
    }

    //==================== Функции сравнения для сортировки ====================

    bool cheaperThan(const shared_ptr<Dish>& d1, const shared_ptr<Dish>& d2) {
        return d1->getPrice() < d2->getPrice();
    }

    bool byName(const shared_ptr<Dish>& d1, const shared_ptr<Dish>& d2) {
        return *d1 < *d2;     // перегруженный operator< класса Dish
    }

    bool byDistrict(const shared_ptr<Street>& s1, const shared_ptr<Street>& s2) {
        if (s1->getDistrict() != s2->getDistrict())
            return s1->getDistrict() < s2->getDistrict();
        return s1->getName() < s2->getName();
    }

    //==================== Функторы для фильтрации ====================

    class FromRestaurant {
        int restaurantId;
    public:
        FromRestaurant(int id) : restaurantId(id) {}
        bool operator()(const shared_ptr<Dish>& dish) const {
            return dish->getRestaurantId() == restaurantId;
        }
    };

    class PriceRange {
        double min, max;
    public:
        PriceRange(double min, double max) : min(min), max(max) {}
        bool operator()(const shared_ptr<Dish>& dish) const {
            return dish->getPrice() >= min && dish->getPrice() <= max;
        }
    };

    class WithStatus {
        int status;
    public:
        WithStatus(int status) : status(status) {}
        bool operator()(const shared_ptr<Order>& order) const {
            return order->getStatus() == status;
        }
    };

    //==================== Создание, загрузка, сохранение ====================

    DeliverySystem::DeliverySystem()
        : users("users.txt"), restaurants("restaurants.txt"),
        dishes("dishes.txt"), orders("orders.txt"), streets("streets.txt") {
    }

    DeliverySystem& DeliverySystem::getInstance() {
        static DeliverySystem system;     // создаётся один раз
        return system;
    }

    void DeliverySystem::loadAll() {
        streets.load();
        users.load();
        restaurants.load();
        dishes.load();
        orders.load();
    }

    void DeliverySystem::saveAll() {
        streets.save();
        users.save();
        restaurants.save();
        dishes.save();
        orders.save();
    }

    // Начальный справочник улиц Минска (создаётся, если файла streets.txt нет)
    void DeliverySystem::createStreets() {
        const string data[][2] = {
             {"ул. Немига", "Центральный"}, {"пр-т Победителей", "Центральный"},
             {"ул. Интернациональная", "Центральный"}, {"ул. Революционная", "Центральный"},
             {"ул. Сурганова", "Советский"}, {"ул. Академическая", "Советский"},
             {"ул. Кульман", "Советский"}, {"ул. Волгоградская", "Советский"},
             {"ул. Калиновского", "Первомайский"}, {"ул. Ложинская", "Первомайский"},
             {"ул. Карбышева", "Первомайский"}, {"ул. Филимонова", "Первомайский"},
             {"ул. Ванеева", "Партизанский"}, {"ул. Олега Кошевого", "Партизанский"},
             {"ул. Ботаническая", "Партизанский"},
             {"ул. Ангарская", "Заводской"}, {"ул. Плеханова", "Заводской"},
             {"ул. Уборевича", "Заводской"},
             {"ул. Аэродромная", "Ленинский"}, {"ул. Маяковского", "Ленинский"},
             {"ул. Кижеватова", "Ленинский"},
             {"ул. Казинца", "Октябрьский"}, {"ул. Корженевского", "Октябрьский"},
             {"ул. Гурского", "Октябрьский"},
             {"ул. Есенина", "Московский"}, {"ул. Рафиева", "Московский"},
             {"ул. Громова", "Московский"},
             {"ул. Притыцкого", "Фрунзенский"}, {"ул. Тимирязева", "Фрунзенский"},
             {"ул. Каменногорская", "Фрунзенский"}, {"ул. Лобанка", "Фрунзенский"}
        };
        vector<string> houses = split("1,2,3,4,5,7,9,10,12,15,18,21,25,29,36", ',');
        int count = (int)(sizeof(data) / sizeof(data[0]));
        for (int i = 0; i < count; i++)
            streets.add(make_shared<Street>(data[i][0], data[i][1], houses));
    }

    // Начальные данные при первом запуске программы
    void DeliverySystem::createDemoData() {
        users.add(make_shared<Administrator>("admin", "admin123", "Иванов Иван Иванович", "+375291111111"));
        users.add(make_shared<Courier>("courier", "courier123", "Петров Пётр Петрович", "+375292222222"));
        users.add(make_shared<Client>("client", "client123", "Сидорова Анна Сергеевна", "+375293333333",
            "ул. Сурганова", "4", 15));

        shared_ptr<Restaurant> pizza = make_shared<Restaurant>("Пицца Темпо", "ул. Немига", "12", "+375175551010");
        shared_ptr<Restaurant> sushi = make_shared<Restaurant>("Суши Мастер", "ул. Притыцкого", "29", "+375175552020");
        shared_ptr<Restaurant> burger = make_shared<Restaurant>("Бургер Хаус", "ул. Ангарская", "36", "+375175553030");
        restaurants.add(pizza);
        restaurants.add(sushi);
        restaurants.add(burger);

        dishes.add(make_shared<Dish>("Маргарита", "Пицца", 18.90, pizza->getId()));
        dishes.add(make_shared<Dish>("Пепперони", "Пицца", 22.50, pizza->getId()));
        dishes.add(make_shared<Dish>("Паста Карбонара", "Паста", 16.40, pizza->getId()));
        dishes.add(make_shared<Dish>("Лимонад", "Напитки", 4.50, pizza->getId()));
        dishes.add(make_shared<Dish>("Филадельфия", "Роллы", 24.00, sushi->getId()));
        dishes.add(make_shared<Dish>("Калифорния", "Роллы", 19.50, sushi->getId()));
        dishes.add(make_shared<Dish>("Мисо-суп", "Супы", 7.80, sushi->getId()));
        dishes.add(make_shared<Dish>("Зелёный чай", "Напитки", 3.90, sushi->getId()));
        dishes.add(make_shared<Dish>("Чизбургер", "Бургеры", 12.90, burger->getId()));
        dishes.add(make_shared<Dish>("Картофель фри", "Закуски", 5.50, burger->getId()));
        dishes.add(make_shared<Dish>("Молочный коктейль", "Напитки", 6.20, burger->getId()));
    }

    //==================== Настройка цветов консоли ====================

    void DeliverySystem::colorSettingsMenu() {
        while (true) {
            printBoxHeader("НАСТРОЙКА ЦВЕТА ФОНА И ТЕКСТА", 56);
            cout << "Текущий фон:   ";
            setTempColor(CLR_YELLOW);
            cout << getBgColor() << " (" << colorName(getBgColor()) << ")\n";
            restoreDefaultColor();

            cout << "Текущий текст: ";
            setTempColor(CLR_YELLOW);
            cout << getTextColor() << " (" << colorName(getTextColor()) << ")\n\n";
            restoreDefaultColor();

            setTempColor(CLR_CYAN);
            cout << "+----+------------------+----+------------------+\n";
            cout << "| №  | Цвет             | №  | Цвет             |\n";
            cout << "+----+------------------+----+------------------+\n";
            restoreDefaultColor();

            for (int i = 0; i < 8; i++) {
                cout << "| " << setw(2) << right << i << left << " | ";
                setTempColor(i);
                cout << setw(16) << colorName(i);
                restoreDefaultColor();

                cout << " | " << setw(2) << right << (i + 8) << left << " | ";
                setTempColor(i + 8);
                cout << setw(16) << colorName(i + 8);
                restoreDefaultColor();
                cout << " |\n";
            }
            setTempColor(CLR_CYAN);
            cout << "+----+------------------+----+------------------+\n\n";
            restoreDefaultColor();

            printBoxHeader("ДЕЙСТВИЯ", 56);
            printMenuOption(1, "Изменить цвет фона", 56);
            printMenuOption(2, "Изменить цвет текста", 56);
            printMenuOption(3, "Сбросить цвета по умолчанию", 56);
            printMenuOption(0, "Назад в главное меню", 56);
            printMenuFooter(56);

            int choice = inputNumber("Ваш выбор: ", 0, 3);
            if (choice == 0)
                return;

            if (choice == 1) {
                int bg = inputNumber("Номер нового цвета фона (0-15): ", 0, 15);
                if (!setThemeColors(bg, getTextColor()))
                    printError("Цвет фона не должен совпадать с цветом текста!");
                else
                    printSuccess("Цвет фона изменён на: " + colorName(bg));
            }
            else if (choice == 2) {
                int fg = inputNumber("Номер нового цвета текста (0-15): ", 0, 15);
                if (!setThemeColors(getBgColor(), fg))
                    printError("Цвет текста не должен совпадать с цветом фона!");
                else
                    printSuccess("Цвет текста изменён на: " + colorName(fg));
            }
            else if (choice == 3) {
                resetThemeColors();
                printSuccess("Установлены стандартные цвета (чёрный фон, белый текст).");
            }
        }
    }

    //==================== Главный цикл ====================

    void DeliverySystem::run() {
        cout << left << fixed << setprecision(2);   // формат вывода таблиц и цен
        try {
            loadAll();
            bool changed = false;
            if (streets.size() == 0) {   // справочника улиц ещё нет
                createStreets();
                changed = true;
            }
            if (users.size() == 0) {     // первый запуск
                createDemoData();
                changed = true;
            }
            if (changed)
                saveAll();
        }
        catch (const DeliveryException& e) {
            printError(e.what());
            cout << "Исправьте или удалите повреждённый файл и запустите программу снова.\n";
            return;
        }

        while (true) {
            printBoxHeader("СЛУЖБА ДОСТАВКИ ЕДЫ", 56);
            printMenuOption(1, "Вход в систему", 56);
            printMenuOption(2, "Регистрация клиента", 56);
            printMenuOption(3, "Настройка цвета фона и текста", 56);
            printMenuOption(0, "Выход из программы", 56);
            printMenuFooter(56);

            int choice = inputNumber("Ваш выбор: ", 0, 3);
            if (choice == 0)
                break;
            try {
                if (choice == 1)
                    login();
                else if (choice == 2)
                    registerClient();
                else
                    colorSettingsMenu();
            }
            catch (const DeliveryException& e) {
                printError(e.what());
            }
        }
        printInfo("До свидания!");
    }

    //==================== Вход и регистрация ====================

    bool DeliverySystem::loginExists(const string& login) {
        for (int i = 0; i < users.size(); i++)
            if (users.getAll()[i]->getName() == login)
                return true;
        return false;
    }

    void DeliverySystem::login() {
        printBoxHeader("ВХОД В СИСТЕМУ", 56);
        string login = inputString("Логин: ");
        string password = inputPassword("Пароль: ");
        currentUser = nullptr;
        for (int i = 0; i < users.size(); i++) {
            shared_ptr<User> user = users.getAll()[i];
            if (user->getName() == login && user->checkPassword(password))
                currentUser = user;
        }
        if (currentUser == nullptr) {
            printError("Неверный логин или пароль.");
            return;
        }
        printSuccess("Добро пожаловать, " + currentUser->getFullName()
            + " (" + currentUser->getRole() + ")!");

        // меню выбирается по роли пользователя
        if (currentUser->getRole() == "Клиент") {
            showNotifications();
            clientMenu();
        }
        else if (currentUser->getRole() == "Курьер")
            courierMenu();
        else
            adminMenu();
        currentUser = nullptr;
    }

    void DeliverySystem::registerClient() {
        printBoxHeader("РЕГИСТРАЦИЯ КЛИЕНТА", 56);
        string login = inputString("Логин (не менее 3 символов): ");
        if (login.size() < 3)
            throw InputException("логин должен содержать не менее 3 символов");
        if (loginExists(login))
            throw InputException("логин \"" + login + "\" уже занят");
        string password = inputPassword("Пароль (не менее 4 символов): ");
        if (password.size() < 4)
            throw InputException("пароль должен содержать не менее 4 символов");
        string name = inputString("ФИО: ");
        string phone = inputString("Телефон (+375XXXXXXXXX): ");
        if (!isValidPhone(phone))
            throw InputException("телефон должен быть в формате +375XXXXXXXXX");

        printInfo("Адрес доставки (доставка выполняется только по улицам Минска из справочника)");
        shared_ptr<Street> street = chooseStreet();
        string house = chooseHouse(*street);
        int flat = inputNumber("Квартира (0 - частный дом): ", 0, 9999);

        users.add(make_shared<Client>(login, password, name, phone, street->getName(), house, flat));
        saveAll();
        printSuccess("Регистрация прошла успешно. Теперь вы можете войти.");
    }

    //==================== Улицы и районы ====================

    shared_ptr<Street> DeliverySystem::chooseStreet() {
        if (streets.size() == 0)
            throw NotFoundException("улицы в справочнике");
        vector<shared_ptr<Street>> list = streets.sorted(byDistrict);
        printBoxHeader("УЛИЦЫ МИНСКА ДЛЯ ДОСТАВКИ", 56);
        string district;
        for (size_t i = 0; i < list.size(); i++) {
            if (list[i]->getDistrict() != district) {
                district = list[i]->getDistrict();
                setTempColor(CLR_YELLOW);
                cout << "  [" << district << " район]\n";
                restoreDefaultColor();
            }
            setTempColor(CLR_CYAN);
            cout << setw(5) << right << i + 1 << left << ". ";
            restoreDefaultColor();
            cout << list[i]->getName() << "\n";
        }
        int number = inputNumber("Номер улицы: ", 1, (int)list.size());
        return list[number - 1];
    }

    string DeliverySystem::chooseHouse(const Street& street) {
        const vector<string>& houses = street.getHouses();
        setTempColor(CLR_YELLOW);
        cout << "\nДома на улице " << street.getName() << ":\n";
        restoreDefaultColor();
        for (size_t i = 0; i < houses.size(); i++) {
            setTempColor(CLR_CYAN);
            cout << setw(4) << right << i + 1 << left << ". ";
            restoreDefaultColor();
            cout << "д. " << setw(6) << houses[i];
            if ((i + 1) % 5 == 0 || i + 1 == houses.size())
                cout << "\n";
        }
        int number = inputNumber("Номер дома в списке: ", 1, (int)houses.size());
        return houses[number - 1];
    }

    string DeliverySystem::districtOf(const string& streetName) {
        for (int i = 0; i < streets.size(); i++)
            if (streets.getAll()[i]->getName() == streetName)
                return streets.getAll()[i]->getDistrict();
        throw NotFoundException("улица \"" + streetName + "\" в справочнике");
    }

    void DeliverySystem::showStreets() {
        vector<shared_ptr<Street>> list = streets.sorted(byDistrict);
        string border = "+------+--------------------------+-----------------+------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "ID" << " | " << setw(24) << "Улица"
            << " | " << setw(15) << "Район" << " | " << setw(10) << "Дома" << " |\n";
        cout << border;
        restoreDefaultColor();
        for (size_t i = 0; i < list.size(); i++) {
            cout << "| " << setw(4) << list[i]->getId() << " | ";
            list[i]->print();
            cout << " |\n";
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
        printInfo("Всего улиц в справочнике: " + to_string(list.size()));
    }

    void DeliverySystem::addStreet() {
        string name = inputString("Название улицы (например, ул. Есенина): ");
        for (int i = 0; i < streets.size(); i++)
            if (toLower(streets.getAll()[i]->getName()) == toLower(name))
                throw InputException("такая улица уже есть в справочнике");
        setTempColor(CLR_YELLOW);
        cout << "Выберите район:\n";
        restoreDefaultColor();
        for (int i = 0; i < DISTRICT_COUNT; i++)
            cout << "  " << i + 1 << ". " << DISTRICTS[i] << endl;
        int number = inputNumber("Номер района: ", 1, DISTRICT_COUNT);

        vector<string> houses;
        while (true) {
            string line = inputString("Номера домов через пробел (не менее "
                + to_string(Street::MIN_HOUSES) + "): ");
            istringstream instr(line);
            string house;
            houses.clear();
            while (instr >> house) {
                bool repeated = false;
                for (size_t i = 0; i < houses.size(); i++)
                    if (houses[i] == house)
                        repeated = true;
                if (!repeated)
                    houses.push_back(house);
            }
            if ((int)houses.size() >= Street::MIN_HOUSES)
                break;
            printError("Ошибка! Введено разных домов: " + to_string(houses.size())
                + ", нужно не менее " + to_string(Street::MIN_HOUSES) + ".");
        }
        streets.add(make_shared<Street>(name, DISTRICTS[number - 1], houses));
        saveAll();
        printSuccess("Улица добавлена в справочник.");
    }

    void DeliverySystem::editStreet() {
        if (streets.size() == 0) {
            printWarning("Справочник улиц пуст.");
            return;
        }
        showStreets();
        int id = inputNumber("ID улицы для редактирования: ", 1, 1000000);
        shared_ptr<Street> street = streets.find(id);

        cout << "  1. Название улицы\n"
            << "  2. Район\n"
            << "  3. Список домов\n";
        int choice = inputNumber("Что изменить: ", 1, 3);

        if (choice == 1) {
            string oldName = street->getName();
            string newName = inputString("Новое название улицы: ");
            for (int i = 0; i < streets.size(); i++) {
                if (streets.getAll()[i]->getId() != id &&
                    toLower(streets.getAll()[i]->getName()) == toLower(newName))
                    throw InputException("такая улица уже есть в справочнике");
            }
            street->setName(newName);

            // Обновляем название улицы у клиентов и ресторанов, привязанных к ней
            for (int i = 0; i < users.size(); i++) {
                shared_ptr<Client> client = dynamic_pointer_cast<Client>(users.getAll()[i]);
                if (client && client->getStreet() == oldName)
                    client->setStreet(newName);
            }
            for (int i = 0; i < restaurants.size(); i++) {
                if (restaurants.getAll()[i]->getStreet() == oldName)
                    restaurants.getAll()[i]->setStreet(newName);
            }
        }
        else if (choice == 2) {
            setTempColor(CLR_YELLOW);
            cout << "Выберите новый район:\n";
            restoreDefaultColor();
            for (int i = 0; i < DISTRICT_COUNT; i++)
                cout << "  " << i + 1 << ". " << DISTRICTS[i] << endl;
            int number = inputNumber("Номер района: ", 1, DISTRICT_COUNT);
            street->setDistrict(DISTRICTS[number - 1]);
        }
        else {
            vector<string> houses;
            while (true) {
                string line = inputString("Новые номера домов через пробел (не менее "
                    + to_string(Street::MIN_HOUSES) + "): ");
                istringstream instr(line);
                string house;
                houses.clear();
                while (instr >> house) {
                    bool repeated = false;
                    for (size_t i = 0; i < houses.size(); i++)
                        if (houses[i] == house)
                            repeated = true;
                    if (!repeated)
                        houses.push_back(house);
                }
                if ((int)houses.size() >= Street::MIN_HOUSES)
                    break;
                printError("Ошибка! Введено разных домов: " + to_string(houses.size())
                    + ", нужно не менее " + to_string(Street::MIN_HOUSES) + ".");
            }
            street->setHouses(houses);
        }

        saveAll();
        printSuccess("Улица в справочнике изменена.");
    }

    //==================== Меню клиента ====================

    void DeliverySystem::clientMenu() {
        cart.clear();     // у каждого входа своя корзина
        while (true) {
            printBoxHeader("МЕНЮ КЛИЕНТА", 56);
            printMenuOption(1, "Список ресторанов", 56);
            printMenuOption(2, "Все блюда", 56);
            printMenuOption(3, "Поиск блюда по названию", 56);
            printMenuOption(4, "Сортировка блюд", 56);
            printMenuOption(5, "Фильтрация блюд", 56);
            printMenuOption(6, "Добавить блюда в корзину", 56);
            printMenuOption(7, "Корзина (позиций: " + to_string(cart.size()) + ")", 56);
            printMenuOption(8, "Удалить позицию из корзины", 56);
            printMenuOption(9, "Оформить заказ из корзины", 56);
            printMenuOption(10, "Мои заказы", 56);
            printMenuOption(11, "Отследить заказ", 56);
            printMenuOption(12, "Отменить заказ", 56);
            printMenuOption(13, "Изменить адрес доставки", 56);
            printMenuOption(0, "Выйти из аккаунта", 56);
            printMenuFooter(56);

            int choice = inputNumber("Ваш выбор: ", 0, 13);
            if (choice == 0)
                return;
            try {
                switch (choice) {
                case 1:  showRestaurants(); break;
                case 2:  showDishes(dishes.getAll()); break;
                case 3:  searchDishes(); break;
                case 4:  sortDishes(); break;
                case 5:  filterDishes(); break;
                case 6:  addToCart(); break;
                case 7:  cout << "\n" << cart; break;
                case 8:  removeFromCart(); break;
                case 9:  makeOrder(); break;
                case 10: showMyOrders(); break;
                case 11: trackOrder(); break;
                case 12: cancelOrder(); break;
                case 13: changeAddress(); break;
                }
            }
            catch (const DeliveryException& e) {
                printError(e.what());
            }
        }
    }

    //==================== Меню курьера ====================

    void DeliverySystem::courierMenu() {
        while (true) {
            printBoxHeader("МЕНЮ КУРЬЕРА", 56);
            printMenuOption(1, "Заказы, ожидающие доставки", 56);
            printMenuOption(2, "Взять следующий заказ", 56);
            printMenuOption(3, "Отметить заказ доставленным", 56);
            printMenuOption(4, "Мои доставки", 56);
            printMenuOption(0, "Выйти из аккаунта", 56);
            printMenuFooter(56);

            int choice = inputNumber("Ваш выбор: ", 0, 4);
            if (choice == 0)
                return;
            try {
                switch (choice) {
                case 1: showWaitingOrders(); break;
                case 2: takeOrder(); break;
                case 3: finishOrder(); break;
                case 4: showMyDeliveries(); break;
                }
            }
            catch (const DeliveryException& e) {
                printError(e.what());
            }
        }
    }

    //==================== Меню администратора ====================

    void DeliverySystem::adminMenu() {
        while (true) {
            printBoxHeader("МЕНЮ АДМИНИСТРАТОРА", 56);
            printMenuOption(1, "Список пользователей", 56);
            printMenuOption(2, "Добавить курьера или администратора", 56);
            printMenuOption(3, "Удалить пользователя", 56);
            printMenuOption(4, "Список ресторанов", 56);
            printMenuOption(5, "Добавить ресторан", 56);
            printMenuOption(6, "Редактировать ресторан", 56);
            printMenuOption(7, "Удалить ресторан", 56);
            printMenuOption(8, "Все блюда", 56);
            printMenuOption(9, "Добавить блюдо", 56);
            printMenuOption(10, "Редактировать блюдо", 56);
            printMenuOption(11, "Удалить блюдо", 56);
            printMenuOption(12, "Поиск блюда", 56);
            printMenuOption(13, "Сортировка блюд", 56);
            printMenuOption(14, "Фильтрация блюд", 56);
            printMenuOption(15, "Заказы (с фильтром по статусу)", 56);
            printMenuOption(16, "Отчёт о выручке ресторанов", 56);
            printMenuOption(17, "Справочник улиц Минска", 56);
            printMenuOption(18, "Добавить улицу в справочник", 56);
            printMenuOption(19, "Редактировать улицу в справочнике", 56);
            printMenuOption(0, "Выйти из аккаунта", 56);
            printMenuFooter(56);

            int choice = inputNumber("Ваш выбор: ", 0, 19);

         
            if (choice == 0)
                return;
            try {
                switch (choice) {
                case 1:  showUsers(); break;
                case 2:  addEmployee(); break;
                case 3:  deleteUser(); break;
                case 4:  showRestaurants(); break;
                case 5:  addRestaurant(); break;
                case 6:  editRestaurant(); break;
                case 7:  deleteRestaurant(); break;
                case 8:  showDishes(dishes.getAll()); break;
                case 9:  addDish(); break;
                case 10: editDish(); break;
                case 11: deleteDish(); break;
                case 12: searchDishes(); break;
                case 13: sortDishes(); break;
                case 14: filterDishes(); break;
                case 15: showAllOrders(); break;
                case 16: revenueReport(); break;
                case 17: showStreets(); break;
                case 18: addStreet(); break;
                case 19: editStreet(); break;
                }
            }
            catch (const DeliveryException& e) {
                printError(e.what());
            }
        }
    }

    //==================== Рестораны и блюда ====================

    string DeliverySystem::restaurantName(int id) {
        try {
            return restaurants.find(id)->getName();
        }
        catch (const NotFoundException&) {
            return "(удалён)";
        }
    }

    void DeliverySystem::showRestaurants() {
        showRestaurants(restaurants.getAll());
    }

    void DeliverySystem::showRestaurants(const vector<shared_ptr<Restaurant>>& list) {
        if (list.empty()) {
            printWarning("Ресторанов нет.");
            return;
        }
        string border = "+------+--------------------+----------------+----------------------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "ID" << " | " << setw(18) << "Название"
            << " | " << setw(14) << "Телефон" << " | " << setw(26) << "Адрес" << " |\n";
        cout << border;
        restoreDefaultColor();

        for (size_t i = 0; i < list.size(); i++) {
            list[i]->print();
            cout << endl;
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
    }

    void DeliverySystem::showDishes(const vector<shared_ptr<Dish>>& list) {
        if (list.empty()) {
            printWarning("Ничего не найдено.");
            return;
        }
        string border = "+------+------------------------+---------------+----------+--------------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "ID" << " | " << setw(22) << "Блюдо"
            << " | " << setw(13) << "Категория" << " | " << setw(8) << "Цена"
            << " | " << setw(18) << "Ресторан" << " |\n";
        cout << border;
        restoreDefaultColor();

        for (size_t i = 0; i < list.size(); i++) {
            cout << *list[i] << setw(18) << restaurantName(list[i]->getRestaurantId()) << " |\n";
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
        printInfo("Всего блюд: " + to_string(list.size()));
    }

    void DeliverySystem::searchDishes() {
        string text = inputString("Введите часть названия блюда: ");
        showDishes(dishes.find(text));
    }

    void DeliverySystem::sortDishes() {
        cout << "  1. По цене\n  2. По названию\n";
        int choice = inputNumber("Ваш выбор: ", 1, 2);
        if (choice == 1)
            showDishes(dishes.sorted(cheaperThan));
        else
            showDishes(dishes.sorted(byName));
    }

    void DeliverySystem::filterDishes() {
        cout << "  1. Блюда одного ресторана\n  2. Блюда в диапазоне цен\n";
        int choice = inputNumber("Ваш выбор: ", 1, 2);
        if (choice == 1) {
            showRestaurants();
            int id = inputNumber("ID ресторана: ", 1, 1000000);
            restaurants.find(id);       // проверка, что ресторан существует
            showDishes(dishes.filter(FromRestaurant(id)));
        }
        else {
            double minVal = inputNumber("Цена от: ", 0.0, 10000.0);
            double maxVal = inputNumber("Цена до: ", minVal, 10000.0);
            showDishes(dishes.filter(PriceRange(minVal, maxVal)));
        }
    }

    //==================== Функции клиента ====================

    string DeliverySystem::courierInfo(int courierId) {
        try {
            shared_ptr<User> courier = users.find(courierId);
            return courier->getFullName() + ", тел. " + courier->getPhone();
        }
        catch (const NotFoundException&) {
            return "(курьер удалён)";
        }
    }

    void DeliverySystem::showNotifications() {
        for (int i = 0; i < orders.size(); i++) {
            shared_ptr<Order> order = orders.getAll()[i];
            if (order->getClientId() != currentUser->getId())
                continue;
            if (order->getStatus() == WAITING)
                printWarning("Заказ № " + to_string(order->getId()) + " принят и ожидает свободного курьера.");
            else if (order->getStatus() == DELIVERING)
                printInfo("* Заказ № " + to_string(order->getId()) + " в пути. Курьер: "
                    + courierInfo(order->getCourierId()) + ". Ожидаемое время прибытия: "
                    + formatTime(order->getArrivalTime(), false));
        }
    }

    void DeliverySystem::addToCart() {
        showRestaurants();
        int restaurantId = inputNumber("ID ресторана (0 - отмена): ", 0, 1000000);
        if (restaurantId == 0)
            return;
        shared_ptr<Restaurant> restaurant = restaurants.find(restaurantId);
        vector<shared_ptr<Dish>> menu = dishes.filter(FromRestaurant(restaurantId));
        if (menu.empty()) {
            printWarning("В меню этого ресторана пока нет блюд.");
            return;
        }
        showDishes(menu);
        while (true) {
            int dishId = inputNumber("ID блюда (0 - закончить выбор): ", 0, 1000000);
            if (dishId == 0)
                break;
            try {
                shared_ptr<Dish> dish = dishes.find(dishId);
                if (dish->getRestaurantId() != restaurantId)
                    throw InputException("блюдо из другого ресторана - выберите его в меню того ресторана");
                int quantity = inputNumber("Количество: ", 1, 50);
                cart.add(*dish, restaurant->getName(), quantity);
                ostringstream msg;
                msg << fixed << setprecision(2) << "Добавлено в корзину. Сумма блюд: " << cart.getSum() << " BYN";
                printSuccess(msg.str());
            }
            catch (const DeliveryException& e) {
                printError(e.what());
            }
        }
        if (cart.getRestaurantIds().size() > 1) {
            ostringstream msg;
            msg << fixed << setprecision(2)
                << "В корзине блюда из " << cart.getRestaurantIds().size()
                << " ресторанов: за каждый дополнительный ресторан доплата "
                << Order::EXTRA_RESTAURANT << " BYN, доставка дольше на "
                << Order::EXTRA_MINUTES << " мин.";
            printWarning(msg.str());
        }
    }

    void DeliverySystem::removeFromCart() {
        if (cart.isEmpty()) {
            printWarning("Корзина пуста.");
            return;
        }
        cout << "\n" << cart;
        int number = inputNumber("Номер позиции для удаления (0 - отмена): ", 0, cart.size());
        if (number == 0)
            return;
        cart.remove(number);
        printSuccess("Позиция удалена.");
    }

    void DeliverySystem::makeOrder() {
        if (cart.isEmpty()) {
            printWarning("Корзина пуста. Сначала добавьте блюда (пункт 6).");
            return;
        }
        shared_ptr<Client> client = dynamic_pointer_cast<Client>(currentUser);

        // 1. Адрес доставки - только улица и дом из справочника
        string street = client->getStreet();
        string address = client->getAddress();
        cout << "Ваш адрес: ";
        setTempColor(CLR_YELLOW);
        cout << address << endl;
        restoreDefaultColor();

        cout << "  1. Доставить по этому адресу\n  2. Указать другой адрес\n";
        if (inputNumber("Ваш выбор: ", 1, 2) == 2) {
            shared_ptr<Street> chosen = chooseStreet();
            street = chosen->getName();
            string house = chooseHouse(*chosen);
            int flat = inputNumber("Квартира (0 - частный дом): ", 0, 9999);
            address = street + ", д. " + house;
            if (flat > 0)
                address += ", кв. " + to_string(flat);
        }
        string district = districtOf(street);

        // 2. Доплата за другой район: 10% от суммы блюд ресторанов из другого района
        double farSum = 0;
        const vector<OrderItem>& items = cart.getItems();
        for (size_t i = 0; i < items.size(); i++) {
            shared_ptr<Restaurant> restaurant = restaurants.find(items[i].restaurantId);
            if (districtOf(restaurant->getStreet()) != district)
                farSum += items[i].price * items[i].quantity;
        }
        Order order(client->getId(), address, district, cart, Order::calcFarFee(farSum));

        order.printCheck(cout);
        printInfo("Ресторанов в заказе: " + to_string(order.getRestaurantIds().size())
            + ", ориентировочное время в пути - "
            + to_string(Order::calcMinutes((int)order.getRestaurantIds().size())) + " мин.");
        cout << "  1. Подтвердить заказ\n  0. Вернуться в меню (корзина сохранится)\n";
        if (inputNumber("Ваш выбор: ", 0, 1) == 0)
            return;

        shared_ptr<Order> newOrder = make_shared<Order>(order);
        orders.add(newOrder);
        saveAll();
        cart.clear();

        // чек дописывается в конец файла (режим ios::app)
        ofstream fout("checks.txt", ios::out | ios::app);
        if (fout.is_open()) {
            fout << fixed << setprecision(2);
            newOrder->printCheck(fout);
            fout.close();
        }
        printSuccess("Заказ № " + to_string(newOrder->getId()) + " оформлен и ожидает курьера. Чек сохранён в файл checks.txt");
        printInfo("Следить за заказом можно в пункте \"Отследить заказ\".");
    }

    void DeliverySystem::showOrders(const vector<shared_ptr<Order>>& list) {
        if (list.empty()) {
            printWarning("Заказов нет.");
            return;
        }
        string border = "+------+------------------+-----------+------------------------------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "№" << " | " << setw(16) << "Статус"
            << " | " << setw(9) << "Сумма" << " | " << setw(34) << "Адрес" << " |\n";
        cout << border;
        restoreDefaultColor();

        for (size_t i = 0; i < list.size(); i++) {
            int st = list[i]->getStatus();
            if (st == WAITING) setTempColor(CLR_YELLOW);
            else if (st == DELIVERING) setTempColor(CLR_CYAN);
            else if (st == DELIVERED) setTempColor(CLR_GREEN);
            else if (st == CANCELLED) setTempColor(CLR_RED);

            list[i]->print();
            restoreDefaultColor();
            cout << endl;
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
    }

    void DeliverySystem::showMyOrders() {
        vector<shared_ptr<Order>> myOrders;
        for (int i = 0; i < orders.size(); i++)
            if (orders.getAll()[i]->getClientId() == currentUser->getId())
                myOrders.push_back(orders.getAll()[i]);
        showOrders(myOrders);
        if (myOrders.empty())
            return;

        int id = inputNumber("Номер заказа для просмотра чека (0 - назад): ", 0, 1000000);
        if (id == 0)
            return;
        shared_ptr<Order> order = orders.find(id);
        if (order->getClientId() != currentUser->getId())
            throw DeliveryException("Это не ваш заказ.");
        order->printCheck(cout);
    }

    void DeliverySystem::trackOrder() {
        int id = inputNumber("Номер заказа: ", 1, 1000000);
        shared_ptr<Order> order = orders.find(id);
        if (order->getClientId() != currentUser->getId())
            throw DeliveryException("Можно отслеживать только свой заказ.");
        string courier = order->getCourierId() == 0 ? "-" : courierInfo(order->getCourierId());
        order->printTracking(cout, courier);
    }

    void DeliverySystem::cancelOrder() {
        int id = inputNumber("Номер заказа для отмены: ", 1, 1000000);
        shared_ptr<Order> order = orders.find(id);
        if (order->getClientId() != currentUser->getId())
            throw DeliveryException("Можно отменить только свой заказ.");
        order->setStatus(CANCELLED);     // исключение, если заказ уже в пути
        saveAll();
        printSuccess("Заказ № " + to_string(id) + " отменён.");
    }

    void DeliverySystem::changeAddress() {
        shared_ptr<Client> client = dynamic_pointer_cast<Client>(currentUser);
        cout << "Текущий адрес: ";
        setTempColor(CLR_YELLOW);
        cout << client->getAddress() << " (" << districtOf(client->getStreet()) << " район)\n";
        restoreDefaultColor();

        shared_ptr<Street> street = chooseStreet();
        string house = chooseHouse(*street);
        int flat = inputNumber("Квартира (0 - частный дом): ", 0, 9999);
        client->setAddress(street->getName(), house, flat);
        saveAll();
        printSuccess("Адрес изменён: " + client->getAddress() + " (" + street->getDistrict() + " район)");
    }

    //==================== Функции курьера ====================

    void DeliverySystem::showWaitingOrders() {
        vector<shared_ptr<Order>> list = orders.filter(WithStatus(WAITING));
        if (list.empty()) {
            printWarning("Заказов, ожидающих доставки, нет.");
            return;
        }
        string border = "+------+---------------+------------------------------------+----------------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "№" << " | " << setw(13) << "Район"
            << " | " << setw(34) << "Адрес" << " | " << setw(20) << "Рестораны" << " |\n";
        cout << border;
        restoreDefaultColor();

        for (size_t i = 0; i < list.size(); i++) {
            cout << "| " << setw(4) << list[i]->getId() << " | " << setw(13) << list[i]->getDistrict()
                << " | " << setw(34) << list[i]->getAddress() << " | " << setw(20) << list[i]->getRestaurantsText() << " |\n";
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
    }

    void DeliverySystem::takeOrder() {
        shared_ptr<Courier> courier = dynamic_pointer_cast<Courier>(currentUser);
        if (courier->isBusy())
            throw DeliveryException("Сначала завершите текущую доставку.");

        queue<shared_ptr<Order>> waiting;
        for (int i = 0; i < orders.size(); i++)
            if (orders.getAll()[i]->getStatus() == WAITING)
                waiting.push(orders.getAll()[i]);
        if (waiting.empty()) {
            printWarning("Заказов, ожидающих доставки, нет.");
            return;
        }

        shared_ptr<Order> order = waiting.front();
        order->setCourier(courier->getId());
        order->setStatus(DELIVERING);
        courier->setBusy(true);
        saveAll();
        printSuccess("Вы взяли заказ № " + to_string(order->getId()) + ". В очереди осталось: "
            + to_string(waiting.size() - 1));
        printInfo("Доставить нужно примерно к " + formatTime(order->getArrivalTime(), false));
        order->printCheck(cout);
    }

    void DeliverySystem::finishOrder() {
        shared_ptr<Courier> courier = dynamic_pointer_cast<Courier>(currentUser);
        for (int i = 0; i < orders.size(); i++) {
            shared_ptr<Order> order = orders.getAll()[i];
            if (order->getCourierId() == courier->getId() && order->getStatus() == DELIVERING) {
                order->setStatus(DELIVERED);
                courier->addDelivery();
                courier->setBusy(false);
                saveAll();
                printSuccess("Заказ № " + to_string(order->getId()) + " доставлен.");
                return;
            }
        }
        printWarning("У вас нет заказов в пути.");
    }

    void DeliverySystem::showMyDeliveries() {
        vector<shared_ptr<Order>> list;
        for (int i = 0; i < orders.size(); i++)
            if (orders.getAll()[i]->getCourierId() == currentUser->getId())
                list.push_back(orders.getAll()[i]);
        showOrders(list);
    }

    //==================== Функции администратора ====================

    void DeliverySystem::showUsers() {
        string border = "+------+-------------+----------------------------+----------------+----------------+------------------------------------+\n";
        cout << "\n";
        setTempColor(CLR_CYAN);
        cout << border;
        cout << "| " << setw(4) << "ID" << " | " << setw(11) << "Логин"
            << " | " << setw(26) << "ФИО" << " | " << setw(14) << "Телефон"
            << " | " << setw(14) << "Роль" << " | " << setw(34) << "Доп. сведения" << " |\n";
        cout << border;
        restoreDefaultColor();

        for (int i = 0; i < users.size(); i++) {
            users.getAll()[i]->print();    // полиморфный вызов
            cout << endl;
        }
        setTempColor(CLR_CYAN);
        cout << border;
        restoreDefaultColor();
    }

    void DeliverySystem::addEmployee() {
        cout << "  1. Курьер\n  2. Администратор\n";
        int role = inputNumber("Роль: ", 1, 2);
        string login = inputString("Логин: ");
        if (loginExists(login))
            throw InputException("логин \"" + login + "\" уже занят");
        string password = inputPassword("Пароль: ");
        string name = inputString("ФИО: ");
        string phone = inputString("Телефон (+375XXXXXXXXX): ");

        if (role == 1)
            users.add(make_shared<Courier>(login, password, name, phone));
        else
            users.add(make_shared<Administrator>(login, password, name, phone));
        saveAll();
        printSuccess("Пользователь добавлен.");
    }

    void DeliverySystem::deleteUser() {
        showUsers();
        int id = inputNumber("ID пользователя для удаления: ", 1, 1000000);
        if (id == currentUser->getId())
            throw DeliveryException("Нельзя удалить самого себя.");
        users.remove(id);
        saveAll();
        printSuccess("Пользователь удалён.");
    }

    void DeliverySystem::addRestaurant() {
        string name = inputString("Название: ");
        printInfo("Адрес ресторана:");
        shared_ptr<Street> street = chooseStreet();
        string house = chooseHouse(*street);
        string phone = inputString("Телефон (+375XXXXXXXXX): ");
        restaurants.add(make_shared<Restaurant>(name, street->getName(), house, phone));
        saveAll();
        printSuccess("Ресторан добавлен.");
    }

    void DeliverySystem::editRestaurant() {
        showRestaurants();
        shared_ptr<Restaurant> restaurant = restaurants.find(inputNumber("ID ресторана: ", 1, 1000000));
        cout << "  1. Название\n  2. Адрес\n  3. Телефон\n";
        int choice = inputNumber("Что изменить: ", 1, 3);
        if (choice == 1)
            restaurant->setName(inputString("Новое название: "));
        else if (choice == 2) {
            shared_ptr<Street> street = chooseStreet();
            restaurant->setAddress(street->getName(), chooseHouse(*street));
        }
        else
            restaurant->setPhone(inputString("Новый телефон: "));
        saveAll();
        printSuccess("Ресторан изменён.");
    }

    void DeliverySystem::deleteRestaurant() {
        showRestaurants();
        int id = inputNumber("ID ресторана для удаления: ", 1, 1000000);
        restaurants.remove(id);
        vector<shared_ptr<Dish>> menu = dishes.filter(FromRestaurant(id));
        for (size_t i = 0; i < menu.size(); i++)
            dishes.remove(menu[i]->getId());
        saveAll();
        printSuccess("Ресторан и его блюда удалены.");
    }

    void DeliverySystem::addDish() {
        showRestaurants();
        int restaurantId = inputNumber("ID ресторана: ", 1, 1000000);
        restaurants.find(restaurantId);
        string name = inputString("Название блюда: ");
        string category = inputString("Категория: ");
        double price = inputNumber("Цена: ", 0.01, 10000.0);
        dishes.add(make_shared<Dish>(name, category, price, restaurantId));
        saveAll();
        printSuccess("Блюдо добавлено.");
    }

    void DeliverySystem::editDish() {
        showDishes(dishes.getAll());
        shared_ptr<Dish> dish = dishes.find(inputNumber("ID блюда: ", 1, 1000000));
        cout << "  1. Название\n  2. Категория\n  3. Цена\n";
        int choice = inputNumber("Что изменить: ", 1, 3);
        if (choice == 1)
            dish->setName(inputString("Новое название: "));
        else if (choice == 2)
            dish->setCategory(inputString("Новая категория: "));
        else
            dish->setPrice(inputNumber("Новая цена: ", 0.01, 10000.0));
        saveAll();
        printSuccess("Блюдо изменено.");
    }

    void DeliverySystem::deleteDish() {
        showDishes(dishes.getAll());
        dishes.remove(inputNumber("ID блюда для удаления: ", 1, 1000000));
        saveAll();
        printSuccess("Блюдо удалено.");
    }

    void DeliverySystem::showAllOrders() {
        cout << "  0. Все заказы\n  1. Ожидают\n  2. В пути\n  3. Доставлены\n  4. Отменены\n";
        int choice = inputNumber("Ваш выбор: ", 0, 4);
        if (choice == 0)
            showOrders(orders.getAll());
        else
            showOrders(orders.filter(WithStatus(choice - 1)));
    }

    void DeliverySystem::revenueReport() {
        int n = restaurants.size();
        if (n == 0) {
            printWarning("Ресторанов нет.");
            return;
        }
        RevenueReport report(n);
        for (int i = 0; i < n; i++)
            report.setName(i, restaurants.getAll()[i]->getName());

        for (int j = 0; j < orders.size(); j++) {
            shared_ptr<Order> order = orders.getAll()[j];
            if (order->getStatus() != DELIVERED)
                continue;
            for (int i = 0; i < n; i++) {
                double sum = order->getSumOf(restaurants.getAll()[i]->getId());
                if (sum > 0)
                    report.addOrder(i, sum);
            }
        }

        cout << "\n";
        setTempColor(CLR_YELLOW);
        cout << report;
        restoreDefaultColor();

        ofstream fout("report.txt");
        if (!fout.is_open())
            throw FileException("не удалось создать файл report.txt");
        fout << report;
        if (fout.fail())
            throw FileException("ошибка записи в файл report.txt");
        fout.close();
        printSuccess("Отчёт сохранён в файл report.txt");
    }

}