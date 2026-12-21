#include "index.hpp"

#include <cstdint>
#include <utility>

const std::vector<std::uint32_t>* Posting::inDocument(int docId) const {
    const auto it = positions.find(docId);
    return it == positions.end() ? nullptr : &it->second;
}// возвращает указатель на std::vector<std::uint32_t> с позициями термина в этом документе, либо nullptr, если термина в документе нет.

void InvertedIndex::clear() {
    index_.clear();
    docs_.clear();
} // очистка

void InvertedIndex::build(const std::vector<Document>& documents, const ITokenizer& tokenizer) {
    clear();
    docs_ = documents;
    std::unordered_map<std::string, Posting> built;
    for (Document& doc : docs_) { // для каждого документа получаем вектор токенов
        const std::vector<std::string> words = tokenizer.tokenize(doc.text());
        doc.setTokenCount(words.size()); // запоминаем длину документа

        for (std::size_t position = 0; position < words.size(); ++position) { // проходимся по позициям
            Posting& posting = built[words[position]];
            std::vector<std::uint32_t>& docPositions = posting.positions[doc.id()];
            if (docPositions.empty()) {
                ++posting.df;
            }
            docPositions.push_back(static_cast<std::uint32_t>(position));
        }
    }
    index_ = std::move(built);
} // возвращает результат состояние обьекта (index и docs_)
// doc0: "кот и пёс"   токены [кот, и, пёс]
// doc1: "кот"         токены [кот]
// После build:
// "кот": df=2, positions={0:[0], 1:[0]}
// "и":   df=1, positions={0:[1]}
// "пёс": df=1, positions={0:[2]}
// documentCount() = 2, termCount() = 3
const Posting* InvertedIndex::find(const std::string& term) const {
    const auto it = index_.find(term);
    return it == index_.end() ? nullptr : &it->second; // указатель на запись о термине 
}
