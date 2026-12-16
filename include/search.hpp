#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "index.hpp"
#include "query.hpp"
#include "text.hpp"

struct SearchResult {
    int docId = 0;
    double score = 0.0;
    std::string snippet;
};

struct DocumentSearchResult {
    int docId = 0;
    bool found = false;
    std::size_t occurrences = 0;
    std::vector<std::string> snippets;
};

class IRanker {
public:
    virtual ~IRanker() = default;
    virtual double score(const InvertedIndex& index, int docId,
                         const std::vector<std::string>& terms) const = 0;
};

class TfIdfRanker : public IRanker {
public:
    double score(const InvertedIndex& index, int docId,
                 const std::vector<std::string>& terms) const override;
};

class SearchEngine {
public:
    SearchEngine(const InvertedIndex& index, const ITokenizer& tokenizer)
        : index_(index), tokenizer_(tokenizer) {}

    std::vector<SearchResult> search(const std::string& query, std::size_t topN,
                                     const IRanker& ranker) const;
    std::vector<DocumentSearchResult> searchInDocuments(const std::string& query,
                                                        const std::vector<int>& docIds) const;

    std::size_t lastMatchedCount() const { return lastMatchedCount_; }
    std::size_t lastTermOccurrenceCount() const { return lastTermOccurrenceCount_; }

private:
    static std::string makeSnippet(const Document& doc, const std::vector<std::string>& terms);

    const InvertedIndex& index_;
    const ITokenizer& tokenizer_;
    mutable std::size_t lastMatchedCount_ = 0;
    mutable std::size_t lastTermOccurrenceCount_ = 0;
};
