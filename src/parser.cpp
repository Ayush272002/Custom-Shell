#include "parser.hpp"

#include <string>
#include <vector>

std::vector<std::string> Parser::tokenize(const std::string_view input) {
    std::vector<std::string> tokens;
    std::string current;
    char quote = '\0';

    for (size_t i = 0; i < input.size(); ++i) {
        const char c = input[i];

        if (quote != '\0') {
            if (c == quote)
                quote = '\0';
            else if (c == '\\' && i + 1 < input.size()) {
                if (quote == '"') {
                    if (const char next = input[i + 1];
                        next == '\\' || next == '"' || next == '$') {
                        current += next;
                        ++i;
                    } else
                        current += c;
                } else
                    current += c;
            } else
                current += c;
        } else if (c == '\\' && i + 1 < input.size())
            current += input[++i];
        else if (c == '\'' || c == '"')
            quote = c;
        else if (std::isspace(static_cast<unsigned char>(c))) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else
            current += c;
    }

    if (!current.empty()) tokens.push_back(current);

    return tokens;
}
