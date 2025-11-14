#pragma once
#include <string>
#include <vector>

class Parser {
public:
    static std::vector<std::string> tokenize(std::string_view input);
};
