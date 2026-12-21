#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "document.hpp"
#include "text.hpp"

struct Posting { // это всё, что индекс знает об одном слове 
    int df = 0; // document frequency — в скольких разных документах встречается слово
    std::map<int, std::vector<std::uint32_t>> positions;// Для каждого docId, где слово есть,
    // список позиций слова в последовательности токенов этого документа
    const std::vector<std::uint32_t>* inDocument(int docId) const;
};

class InvertedIndex {
public:
    void build(const std::vector<Document>& documents, const ITokenizer& tokenizer);

    const Posting* find(const std::string& term) const; // Найти запись о термине, вернёт указатель или nullptr
    const std::vector<Document>& documents() const { return docs_; } // Доступ к документам вернёт ссылку на внутренний вектор
    int documentCount() const { return static_cast<int>(docs_.size()); }
    std::size_t termCount() const { return index_.size(); } // колво разных терминов

private:
    void clear();

    std::unordered_map<std::string, Posting> index_; // инвертированный индекс (хэш таблица)
    std::vector<Document> docs_; // копия загруженных документов
};
