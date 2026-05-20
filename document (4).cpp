#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <cmath>
#include <algorithm>

using namespace std;

// ------------------------- Точка на плоскости -------------------------
class Point {
public:
    double x, y;
    Point(double x = 0, double y = 0) : x(x), y(y) {}

    // Евклидово расстояние между двумя точками
    double distanceTo(const Point& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        return sqrt(dx * dx + dy * dy);
    }
};

// ------------------------- Заказ (просто точка назначения) -------------------------
struct Order {
    Point target;  // координаты, куда нужно доставить
};

// ------------------------- Курьер -------------------------
class Courier {
public:
    int id;                     // уникальный идентификатор на складе
    double speed;               // км/ч

    enum Status { FREE, DELIVERING, RETURNING };
    Status status;              // текущее состояние

    Point targetPoint;          // текущая цель (точка доставки или склад)
    double remainingDistance;   // оставшееся расстояние до текущей цели

    Courier(int id, double spd) : id(id), speed(spd), status(FREE), remainingDistance(0) {}

    // Назначить заказ (вызывается складом)
    void assignOrder(const Order& order, const Point& warehouseLocation) {
        status = DELIVERING;
        targetPoint = order.target;
        remainingDistance = warehouseLocation.distanceTo(order.target);
    }

    // Обновление состояния за прошедшее время (часы)
    // Параметр warehouseLocation – координаты склада, к которому привязан курьер
    void update(double hours, const Point& warehouseLocation) {
        if (status == FREE) return;

        double remainingTime = hours;

        // Обрабатываем перемещение по этапам (может завершить доставку и начать возврат за одно обновление)
        while (remainingTime > 1e-9 && status != FREE) {
            double neededTime = remainingDistance / speed;

            if (neededTime <= remainingTime) {
                // Успеваем достичь текущей цели
                remainingTime -= neededTime;
                remainingDistance = 0.0;

                if (status == DELIVERING) {
                    // Доставка завершена – начинаем возврат на склад
                    Point deliveryPoint = targetPoint;  // запоминаем точку доставки
                    status = RETURNING;
                    targetPoint = warehouseLocation;    // новая цель – склад
                    remainingDistance = deliveryPoint.distanceTo(warehouseLocation);
                    // Если оставшееся время ещё есть, цикл продолжит обработку возврата
                } else if (status == RETURNING) {
                    // Возврат завершён – курьер свободен
                    status = FREE;
                    remainingDistance = 0.0;
                }
            } else {
                // Не успеваем достичь цели – просто приближаемся
                remainingDistance -= speed * remainingTime;
                remainingTime = 0.0;
            }
        }
    }

    // Оставшееся время до завершения текущей задачи (в часах)
    double getRemainingTime() const {
        if (status == FREE) return 0.0;
        return remainingDistance / speed;
    }

    string getStatusString() const {
        switch (status) {
            case FREE:       return "Free";
            case DELIVERING: return "Delivering";
            case RETURNING:  return "Returning";
        }
        return "";
    }
};

// ------------------------- Склад -------------------------
class Warehouse {
public:
    int id;
    Point location;
    vector<Courier> couriers;   // все курьеры склада
    queue<Order> orderQueue;    // очередь заказов (если нет свободных курьеров)
    int nextCourierId;

    Warehouse(int id, double x, double y) : id(id), location(x, y), nextCourierId(1) {}

    // Добавить курьера с заданной скоростью
    void addCourier(double speed) {
        couriers.emplace_back(nextCourierId++, speed);
    }

    // Удалить курьера по id (только если он свободен)
    bool removeCourier(int courierId) {
        auto it = find_if(couriers.begin(), couriers.end(),
                         [courierId](const Courier& c) { return c.id == courierId; });
        if (it == couriers.end()) return false;
        if (it->status != Courier::FREE) {
            cout << "Cannot remove busy courier!\n";
            return false;
        }
        couriers.erase(it);
        return true;
    }

    // Добавить новый заказ
    void addOrder(const Order& order) {
        // Ищем свободного курьера
        auto freeIt = find_if(couriers.begin(), couriers.end(),
                              [](const Courier& c) { return c.status == Courier::FREE; });
        if (freeIt != couriers.end()) {
            freeIt->assignOrder(order, location);
            cout << "Order assigned to courier " << freeIt->id << "\n";
        } else {
            orderQueue.push(order);
            cout << "Order added to queue (no free couriers)\n";
        }
    }

    // Выдать заказы из очереди всем освободившимся курьерам
    void dispatchOrders() {
        while (!orderQueue.empty()) {
            auto freeIt = find_if(couriers.begin(), couriers.end(),
                                  [](const Courier& c) { return c.status == Courier::FREE; });
            if (freeIt == couriers.end()) break;
            Order order = orderQueue.front();
            orderQueue.pop();
            freeIt->assignOrder(order, location);
            cout << "Assigned queued order to courier " << freeIt->id << "\n";
        }
    }

    // Промотка времени на складе: перемещаем всех курьеров, затем выдаём заказы из очереди
    void update(double hours) {
        for (auto& courier : couriers) {
            courier.update(hours, location);
        }
        dispatchOrders();
    }

