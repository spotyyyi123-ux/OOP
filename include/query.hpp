#pragma once

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "index.hpp"
#include "text.hpp"
// запрос пользователя превращается в дерево объектов, и каждый объект умеет себя вычислить
class QueryNode { // узел дерева 
public:
    virtual ~QueryNode() = default;
    virtual std::set<int> evaluate(const InvertedIndex& index) const = 0; // вирт. функция вычисляет какие документы подходят под узел
    virtual void collectTerms(std::vector<std::string>& terms) const = 0; // все термы этого поддерева в вектора 
};

class TermNode : public QueryNode { // лист дерева - поиск слова в коллекции
public:
    explicit TermNode(std::string term) : term_(std::move(term)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override; // находит в индексе Posting для term_ и 
    // возвращает множество id документов, где оно встречается
    void collectTerms(std::vector<std::string>& terms) const override; // Добавление term_ в вектор

private:
    std::string term_;
};

class PhraseNode : public QueryNode { // узел фразы
public:
    explicit PhraseNode(std::vector<std::string> terms) : terms_(std::move(terms)) {} //Принимает готовый список термов (уже разбитых токенайзером), 
    // перемещает его в terms_

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::vector<std::string> terms_;
};

class NotNode : public QueryNode { // узел отрицания 
public:
    explicit NotNode(std::unique_ptr<QueryNode> child) : child_(std::move(child)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override;
    void collectTerms(std::vector<std::string>& terms) const override;

private:
    std::unique_ptr<QueryNode> child_;
};

class AndNode : public QueryNode { // Узел И
public:
    AndNode(std::unique_ptr<QueryNode> left, std::unique_ptr<QueryNode> right) // Принимает владение двумя детьми, перемещает их в left_ и right_
        : left_(std::move(left)), right_(std::move(right)) {}

    std::set<int> evaluate(const InvertedIndex& index) const override; // вызывает evaluate у левого и правого ребёнка и возвращает пересечение множеств
    void collectTerms(std::vector<std::string>& terms) const override; // рекурсивно собирает термы из левого, затем из правого ребёнка.

private:
    std::unique_ptr<QueryNode> left_;
    std::unique_ptr<QueryNode> right_;
};

class OrNode : public QueryNode { // Узел ИЛИ
public:
    OrNode(std::unique_ptr<QueryNode> left, std::unique_ptr<QueryNode> right)
        : left_(std::move(left)), right_(std::move(right)) {} // Точно такие же как в AndNode

    std::set<int> evaluate(const InvertedIndex& index) const override; // Обьединение
    void collectTerms(std::vector<std::string>& terms) const override; // рекурсивно собирает термы из обоих детей

private:
    std::unique_ptr<QueryNode> left_;
    std::unique_ptr<QueryNode> right_;
};

class QueryParser { // Сборщик самого дерева (Переводит из текста в дерево узлов)
public:
    explicit QueryParser(const ITokenizer& tokenizer) : tokenizer_(tokenizer) {}
    std::unique_ptr<QueryNode> parse(const std::string& query) const;

private:
    const ITokenizer& tokenizer_;
};
