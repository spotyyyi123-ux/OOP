#pragma once

#include <string>
#include <vector>

class ITokenizer {
public:
    virtual ~ITokenizer() = default;
    virtual std::vector<std::string> tokenize(const std::string& text) const = 0;
};

std::string toLowerUtf8(const std::string& text);

class SimpleTokenizer : public ITokenizer {
public:
    std::vector<std::string> tokenize(const std::string& text) const override;
};

class StemmingTokenizer : public SimpleTokenizer {
public:
    std::vector<std::string> tokenize(const std::string& text) const override;
    static std::string stem(const std::string& word);
};
