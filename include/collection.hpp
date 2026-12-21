#pragma once

#include <string>
#include <utility>
#include <vector>

#include "document.hpp"

struct CollectionInfo {
    std::string name;
    int documentCount = 0;
};

class CollectionCatalog {
public:
    explicit CollectionCatalog(std::string root) : root_(std::move(root)) {}

    const std::string& root() const { return root_; } // возвращает путь по константной ссылке
    std::vector<CollectionInfo> listCollections() const; // возвращает список коллекций
    std::string collectionPath(const std::string& name) const; // собирает путь к коллекции
    std::vector<Document> loadDocuments(const std::string& name) const; // Загружает все .txt-файлы коллекции в вектор Document

private:
    std::string root_;
};
