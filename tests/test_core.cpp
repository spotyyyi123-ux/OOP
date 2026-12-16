#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "collection.hpp"
#include "document.hpp"
#include "index.hpp"
#include "query.hpp"
#include "search.hpp"
#include "text.hpp"

namespace fs = std::filesystem;

namespace {

std::vector<Document> makeDocuments() {
    std::vector<Document> documents;
    documents.emplace_back(
        0, "doc0.txt",
        "Полнотекстовый поиск по коллекции документов. Инвертированный индекс ускоряет поиск.");
    documents.emplace_back(
        1, "doc1.txt",
        "Индекс строится по документам. Ранжирование результатов выполняется по TF-IDF.");
    documents.emplace_back(2, "doc2.txt", "Нейронные сети и машинное обучение.");
    return documents;
}

class TempDirectory {
public:
    TempDirectory() : path_(fs::path(::testing::TempDir()) / "proekt_collection_test") {
        std::error_code error;
        fs::remove_all(path_, error);
        fs::create_directories(path_);
    }

    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

void writeFile(const fs::path& path, const std::string& text) {
    std::ofstream output(path, std::ios::binary);
    output << text;
}

}

TEST(TokenizerTest, LowercasesAndSplits) {
    SimpleTokenizer tokenizer;
    const std::vector<std::string> words = tokenizer.tokenize("Привет, МИР! 42");
    ASSERT_EQ(words.size(), 3u);
    EXPECT_EQ(words[0], "привет");
    EXPECT_EQ(words[1], "мир");
    EXPECT_EQ(words[2], "42");
}

TEST(TokenizerTest, KeepsSingleLetterForCppQuery) {
    SimpleTokenizer tokenizer;
    const std::vector<std::string> words = tokenizer.tokenize("C++");
    ASSERT_EQ(words.size(), 1u);
    EXPECT_EQ(words[0], "c");
}

TEST(TokenizerTest, LowercasesYoAndLatin) {
    EXPECT_EQ(toLowerUtf8("ЁЛКА Hello"), "ёлка hello");
}

TEST(StemmerTest, MergesRussianWordForms) {
    EXPECT_EQ(StemmingTokenizer::stem("документы"), "документ");
    EXPECT_EQ(StemmingTokenizer::stem("документов"), "документ");
    EXPECT_EQ(StemmingTokenizer::stem("документы"), StemmingTokenizer::stem("документов"));
}

TEST(IndexTest, BuildsDocumentsTermsAndPositions) {
    const std::vector<Document> documents = makeDocuments();
    const StemmingTokenizer tokenizer;
    InvertedIndex index;
    index.build(documents, tokenizer);

    EXPECT_EQ(index.documentCount(), 3);
    EXPECT_GT(index.termCount(), 0u);

    const Posting* posting = index.find("индекс");
    ASSERT_NE(posting, nullptr);
    EXPECT_EQ(posting->df, 2);
    EXPECT_NE(posting->inDocument(0), nullptr);
    EXPECT_NE(posting->inDocument(1), nullptr);
    EXPECT_EQ(posting->inDocument(2), nullptr);
    EXPECT_EQ(index.find("абракадабра"), nullptr);
}

class QueryTest : public ::testing::Test {
protected:
    void SetUp() override {
        documents_ = makeDocuments();
        index_.build(documents_, tokenizer_);
    }

    std::set<int> evaluate(const std::string& query) const {
        QueryParser parser(tokenizer_);
        const std::unique_ptr<QueryNode> tree = parser.parse(query);
        return tree->evaluate(index_);
    }

    std::vector<Document> documents_;
    StemmingTokenizer tokenizer_;
    InvertedIndex index_;
};

TEST_F(QueryTest, AndOperator) {
    const std::set<int> expected = {0, 1};
    EXPECT_EQ(evaluate("индекс AND документ"), expected);
}

TEST_F(QueryTest, OrOperator) {
    const std::set<int> expected = {0, 1, 2};
    EXPECT_EQ(evaluate("индекс OR нейронный"), expected);
}

TEST_F(QueryTest, NotOperator) {
    const std::set<int> expected = {2};
    EXPECT_EQ(evaluate("NOT индекс"), expected);
}

TEST_F(QueryTest, Parentheses) {
    const std::set<int> expected = {0, 1};
    EXPECT_EQ(evaluate("(индекс OR нейронный) AND документ"), expected);
}

TEST_F(QueryTest, PhraseRespectsOrder) {
    const std::set<int> expected = {0};
    EXPECT_EQ(evaluate("\"полнотекстовый поиск\""), expected);
    EXPECT_TRUE(evaluate("\"поиск полнотекстовый\"").empty());
}

TEST_F(QueryTest, InvalidQueriesThrow) {
    QueryParser parser(tokenizer_);
    EXPECT_THROW(parser.parse("индекс AND"), std::runtime_error);
    EXPECT_THROW(parser.parse("(индекс OR поиск"), std::runtime_error);
    EXPECT_THROW(parser.parse("\"незакрытая фраза"), std::runtime_error);
}

class SearchTest : public ::testing::Test {
protected:
    void SetUp() override {
        documents_ = makeDocuments();
        index_.build(documents_, tokenizer_);
    }

