// DeliverySystem.h - главный класс программы: данные и меню
#pragma once
#include "Storage.h"

namespace Delivery {

    class DeliverySystem {
        Storage<User> users;
        Storage<Restaurant> restaurants;
        Storage<Dish> dishes;
        Storage<Order> orders;
        Storage<Street> streets;        // справочник улиц Минска (файл streets.txt)
        shared_ptr<User> currentUser;   // кто сейчас вошёл в систему
        Cart cart;                      // корзина клиента

        DeliverySystem();               // закрытый конструктор (паттерн "Одиночка")

        // работа с файлами
        void loadAll();
        void saveAll();
        void createDemoData();
        void createStreets();

        // вход и регистрация
        void login();
        void registerClient();
        void colorSettingsMenu();                      // настройка цвета фона и текста
        bool loginExists(const string& login);

        // меню пользователей
        void clientMenu();
        void courierMenu();
        void adminMenu();

        // улицы и районы
        shared_ptr<Street> chooseStreet();             // выбор улицы по номеру из списка
        string chooseHouse(const Street& street);      // выбор дома по номеру из списка
        string districtOf(const string& streetName);   // район по названию улицы
        void showStreets();
        void addStreet();
        void editStreet();

        // рестораны и блюда (общие функции)
        void showRestaurants();
        void showRestaurants(const vector<shared_ptr<Restaurant>>& list);
        void showDishes(const vector<shared_ptr<Dish>>& list);
        void searchDishes();
        void sortDishes();
        void filterDishes();
        string restaurantName(int id);

        // функции клиента
        void addToCart();
        void removeFromCart();
        void makeOrder();
        void showMyOrders();
        void trackOrder();
        void cancelOrder();
        void changeAddress();
        void showNotifications();
        string courierInfo(int courierId);

        // функции курьера
        void showWaitingOrders();
        void takeOrder();
        void finishOrder();
        void showMyDeliveries();

        // функции администратора
        void showUsers();
        void addEmployee();
        void deleteUser();
        void addRestaurant();
        void editRestaurant();
        void deleteRestaurant();
        void addDish();
        void editDish();
        void deleteDish();
        void showAllOrders();
        void revenueReport();

        void showOrders(const vector<shared_ptr<Order>>& list);

    public:
        DeliverySystem(const DeliverySystem&) = delete;            // копирование запрещено
        DeliverySystem& operator=(const DeliverySystem&) = delete;

        static DeliverySystem& getInstance();   // единственный объект системы
        void run();
    };

}