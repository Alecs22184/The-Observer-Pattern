#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>

// Базовый класс наблюдателя
class Observer {
public:
    virtual ~Observer() = default;
    virtual void onWarning(const std::string& message) {}
    virtual void onError(const std::string& message) {}
    virtual void onFatalError(const std::string& message) {}
};

// Наблюдаемый класс
class Observable {
private:
    std::vector<Observer*> observers;

    // Вспомогательный метод для безопасного оповещения наблюдателей
    void safeNotify(void (Observer::* method)(const std::string&), const std::string& message) const {
        // Создаем копию вектора для безопасной итерации
        auto observersCopy = observers;

        for (auto observer : observersCopy) {
            // Проверяем, что наблюдатель все еще существует
            bool observerStillExists = std::find(observers.begin(), observers.end(), observer) != observers.end();
            if (observerStillExists) {
                (observer->*method)(message);
            }
        }
    }

public:
    virtual ~Observable() = default;

    void addObserver(Observer* observer) {
        observers.push_back(observer);
    }

    void removeObserver(Observer* observer) {
        auto it = std::find(observers.begin(), observers.end(), observer);
        if (it != observers.end()) {
            observers.erase(it);
        }
    }

    void warning(const std::string& message) const {
        safeNotify(&Observer::onWarning, message);
    }

    void error(const std::string& message) const {
        safeNotify(&Observer::onError, message);
    }

    void fatalError(const std::string& message) const {
        safeNotify(&Observer::onFatalError, message);
    }
};

// Наблюдатель для предупреждений (вывод в консоль)
class WarningObserver : public Observer {
public:
    void onWarning(const std::string& message) override {
        std::cout << "WARNING: " << message << std::endl;
    }
};

// Наблюдатель для ошибок (вывод в файл)
class ErrorObserver : public Observer {
private:
    std::string filePath;

public:
    explicit ErrorObserver(const std::string& path) : filePath(path) {}

    void onError(const std::string& message) override {
        std::ofstream file(filePath, std::ios::app);
        if (file.is_open()) {
            file << "ERROR: " << message << std::endl;
        }
        else {
            std::cerr << "Failed to open error log file: " << filePath << std::endl;
        }
    }
};

// Наблюдатель для фатальных ошибок (вывод в консоль и файл)
class FatalErrorObserver : public Observer {
private:
    std::string filePath;

public:
    explicit FatalErrorObserver(const std::string& path) : filePath(path) {}

    void onFatalError(const std::string& message) override {
        // Вывод в консоль
        std::cerr << "FATAL ERROR: " << message << std::endl;

        // Вывод в файл
        std::ofstream file(filePath, std::ios::app);
        if (file.is_open()) {
            file << "FATAL ERROR: " << message << std::endl;
        }
        else {
            std::cerr << "Failed to open fatal error log file: " << filePath << std::endl;
        }
    }
};

// Демонстрация использования
int main() {
    // Создаем наблюдаемый объект
    Observable logger;

    // Создаем наблюдателей
    WarningObserver warningObserver;
    ErrorObserver errorObserver("errors.log");
    FatalErrorObserver fatalErrorObserver("fatal_errors.log");

    // Подписываем наблюдателей
    logger.addObserver(&warningObserver);
    logger.addObserver(&errorObserver);
    logger.addObserver(&fatalErrorObserver);

    // Генерируем события
    logger.warning("Low disk space");
    logger.error("Network connection lost");
    logger.fatalError("System crash imminent");

    // Отписываем одного наблюдателя
    logger.removeObserver(&errorObserver);

    // Генерируем еще события
    logger.warning("High memory usage");
    logger.error("This error won't be logged to file");
    logger.fatalError("Critical system failure");

    return 0;
}