#include "index.hpp"

#include <cstdint>
#include <utility>

const std::vector<std::uint32_t>* Posting::inDocument(int docId) const {
    const auto it = positions.find(docId);
    return it == positions.end() ? nullptr : &it->second;
}

void InvertedIndex::clear() {
    index_.clear();
    docs_.clear();
}

void InvertedIndex::build(const std::vector<Document>& documents, const ITokenizer& tokenizer) {
    clear();
    docs_ = documents;

    std::unordered_map<std::string, Posting> built;
    for (Document& doc : docs_) {
        const std::vector<std::string> words = tokenizer.tokenize(doc.text());
        doc.setTokenCount(words.size());

        for (std::size_t position = 0; position < words.size(); ++position) {
            Posting& posting = built[words[position]];
            std::vector<std::uint32_t>& docPositions = posting.positions[doc.id()];
            if (docPositions.empty()) {
                ++posting.df;
            }
            docPositions.push_back(static_cast<std::uint32_t>(position));
        }
    }
    index_ = std::move(built);
}

const Posting* InvertedIndex::find(const std::string& term) const {
    const auto it = index_.find(term);
    return it == index_.end() ? nullptr : &it->second;
}
