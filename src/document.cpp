#include "document.hpp"

#include <utility>

Document::Document(int id, std::string path, std::string text)
    : id_(id), path_(std::move(path)), text_(std::move(text)) {}
