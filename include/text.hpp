#pragma once

#include <string>
#include <vector>

class ITokenizer { // абстрактный интерфейс (чисто виртуальный tokenize)
public:
    virtual ~ITokenizer() = default;
    virtual std::vector<std::string> tokenize(const std::string& text) const = 0;
};

std::string toLowerUtf8(const std::string& text);

class SimpleTokenizer : public ITokenizer { // базовая реализация: разбить на слова, нижний регистр
public:
    std::vector<std::string> tokenize(const std::string& text) const override;
};

class StemmingTokenizer : public SimpleTokenizer { // расширение: то же + стемминг
public:
    std::vector<std::string> tokenize(const std::string& text) const override; // возвращает вектор токенов по значению
    static std::string stem(const std::string& word);
};