    // Вывести всех курьеров с их статусами и прогрессом
    void showCouriers() const {
        cout << "Couriers on warehouse " << id << ":\n";
        for (const auto& c : couriers) {
            cout << "  ID: " << c.id << ", speed: " << c.speed << " km/h, status: " << c.getStatusString();
            if (c.status != Courier::FREE) {
                cout << ", remaining dist: " << c.remainingDistance << " km"
                     << ", remaining time: " << c.getRemainingTime() << " h";
            }
            cout << "\n";
        }
    }

    // Вывести только свободных курьеров
    void showFreeCouriers() const {
        cout << "Free couriers on warehouse " << id << ":\n";
        for (const auto& c : couriers) {
            if (c.status == Courier::FREE)
                cout << "  ID: " << c.id << ", speed: " << c.speed << " km/h\n";
        }
    }

    // Вывести очередь заказов
    void showOrderQueue() const {
        if (orderQueue.empty()) {
            cout << "Order queue is empty.\n";
            return;
        }
        cout << "Order queue (target points):\n";
        queue<Order> q = orderQueue;   // копия для вывода
        int idx = 1;
        while (!q.empty()) {
            Order o = q.front(); q.pop();
            cout << "  " << idx++ << ": (" << o.target.x << ", " << o.target.y << ")\n";
        }
    }
};

// ------------------------- Глобальное управление складами -------------------------
vector<Warehouse> warehouses;
int nextWarehouseId = 1;

// Найти склад по ID (вернуть указатель или nullptr)
Warehouse* findWarehouseById(int id) {
    for (auto& w : warehouses) {
        if (w.id == id) return &w;
    }
    return nullptr;
}

// ----- Меню: добавление / удаление складов -----
void addWarehouse() {
    double x, y;
    cout << "Enter warehouse coordinates (x y): ";
    cin >> x >> y;
    warehouses.emplace_back(nextWarehouseId++, x, y);
    cout << "Warehouse added with ID " << nextWarehouseId - 1 << "\n";
}

void removeWarehouse() {
    int id;
    cout << "Enter warehouse ID to remove: ";
    cin >> id;
    auto it = find_if(warehouses.begin(), warehouses.end(),
                      [id](const Warehouse& w) { return w.id == id; });
    if (it != warehouses.end()) {
        warehouses.erase(it);
        cout << "Warehouse removed.\n";
    } else {
        cout << "Warehouse not found.\n";
    }
}

void listWarehouses() {
    cout << "List of warehouses:\n";
    for (const auto& w : warehouses) {
        cout << "ID: " << w.id << ", location: (" << w.location.x << ", " << w.location.y << ")\n";
    }
}

// ----- Управление курьерами на складе -----
void addCourierToWarehouse() {
    int wid;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    double speed;
    cout << "Enter courier speed (km/h): ";
    cin >> speed;
    if (speed <= 0) {
        cout << "Speed must be positive.\n";
        return;
    }
    w->addCourier(speed);
    cout << "Courier added.\n";
}

void removeCourierFromWarehouse() {
    int wid, cid;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    cout << "Enter courier ID to remove: ";
    cin >> cid;
    if (w->removeCourier(cid))
        cout << "Courier removed.\n";
    else
        cout << "Courier not found or busy.\n";
}

// ----- Заказы -----
void addOrder() {
    int wid;
    double x, y;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    cout << "Enter order target coordinates (x y): ";
    cin >> x >> y;
    Order order{Point(x, y)};
    w->addOrder(order);
}

// ----- Просмотр информации -----
void showWarehouseCouriers() {
    int wid;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    w->showCouriers();
}

void showFreeCouriers() {
    int wid;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    w->showFreeCouriers();
}

void showOrderQueue() {
    int wid;
    cout << "Enter warehouse ID: ";
    cin >> wid;
    Warehouse* w = findWarehouseById(wid);
    if (!w) {
        cout << "Warehouse not found.\n";
        return;
    }
    w->showOrderQueue();
}

// ----- Промотка времени -----
void advanceTime() {
    double hours;
    cout << "Enter number of hours to advance: ";
    cin >> hours;
    if (hours <= 0) {
        cout << "Time must be positive.\n";
        return;
    }
    for (auto& w : warehouses) {
        w.update(hours);
    }
    cout << "Time advanced by " << hours << " hours.\n";
}

// ----- Главное меню -----
void printMenu() {
    cout << "\n=== Delivery Service 'Samokat' ===\n";
    cout << "1. Add warehouse\n";
    cout << "2. Remove warehouse\n";
    cout << "3. List all warehouses\n";
    cout << "4. Add courier to warehouse\n";
    cout << "5. Remove courier from warehouse\n";
    cout << "6. Add order\n";
    cout << "7. Show couriers on warehouse (all statuses)\n";
    cout << "8. Show free couriers on warehouse\n";
    cout << "9. Show order queue of warehouse\n";
    cout << "10. Advance time\n";
    cout << "0. Exit\n";
    cout << "Choose action: ";
}

int main() {
    int choice;
    do {
        printMenu();
        cin >> choice;
        switch (choice) {
            case 1: addWarehouse(); break;
            case 2: removeWarehouse(); break;
            case 3: listWarehouses(); break;
            case 4: addCourierToWarehouse(); break;
            case 5: removeCourierFromWarehouse(); break;
            case 6: addOrder(); break;
            case 7: showWarehouseCouriers(); break;
            case 8: showFreeCouriers(); break;
            case 9: showOrderQueue(); break;
            case 10: advanceTime(); break;
            case 0: cout << "Exiting...\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);
    return 0;
}
