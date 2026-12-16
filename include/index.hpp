#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "document.hpp"
#include "text.hpp"

struct Posting {
    int df = 0;
    std::map<int, std::vector<std::uint32_t>> positions;

    const std::vector<std::uint32_t>* inDocument(int docId) const;
};

class InvertedIndex {
public:
    void build(const std::vector<Document>& documents, const ITokenizer& tokenizer);

    const Posting* find(const std::string& term) const;
    const std::vector<Document>& documents() const { return docs_; }
    int documentCount() const { return static_cast<int>(docs_.size()); }
    std::size_t termCount() const { return index_.size(); }

private:
    void clear();

    std::unordered_map<std::string, Posting> index_;
    std::vector<Document> docs_;
};
