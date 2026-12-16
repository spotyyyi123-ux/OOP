#include "query.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace {

enum class TokenKind { Word, Phrase, LParen, RParen, And, Or, Not, End };

struct Lexeme {
    TokenKind kind;
    std::string text;
};

std::string upperAscii(const std::string& value) {
    std::string result = value;
    for (char& symbol : result) {
        if (symbol >= 'a' && symbol <= 'z') {
            symbol = static_cast<char>(symbol - 'a' + 'A');
        }
    }
    return result;
}

std::string describe(const Lexeme& lexeme) {
    switch (lexeme.kind) {
        case TokenKind::Word:
            return "слово \"" + lexeme.text + "\"";
        case TokenKind::Phrase:
            return "фраза \"" + lexeme.text + "\"";
        case TokenKind::LParen:
            return "(";
        case TokenKind::RParen:
            return ")";
        case TokenKind::And:
            return "AND";
        case TokenKind::Or:
            return "OR";
        case TokenKind::Not:
            return "NOT";
        case TokenKind::End:
            return "конец запроса";
    }
    return "?";
}

std::vector<Lexeme> lexQuery(const std::string& query, const ITokenizer& tokenizer) {
    std::vector<Lexeme> lexemes;
    std::size_t i = 0;
    while (i < query.size()) {
        const unsigned char symbol = static_cast<unsigned char>(query[i]);
        if (symbol == ' ' || symbol == '\t' || symbol == '\n' || symbol == '\r') {
            ++i;
            continue;
        }
        if (symbol == '(') {
            lexemes.push_back({TokenKind::LParen, "("});
            ++i;
            continue;
        }
        if (symbol == ')') {
            lexemes.push_back({TokenKind::RParen, ")"});
            ++i;
            continue;
        }
        if (symbol == '"') {
            const std::size_t start = i + 1;
            const std::size_t close = query.find('"', start);
            if (close == std::string::npos) {
                throw std::runtime_error("в запросе не закрыта кавычка");
            }
            const std::string phrase = query.substr(start, close - start);
            if (tokenizer.tokenize(phrase).empty()) {
                throw std::runtime_error("пустая фраза в запросе");
            }
            lexemes.push_back({TokenKind::Phrase, phrase});
            i = close + 1;
            continue;
        }

        const std::size_t start = i;
        while (i < query.size()) {
            const unsigned char next = static_cast<unsigned char>(query[i]);
            if (next == ' ' || next == '\t' || next == '\n' || next == '\r' || next == '(' ||
                next == ')' || next == '"') {
                break;
            }
            ++i;
        }
        const std::string word = query.substr(start, i - start);
        const std::string upper = upperAscii(word);
        if (upper == "AND") {
            lexemes.push_back({TokenKind::And, word});
        } else if (upper == "OR") {
            lexemes.push_back({TokenKind::Or, word});
        } else if (upper == "NOT") {
            lexemes.push_back({TokenKind::Not, word});
        } else if (!tokenizer.tokenize(word).empty()) {
            lexemes.push_back({TokenKind::Word, word});
        }
    }
    lexemes.push_back({TokenKind::End, ""});
    return lexemes;
}

class ParserImpl {
public:
    ParserImpl(std::vector<Lexeme> lexemes, const ITokenizer& tokenizer)
        : lexemes_(std::move(lexemes)), tokenizer_(tokenizer) {}

    std::unique_ptr<QueryNode> parse() {
        std::unique_ptr<QueryNode> root = parseOr();
        if (peek().kind != TokenKind::End) {
            throw std::runtime_error("неожиданный фрагмент запроса: " + describe(peek()));
        }
        return root;
    }

private:
    const Lexeme& peek() const { return lexemes_[position_]; }

    std::unique_ptr<QueryNode> parseOr() {
        std::unique_ptr<QueryNode> left = parseAnd();
        while (peek().kind == TokenKind::Or) {
            ++position_;
            std::unique_ptr<QueryNode> right = parseAnd();
            left = std::make_unique<OrNode>(std::move(left), std::move(right));
        }
        return left;
    }

    std::unique_ptr<QueryNode> parseAnd() {
        std::unique_ptr<QueryNode> left = parseNot();
        while (true) {
            const TokenKind kind = peek().kind;
            if (kind == TokenKind::And) {
                ++position_;
                left = std::make_unique<AndNode>(std::move(left), parseNot());
            } else if (kind == TokenKind::Word || kind == TokenKind::Phrase ||
                       kind == TokenKind::LParen || kind == TokenKind::Not) {
                left = std::make_unique<AndNode>(std::move(left), parseNot());
            } else {
                break;
            }
        }
        return left;
    }

