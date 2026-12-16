#include "menu.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "index.hpp"
#include "search.hpp"

namespace {

namespace fs = std::filesystem;

std::string trim(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string promptLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return {};
    }
    return trim(line);
}

std::string fileName(const std::string& path) {
    return fs::u8path(path).filename().u8string();
}

int parseNumber(const std::string& text, const std::string& message) {
    try {
        std::size_t position = 0;
        const int value = std::stoi(text, &position);
        if (position != text.size()) {
            throw std::invalid_argument("trailing");
        }
        return value;
    } catch (const std::exception&) {
        throw std::runtime_error(message);
    }
}

std::vector<int> parseNumbers(const std::string& text) {
    std::istringstream input(text);
    std::vector<int> numbers;
    int value = 0;
    while (input >> value) {
        numbers.push_back(value);
    }
    if (!input.eof() || numbers.empty()) {
        throw std::runtime_error("нужно ввести номера документов через пробел");
    }
    return numbers;
}

bool askAnotherQuery() {
    const std::string answer = promptLine("\nСовпадений нет. 1 - другое слово, 0 - выйти в меню: ");
    return answer == "1";
}

}

void Menu::run() {
    while (true) {
        std::cout << "\n=== Поиск по коллекции документов ===\n"
                  << "1 - Поиск по коллекции\n"
                  << "2 - Поиск по документу\n"
                  << "0 - Выход\n"
                  << "> ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            break;
        }
        const std::string command = trim(line);
        if (command == "0") {
            break;
        }
        if (command != "1" && command != "2") {
            std::cout << "Неизвестная команда.\n";
            continue;
        }

        try {
            const std::vector<CollectionInfo> collections = catalog_.listCollections();
            if (collections.empty()) {
                std::cout << "Коллекции не найдены в папке: " << catalog_.root() << '\n';
                continue;
            }
            const int choice = chooseCollection(collections);
            if (choice == 0) {
                continue;
            }
            const CollectionInfo& collection = collections[static_cast<std::size_t>(choice - 1)];
            if (command == "1") {
                searchCollection(collection);
            } else {
                searchDocuments(collection);
            }
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

int Menu::chooseCollection(const std::vector<CollectionInfo>& collections) const {
    std::cout << "\nКоллекции:\n";
    for (std::size_t i = 0; i < collections.size(); ++i) {
        std::cout << (i + 1) << " - " << collections[i].name << " ("
                  << collections[i].documentCount << " файлов)\n";
    }
    std::cout << "0 - Назад\n";
    const std::string input = promptLine("Выберите коллекцию: ");
    if (input.empty()) {
        return 0;
    }
    const int number = parseNumber(input, "нужен номер коллекции");
    if (number == 0) {
        return 0;
    }
    if (number < 1 || number > static_cast<int>(collections.size())) {
        throw std::runtime_error("коллекции с таким номером нет");
    }
    return number;
}

void Menu::searchCollection(const CollectionInfo& collection) {
    const std::vector<Document> documents = catalog_.loadDocuments(collection.name);
    if (documents.empty()) {
        std::cout << "В коллекции \"" << collection.name << "\" нет .txt-документов.\n";
        return;
    }
    InvertedIndex index;
    index.build(documents, tokenizer_);
    SearchEngine engine(index, tokenizer_);
    const TfIdfRanker ranker;

    while (true) {
        const std::string query = promptLine("\nЗапрос: ");
        if (query.empty()) {
            return;
        }
        const std::vector<SearchResult> results = engine.search(query, 5, ranker);

        std::cout << "\nКоллекция: " << collection.name << " (" << documents.size()
                  << " документов)\n"
                  << "Ключевых слов в коллекции: " << index.termCount() << "\n"
                  << "Вхождений ключевых слов в коллекции: " << engine.lastTermOccurrenceCount()
                  << "\n"
                  << "Найдено документов: " << engine.lastMatchedCount()
                  << ", показано: " << results.size() << "\n";
        if (results.empty()) {
            std::cout << "Ничего не найдено.\n";
            if (!askAnotherQuery()) {
                return;
            }
            continue;
        }
        for (std::size_t i = 0; i < results.size(); ++i) {
            const SearchResult& result = results[i];
            const Document& document =
                index.documents()[static_cast<std::size_t>(result.docId)];
            std::cout << (i + 1) << ". " << std::fixed << std::setprecision(4) << result.score
                      << "  " << fileName(document.path()) << '\n'
                      << "   " << result.snippet << "\n";
            std::cout << std::defaultfloat;
        }
        return;
    }
}

void Menu::searchDocuments(const CollectionInfo& collection) {
    const std::vector<Document> documents = catalog_.loadDocuments(collection.name);
    if (documents.empty()) {
        std::cout << "В коллекции \"" << collection.name << "\" нет .txt-документов.\n";
        return;
    }

    std::cout << "\nКоллекция: " << collection.name << " (" << documents.size() << " файлов)\n"
              << "Документы:\n";
    for (std::size_t i = 0; i < documents.size(); ++i) {
        std::cout << std::setw(2) << (i + 1) << " - " << fileName(documents[i].path()) << '\n';
    }
    std::cout << " 0 - Назад\n";

    const std::string input = promptLine("Номера документов (через пробел): ");
    if (input.empty() || input == "0") {
        return;
    }
    const std::vector<int> numbers = parseNumbers(input);
    std::vector<int> docIds;
    std::set<int> seen;
    for (const int number : numbers) {
        if (number < 1 || number > static_cast<int>(documents.size())) {
            throw std::runtime_error("документа с таким номером нет: " + std::to_string(number));
        }
        if (seen.insert(number).second) {
            docIds.push_back(number - 1);
        }
    }

    InvertedIndex index;
    index.build(documents, tokenizer_);
    SearchEngine engine(index, tokenizer_);

    while (true) {
        const std::string query = promptLine("\nЗапрос: ");
        if (query.empty()) {
            return;
        }
        const std::vector<DocumentSearchResult> results =
            engine.searchInDocuments(query, docIds);
        bool anyFound = false;
        for (const DocumentSearchResult& result : results) {
            if (result.found) {
                anyFound = true;
                break;
            }
        }
        if (!anyFound) {
            std::cout << "\nВ выбранных документах совпадений с запросом нет.\n";
            if (!askAnotherQuery()) {
                return;
            }
            continue;
        }
        for (const DocumentSearchResult& result : results) {
            const Document& document =
                index.documents()[static_cast<std::size_t>(result.docId)];
            std::cout << "\nДокумент " << (result.docId + 1) << " ("
                      << fileName(document.path()) << "): ";
            if (!result.found) {
                std::cout << "совпадений нет\n";
                continue;
            }
            if (result.occurrences == 0) {
                std::cout << "документ подходит под запрос\n";
            } else {
                std::cout << "вхождений: " << result.occurrences << '\n';
            }
            for (const std::string& snippet : result.snippets) {
                std::cout << "  " << snippet << '\n';
            }
        }
        return;
    }
}
