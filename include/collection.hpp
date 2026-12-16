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

    const std::string& root() const { return root_; }
    std::vector<CollectionInfo> listCollections() const;
    std::string collectionPath(const std::string& name) const;
    std::vector<Document> loadDocuments(const std::string& name) const;

private:
    std::string root_;
};