    std::unique_ptr<QueryNode> parseNot() {
        if (peek().kind == TokenKind::Not) {
            ++position_;
            return std::make_unique<NotNode>(parseNot());
        }
        return parsePrimary();
    }

    std::unique_ptr<QueryNode> parsePrimary() {
        const Lexeme lexeme = peek();
        if (lexeme.kind == TokenKind::Word) {
            ++position_;
            return makeNode(tokenizer_.tokenize(lexeme.text));
        }
        if (lexeme.kind == TokenKind::Phrase) {
            ++position_;
            return makeNode(tokenizer_.tokenize(lexeme.text));
        }
        if (lexeme.kind == TokenKind::LParen) {
            ++position_;
            std::unique_ptr<QueryNode> inner = parseOr();
            if (peek().kind != TokenKind::RParen) {
                throw std::runtime_error("в запросе не закрыта скобка");
            }
            ++position_;
            return inner;
        }
        throw std::runtime_error("ожидался термин, фраза или скобка вместо: " + describe(lexeme));
    }

    static std::unique_ptr<QueryNode> makeNode(std::vector<std::string> tokens) {
        if (tokens.empty()) {
            throw std::runtime_error("пустой термин в запросе");
        }
        if (tokens.size() == 1) {
            return std::make_unique<TermNode>(std::move(tokens.front()));
        }
        return std::make_unique<PhraseNode>(std::move(tokens));
    }

    std::vector<Lexeme> lexemes_;
    const ITokenizer& tokenizer_;
    std::size_t position_ = 0;
};

}

std::unique_ptr<QueryNode> QueryParser::parse(const std::string& query) const {
    ParserImpl parser(lexQuery(query, tokenizer_), tokenizer_);
    return parser.parse();
}

std::set<int> TermNode::evaluate(const InvertedIndex& index) const {
    std::set<int> result;
    const Posting* posting = index.find(term_);
    if (posting == nullptr) {
        return result;
    }
    for (const auto& entry : posting->positions) {
        result.insert(entry.first);
    }
    return result;
}

void TermNode::collectTerms(std::vector<std::string>& terms) const {
    terms.push_back(term_);
}

std::set<int> PhraseNode::evaluate(const InvertedIndex& index) const {
    std::set<int> result;
    if (terms_.empty()) {
        return result;
    }

    std::vector<const Posting*> postings;
    postings.reserve(terms_.size());
    for (const std::string& term : terms_) {
        const Posting* posting = index.find(term);
        if (posting == nullptr) {
            return result;
        }
        postings.push_back(posting);
    }

    for (const auto& [docId, positions] : postings.front()->positions) {
        bool matched = false;
        for (const std::uint32_t start : positions) {
            bool sequence = true;
            for (std::size_t k = 1; k < postings.size(); ++k) {
                const std::vector<std::uint32_t>* found = postings[k]->inDocument(docId);
                const std::uint32_t expected = start + static_cast<std::uint32_t>(k);
                if (found == nullptr ||
                    !std::binary_search(found->begin(), found->end(), expected)) {
                    sequence = false;
                    break;
                }
            }
            if (sequence) {
                matched = true;
                break;
            }
        }
        if (matched) {
            result.insert(docId);
        }
    }
    return result;
}

void PhraseNode::collectTerms(std::vector<std::string>& terms) const {
    for (const std::string& term : terms_) {
        terms.push_back(term);
    }
}

std::set<int> NotNode::evaluate(const InvertedIndex& index) const {
    const std::set<int> excluded = child_->evaluate(index);
    std::set<int> result;
    for (int docId = 0; docId < index.documentCount(); ++docId) {
        if (excluded.find(docId) == excluded.end()) {
            result.insert(docId);
        }
    }
    return result;
}

void NotNode::collectTerms(std::vector<std::string>&) const {
}

std::set<int> AndNode::evaluate(const InvertedIndex& index) const {
    const std::set<int> left = left_->evaluate(index);
    const std::set<int> right = right_->evaluate(index);
    std::set<int> result;
    std::set_intersection(left.begin(), left.end(), right.begin(), right.end(),
                          std::inserter(result, result.end()));
    return result;
}

void AndNode::collectTerms(std::vector<std::string>& terms) const {
    left_->collectTerms(terms);
    right_->collectTerms(terms);
}

std::set<int> OrNode::evaluate(const InvertedIndex& index) const {
    const std::set<int> left = left_->evaluate(index);
    const std::set<int> right = right_->evaluate(index);
    std::set<int> result;
    std::set_union(left.begin(), left.end(), right.begin(), right.end(),
                   std::inserter(result, result.end()));
    return result;
}

void OrNode::collectTerms(std::vector<std::string>& terms) const {
    left_->collectTerms(terms);
    right_->collectTerms(terms);
}
