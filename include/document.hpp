#pragma once

#include <cstddef>
#include <string>

class Document {
public:
    Document() = default;
    Document(int id, std::string path, std::string text);

    int id() const { return id_; }
    const std::string& path() const { return path_; }
    const std::string& text() const { return text_; }
    std::size_t tokenCount() const { return tokenCount_; }
    void setTokenCount(std::size_t value) { tokenCount_ = value; }

private:
    int id_ = 0;
    std::string path_;
    std::string text_;
    std::size_t tokenCount_ = 0;
};
