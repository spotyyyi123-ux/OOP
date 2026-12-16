#include "search.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <utility>

namespace {

bool isContinuationByte(char symbol) {
    return (static_cast<unsigned char>(symbol) & 0xC0) == 0x80;
}

std::size_t countTermOccurrences(const InvertedIndex& index,
                                 const std::vector<std::string>& terms) {
    std::size_t total = 0;
    for (const std::string& term : terms) {
        const Posting* posting = index.find(term);
        if (posting == nullptr) {
            continue;
        }
        for (const auto& entry : posting->positions) {
            total += entry.second.size();
        }
    }
    return total;
}

}

double TfIdfRanker::score(const InvertedIndex& index, int docId,
                          const std::vector<std::string>& terms) const {
    const std::vector<Document>& docs = index.documents();
    if (docId < 0 || docId >= static_cast<int>(docs.size())) {
        return 0.0;
    }
    const Document& doc = docs[static_cast<std::size_t>(docId)];
    const double documentCount = static_cast<double>(index.documentCount());
    const double length = static_cast<double>(std::max<std::size_t>(1, doc.tokenCount()));

    double value = 0.0;
    for (const std::string& term : terms) {
        const Posting* posting = index.find(term);
        if (posting == nullptr) {
            continue;
        }
        const std::vector<std::uint32_t>* positions = posting->inDocument(docId);
        if (positions == nullptr) {
            continue;
        }
        const double tf = static_cast<double>(positions->size()) / length;
        const double idf =
            std::log((documentCount + 1.0) / (static_cast<double>(posting->df) + 1.0)) + 1.0;
        value += tf * idf;
    }
    return value;
}

std::vector<SearchResult> SearchEngine::search(const std::string& query, std::size_t topN,
                                               const IRanker& ranker) const {
    QueryParser parser(tokenizer_);
    const std::unique_ptr<QueryNode> tree = parser.parse(query);

    const std::set<int> matched = tree->evaluate(index_);
    lastMatchedCount_ = matched.size();
    std::vector<std::string> terms;
    tree->collectTerms(terms);
    std::sort(terms.begin(), terms.end());
    terms.erase(std::unique(terms.begin(), terms.end()), terms.end());
    lastTermOccurrenceCount_ = countTermOccurrences(index_, terms);

    std::vector<SearchResult> results;
    results.reserve(matched.size());
    for (const int docId : matched) {
        results.push_back(SearchResult{docId, ranker.score(index_, docId, terms), std::string()});
    }
    std::sort(results.begin(), results.end(), [](const SearchResult& left, const SearchResult& right) {
        if (left.score != right.score) {
            return left.score > right.score;
        }
        return left.docId < right.docId;
    });
    if (results.size() > topN) {
        results.resize(topN);
    }
    for (SearchResult& result : results) {
        result.snippet =
            makeSnippet(index_.documents()[static_cast<std::size_t>(result.docId)], terms);
    }
    return results;
}

std::vector<DocumentSearchResult> SearchEngine::searchInDocuments(
    const std::string& query, const std::vector<int>& docIds) const {
    QueryParser parser(tokenizer_);
    const std::unique_ptr<QueryNode> tree = parser.parse(query);

    const std::set<int> matched = tree->evaluate(index_);
    lastMatchedCount_ = matched.size();
    std::vector<std::string> terms;
    tree->collectTerms(terms);
    std::sort(terms.begin(), terms.end());
    terms.erase(std::unique(terms.begin(), terms.end()), terms.end());
    lastTermOccurrenceCount_ = countTermOccurrences(index_, terms);

    std::vector<DocumentSearchResult> results;
    results.reserve(docIds.size());
    for (const int docId : docIds) {
        DocumentSearchResult result;
        result.docId = docId;
        result.found = matched.find(docId) != matched.end();
        if (result.found) {
            for (const std::string& term : terms) {
                const Posting* posting = index_.find(term);
                if (posting == nullptr) {
                    continue;
                }
                const std::vector<std::uint32_t>* positions = posting->inDocument(docId);
                if (positions != nullptr) {
                    result.occurrences += positions->size();
                }
            }
            const Document& doc = index_.documents()[static_cast<std::size_t>(docId)];
            for (const std::string& term : terms) {
                const std::string snippet = makeSnippet(doc, {term});
                if (snippet.empty() ||
                    std::find(result.snippets.begin(), result.snippets.end(), snippet) !=
                        result.snippets.end()) {
                    continue;
                }
                result.snippets.push_back(snippet);
                if (result.snippets.size() >= 3) {
                    break;
                }
            }
            if (result.snippets.empty()) {
                result.snippets.push_back(makeSnippet(doc, {}));
            }
        }
        results.push_back(std::move(result));
    }
    return results;
}

std::string SearchEngine::makeSnippet(const Document& doc, const std::vector<std::string>& terms) {
    const std::string& text = doc.text();
    if (text.empty()) {
        return {};
    }
    const std::string lowered = toLowerUtf8(text);

    std::size_t found = std::string::npos;
    std::size_t foundLength = 0;
    for (const std::string& term : terms) {
        const std::string loweredTerm = toLowerUtf8(term);
        if (loweredTerm.empty()) {
            continue;
        }
        const std::size_t position = lowered.find(loweredTerm);
        if (position != std::string::npos) {
            found = position;
            foundLength = loweredTerm.size();
            break;
        }
    }

    constexpr std::size_t kContext = 70;
    std::size_t begin = 0;
    std::size_t end = std::min(text.size(), kContext * 2);
    if (found != std::string::npos) {
        begin = found > kContext ? found - kContext : 0;
        end = std::min(text.size(), found + foundLength + kContext);
    }
    while (begin > 0 && isContinuationByte(text[begin])) {
        --begin;
    }
    while (end < text.size() && isContinuationByte(text[end])) {
        ++end;
    }

    std::string body = text.substr(begin, end - begin);
    for (char& symbol : body) {
        if (symbol == '\n' || symbol == '\r' || symbol == '\t') {
            symbol = ' ';
        }
    }

    std::string result;
    if (begin > 0) {
        result += "...";
    }
    if (found == std::string::npos) {
        result += body;
    } else {
        const std::size_t relative = found - begin;
        result += body.substr(0, relative);
        result += '[';
        result += body.substr(relative, foundLength);
        result += ']';
        result += body.substr(relative + foundLength);
    }
    if (end < text.size()) {
        result += "...";
    }
    return result;
}
