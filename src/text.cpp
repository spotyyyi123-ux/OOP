#include "text.hpp"

namespace {

bool isContinuationByte(unsigned char value) {
    return (value & 0xC0) == 0x80;
}

std::u32string decodeUtf8(const std::string& text) {
    std::u32string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        char32_t codePoint = 0;
        int length = 0;
        if (first < 0x80) {
            codePoint = first;
            length = 1;
        } else if ((first & 0xE0) == 0xC0) {
            codePoint = first & 0x1F;
            length = 2;
        } else if ((first & 0xF0) == 0xE0) {
            codePoint = first & 0x0F;
            length = 3;
        } else if ((first & 0xF8) == 0xF0) {
            codePoint = first & 0x07;
            length = 4;
        } else {
            ++i;
            continue;
        }
        if (i + static_cast<std::size_t>(length) > text.size()) {
            break;
        }
        bool valid = true;
        for (int k = 1; k < length; ++k) {
            const unsigned char next = static_cast<unsigned char>(text[i + static_cast<std::size_t>(k)]);
            if (!isContinuationByte(next)) {
                valid = false;
                break;
            }
            codePoint = (codePoint << 6) | (next & 0x3F);
        }
        if (!valid) {
            ++i;
            continue;
        }
        result.push_back(codePoint);
        i += static_cast<std::size_t>(length);
    }
    return result;
}

std::string encodeUtf8(const std::u32string& text) {
    std::string result;
    result.reserve(text.size() * 2);
    for (char32_t codePoint : text) {
        if (codePoint < 0x80) {
            result.push_back(static_cast<char>(codePoint));
        } else if (codePoint < 0x800) {
            result.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            result.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else if (codePoint < 0x10000) {
            result.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
            result.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else {
            result.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
            result.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }
    return result;
}

char32_t toLowerCodePoint(char32_t codePoint) {
    if (codePoint >= U'A' && codePoint <= U'Z') {
        return codePoint + 32;
    }
    if (codePoint >= 0x410 && codePoint <= 0x42F) {
        return codePoint + 32;
    }
    if (codePoint == 0x401) {
        return 0x451;
    }
    return codePoint;
}

bool isWordCodePoint(char32_t codePoint) {
    if (codePoint < 0x80) {
        return (codePoint >= U'a' && codePoint <= U'z') || (codePoint >= U'0' && codePoint <= U'9');
    }
    return codePoint >= 0x400 && codePoint <= 0x4FF;
}

}

std::string toLowerUtf8(const std::string& text) {
    const std::u32string decoded = decodeUtf8(text);
    std::u32string lowered;
    lowered.reserve(decoded.size());
    for (char32_t codePoint : decoded) {
        lowered.push_back(toLowerCodePoint(codePoint));
    }
    return encodeUtf8(lowered);
}

std::vector<std::string> SimpleTokenizer::tokenize(const std::string& text) const {
    std::vector<std::string> words;
    std::u32string current;
    auto flush = [&words, &current]() {
        if (!current.empty()) {
            words.push_back(encodeUtf8(current));
        }
        current.clear();
    };
    for (char32_t codePoint : decodeUtf8(text)) {
        const char32_t lowered = toLowerCodePoint(codePoint);
        if (isWordCodePoint(lowered)) {
            current.push_back(lowered);
        } else {
            flush();
        }
    }
    flush();
    return words;
}

std::string StemmingTokenizer::stem(const std::string& word) {
    static const std::u32string kEndings[] = {
        U"ами", U"ями", U"ого", U"его", U"ому", U"ему", U"ыми", U"ими",
        U"ая",  U"яя",  U"ое",  U"ее",  U"ые",  U"ие",  U"ам",  U"ям",
        U"ах",  U"ях",  U"ов",  U"ев",  U"ия",  U"ии",  U"ью",  U"ья",
        U"ье",  U"ой",  U"ый",  U"ий",  U"ую",  U"юю",  U"ею",  U"ых",
        U"их",  U"а",   U"я",   U"о",   U"е",   U"ы",   U"и",   U"у",
        U"ю",   U"ь",
        U"ing", U"ed",  U"ly",  U"es",  U"s",
    };

    const std::u32string decoded = decodeUtf8(word);
    if (decoded.size() <= 4) {
        return word;
    }
    std::size_t cut = 0;
    for (const std::u32string& ending : kEndings) {
        if (ending.size() >= decoded.size()) {
            continue;
        }
        if (decoded.compare(decoded.size() - ending.size(), ending.size(), ending) == 0) {
            const std::size_t stemLength = decoded.size() - ending.size();
            if (stemLength >= 3 && ending.size() > cut) {
                cut = ending.size();
            }
        }
    }
    if (cut == 0) {
        return word;
    }
    return encodeUtf8(decoded.substr(0, decoded.size() - cut));
}

std::vector<std::string> StemmingTokenizer::tokenize(const std::string& text) const {
    std::vector<std::string> words = SimpleTokenizer::tokenize(text);
    for (std::string& word : words) {
        word = stem(word);
    }
    return words;
}
