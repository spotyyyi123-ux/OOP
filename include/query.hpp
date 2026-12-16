#pragma once

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "index.hpp"
#include "text.hpp"

class QueryNode {
public:
    virtual ~QueryNode() = default;
    virtual std::set<int> evaluate(const InvertedIndex& index) const = 0;
    virtual void collectTerms(std::vector<std::string>& terms) const = 0;
};

class TermNode : public QueryNode {
public:
    explicit TermNode(std::string term) : term_(std::move(term)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::string term_;
};

class PhraseNode : public QueryNode {
public:
    explicit PhraseNode(std::vector<std::string> terms) : terms_(std::move(terms)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::vector<std::string> terms_;
};

class NotNode : public QueryNode {
public:
    explicit NotNode(std::unique_ptr<QueryNode> child) : child_(std::move(child)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::unique_ptr<QueryNode> child_;
};

class AndNode : public QueryNode {
public:
    AndNode(std::unique_ptr<QueryNode> left, std::unique_ptr<QueryNode> right)
        : left_(std::move(left)), right_(std::move(right)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::unique_ptr<QueryNode> left_;
    std::unique_ptr<QueryNode> right_;
};

class OrNode : public QueryNode {
public:
    OrNode(std::unique_ptr<QueryNode> left, std::unique_ptr<QueryNode> right)
        : left_(std::move(left)), right_(std::move(right)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::unique_ptr<QueryNode> left_;
    std::unique_ptr<QueryNode> right_;
};

class QueryParser {
public:
    explicit QueryParser(const ITokenizer& tokenizer) : tokenizer_(tokenizer) {}

    std::unique_ptr<QueryNode> parse(const std::string& query) const;

private:
    const ITokenizer& tokenizer_;
};
