//Что нам нужно?
//прочитать несколько файлов каждый в своем потоке
//обработать содержимое - посчитать слова и символы
//записать результат в новый файл
//синхронизировать потоки - основной поток ждет завершения остальных
//посчитать статистику - сколько файлов обработано и за какое время

#include <iostream>
#include <fstream>      // для работы с файлами
#include <string>       // для работы со строками
#include <thread>       // для создания потоков
#include <vector>       // для хранения потоков
#include <atomic>       // для атомарного счетчика
#include <chrono>       // для измерения времени
#include <mutex>        // для защиты вывода в консоль (опционально)
#include <sstream>      // для парсинга строк

// Функция обработки одного файла
void processFile(const std::string& filename, std::atomic<int>& counter, std::mutex& coutMutex) {
    // 1. Открываем исходный файл для чтения
    std::ifstream inputFile(filename);

    // Проверяем, открылся ли файл
    if (!inputFile.is_open()) {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cerr << "Ошибка: не удалось открыть файл " << filename << std::endl;
        counter++;  // Все равно увеличиваем счетчик, чтобы основной поток не ждал вечно
        return;
    }

    // 2. Читаем содержимое файла и считаем статистику
    std::string line;
    int wordCount = 0;
    int charCount = 0;

    // Читаем файл построчно
    while (std::getline(inputFile, line)) {
        // Считаем символы (включая пробелы)
        charCount += line.length();

        // Считаем слова (разбиваем строку на слова)
        std::istringstream iss(line);
        std::string word;
        while (iss >> word) {
            wordCount++;
        }
    }

    // Закрываем входной файл
    inputFile.close();

    // 3. Записываем результаты в выходной файл
    // Формируем имя выходного файла: processed_ + имя исходного файла
    std::string outputFilename = "processed_" + filename;
    std::ofstream outputFile(outputFilename);

    if (outputFile.is_open()) {
        outputFile << "Результаты обработки файла: " << filename << std::endl;
        outputFile << "----------------------------------------" << std::endl;
        outputFile << "Количество символов: " << charCount << std::endl;
        outputFile << "Количество слов: " << wordCount << std::endl;
        outputFile.close();
    } else {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cerr << "Ошибка: не удалось создать выходной файл " << outputFilename << std::endl;
    }

    // 4. Выводим результат в консоль (с защитой мьютексом, чтобы сообщения не перемешивались)
    {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cout << "Обработан файл: " << filename << std::endl;
        std::cout << "  - Символов: " << charCount << std::endl;
        std::cout << "  - Слов: " << wordCount << std::endl;
        std::cout << "  - Результат сохранен в: " << outputFilename << std::endl;
        std::cout << "----------------------------------------" << std::endl;
    }

    // 5. Увеличиваем счетчик обработанных файлов (атомарно!)
    counter++;
}

int main() {
    // 1. Список файлов для обработки
    std::vector<std::string> files = {
        "data1.txt",
        "data2.txt",
        "data3.txt"
    };

    // 2. Создаем атомарный счетчик обработанных файлов (начинаем с 0)
    std::atomic<int> processedCount{0};

    // 3. Создаем мьютекс для защиты вывода в консоль
    std::mutex coutMutex;

    // 4. Засекаем время начала выполнения
    auto startTime = std::chrono::high_resolution_clock::now();

    // 5. Создаем вектор для хранения потоков
    std::vector<std::thread> threads;

    // 6. Запускаем отдельный поток для каждого файла
    for (const auto& filename : files) {
        // Запускаем поток, передавая filename, counter и mutex по ссылке
        // std::ref нужен, чтобы передать ссылки в поток
        threads.emplace_back(processFile, filename, std::ref(processedCount), std::ref(coutMutex));
    }

    // 7. Ожидаем завершения всех потоков
    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();  // join() блокирует основной поток, пока поток t не завершится
        }
    }

    // 8. Засекаем время окончания
    auto endTime = std::chrono::high_resolution_clock::now();

    // 9. Вычисляем время выполнения в миллисекундах
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

    // 10. Выводим итоговую статистику
    std::cout << "\n========== ИТОГОВАЯ СТАТИСТИКА ==========" << std::endl;
    std::cout << "Обработано файлов: " << processedCount.load() << " из " << files.size() << std::endl;
    std::cout << "Общее время выполнения: " << duration.count() << " мс" << std::endl;
    std::cout << "=========================================" << std::endl;

    return 0;
}