    std::vector<Document> documents_;
    StemmingTokenizer tokenizer_;
    InvertedIndex index_;
};

TEST_F(SearchTest, CollectionSearchRanksDocuments) {
    SearchEngine engine(index_, tokenizer_);
    const TfIdfRanker ranker;
    const std::vector<SearchResult> results = engine.search("индекс", 10, ranker);

    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(engine.lastMatchedCount(), 2u);
    for (const SearchResult& result : results) {
        EXPECT_TRUE(result.docId == 0 || result.docId == 1);
        EXPECT_FALSE(result.snippet.empty());
    }
    for (std::size_t i = 1; i < results.size(); ++i) {
        EXPECT_GE(results[i - 1].score, results[i].score);
    }
}

TEST_F(SearchTest, CollectionSearchCountsKeywordOccurrences) {
    SearchEngine engine(index_, tokenizer_);
    const TfIdfRanker ranker;
    engine.search("индекс", 10, ranker);
    EXPECT_EQ(engine.lastTermOccurrenceCount(), 2u);
    EXPECT_EQ(engine.lastMatchedCount(), 2u);
}

TEST_F(SearchTest, DocumentSearchReturnsOnlySelectedDocuments) {
    SearchEngine engine(index_, tokenizer_);
    const std::vector<DocumentSearchResult> results =
        engine.searchInDocuments("индекс", {0, 2});

    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].docId, 0);
    EXPECT_TRUE(results[0].found);
    EXPECT_GT(results[0].occurrences, 0u);
    EXPECT_FALSE(results[0].snippets.empty());
    EXPECT_EQ(results[1].docId, 2);
    EXPECT_FALSE(results[1].found);
    EXPECT_TRUE(results[1].snippets.empty());
}

TEST_F(SearchTest, DocumentSearchWithNoMatches) {
    SearchEngine engine(index_, tokenizer_);
    const std::vector<DocumentSearchResult> results =
        engine.searchInDocuments("абракадабра", {0, 1});
    ASSERT_EQ(results.size(), 2u);
    EXPECT_FALSE(results[0].found);
    EXPECT_FALSE(results[1].found);
}

TEST(CollectionCatalogTest, ListsCollectionsAndLoadsDocuments) {
    TempDirectory temp;
    const fs::path alpha = temp.path() / "alpha";
    const fs::path beta = temp.path() / "beta";
    fs::create_directories(alpha);
    fs::create_directories(beta);
    writeFile(alpha / "doc02.txt", "второй документ");
    writeFile(alpha / "doc01.txt", "первый документ");

    CollectionCatalog catalog(temp.path().u8string());
    const std::vector<CollectionInfo> collections = catalog.listCollections();
    ASSERT_EQ(collections.size(), 2u);
    EXPECT_EQ(collections[0].name, "alpha");
    EXPECT_EQ(collections[0].documentCount, 2);
    EXPECT_EQ(collections[1].name, "beta");
    EXPECT_EQ(collections[1].documentCount, 0);

    const std::vector<Document> documents = catalog.loadDocuments("alpha");
    ASSERT_EQ(documents.size(), 2u);
    EXPECT_EQ(documents[0].id(), 0);
    EXPECT_EQ(fs::u8path(documents[0].path()).filename().u8string(), "doc01.txt");
    EXPECT_EQ(documents[0].text(), "первый документ");
    EXPECT_EQ(documents[1].id(), 1);
    EXPECT_EQ(documents[1].text(), "второй документ");
    EXPECT_THROW(catalog.loadDocuments("missing"), std::runtime_error);
}
