#pragma once

#include <string>
#include <utility>
#include <vector>

#include "collection.hpp"
#include "text.hpp"

class Menu {
public:
    explicit Menu(std::string collectionsRoot) : catalog_(std::move(collectionsRoot)) {}

    void run();

private:
    int chooseCollection(const std::vector<CollectionInfo>& collections) const;
    void searchCollection(const CollectionInfo& collection);
    void searchDocuments(const CollectionInfo& collection);

    CollectionCatalog catalog_;
    StemmingTokenizer tokenizer_;
};
