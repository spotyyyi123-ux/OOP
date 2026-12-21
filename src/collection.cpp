#include "collection.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace fs = std::filesystem; // псевдоним пространства имён  

namespace {
bool isTextFile(const fs::path& path) { // Проверка что это .txt, работаем мы только с этим расширением
    const std::string extension = path.extension().string();
    return extension == ".txt" || extension == ".TXT";
}
}

std::vector<CollectionInfo> CollectionCatalog::listCollections() const { // функция для тогго чтобы вернуть список коллекции из чего состоит
    const fs::path root = fs::u8path(root_);
    std::error_code error;
    if (!fs::exists(root, error) || !fs::is_directory(root, error)) {
        return {};
    }

    std::vector<CollectionInfo> collections;
    for (const auto& entry : fs::directory_iterator(root)) {
        if (!entry.is_directory()) {
            continue;
        }
        int count = 0;
        for (const auto& file : fs::directory_iterator(entry.path())) {
            if (file.is_regular_file() && isTextFile(file.path())) {
                ++count;
            }
        }
        collections.push_back(CollectionInfo{entry.path().filename().u8string(), count});
    }
    std::sort(collections.begin(), collections.end(),
              [](const CollectionInfo& left, const CollectionInfo& right) {
                  return left.name < right.name;
              });
    return collections;
}

std::string CollectionCatalog::collectionPath(const std::string& name) const {
    return (fs::u8path(root_) / fs::u8path(name)).generic_u8string(); // вовзращает склеинную строку вида пути 
}
// документы коллекции, отсортированные по имени файла; у каждого поля id, path, text заполнены.
std::vector<Document> CollectionCatalog::loadDocuments(const std::string& name) const {
    const fs::path directory = fs::u8path(collectionPath(name));
    std::error_code error;
    if (!fs::exists(directory, error) || !fs::is_directory(directory, error)) {
        throw std::runtime_error("коллекция не найдена: " + name);
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file() && isTextFile(entry.path())) {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());

    std::vector<Document> documents;
    documents.reserve(files.size());
    for (const fs::path& file : files) {
        std::ifstream input(file, std::ios::binary);
        if (!input) {
            throw std::runtime_error("не удалось открыть файл: " + file.u8string());
        }
        std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF) {
            text.erase(0, 3);
        }
        documents.emplace_back(static_cast<int>(documents.size()), file.generic_u8string(),
                               std::move(text));
    }
    return documents;
}
