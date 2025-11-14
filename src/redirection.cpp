#include "redirection.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <iostream>
#include <unordered_map>

Redirection::~Redirection() { restore(); }

Redirection::Target Redirection::detect_type(const std::string_view token) {
    static const std::unordered_map<std::string_view, Type> kMap = {
        {">", Type::Stdout},         {"1>", Type::Stdout},
        {"2>", Type::Stderr},        {">>", Type::StdoutAppend},
        {"1>>", Type::StdoutAppend}, {"2>>", Type::StderrAppend}};

    if (const auto it = kMap.find(token); it != kMap.end())
        return {it->second, ""};
    return {Type::None, ""};
}

bool Redirection::apply_redirection(const Target& target) {
    int flags = O_CREAT | O_WRONLY;
    if (target.type == Type::StdoutAppend || target.type == Type::StderrAppend)
        flags |= O_APPEND;
    else
        flags |= O_TRUNC;

    const int fd = open(target.filename.c_str(), flags, 0644);
    if (fd < 0) {
        perror("open");
        return false;
    }

    switch (target.type) {
        case Type::Stdout:
        case Type::StdoutAppend:
            if (saved_stdout_ == -1) saved_stdout_ = dup(STDOUT_FILENO);
            dup2(fd, STDOUT_FILENO);
            break;

        case Type::Stderr:
        case Type::StderrAppend:
            if (saved_stderr_ == -1) saved_stderr_ = dup(STDERR_FILENO);
            dup2(fd, STDERR_FILENO);
            break;

        default:
            close(fd);
            return false;
    }

    close(fd);
    return true;
}

std::vector<std::string> Redirection::process(
    const std::vector<std::string>& tokens) {
    std::vector<std::string> result;
    for (size_t i = 0; i < tokens.size();) {
        if (Target t = detect_type(tokens[i]); t.type != Type::None) {
            if (i + 1 >= tokens.size()) {
                std::cerr << "syntax error near unexpected token `newline`\n";
                return {};
            }
            t.filename = tokens[i + 1];
            if (!apply_redirection(t)) return {};
            i += 2;
        } else {
            result.push_back(tokens[i]);
            ++i;
        }
    }

    return result;
}

void Redirection::restore() {
    if (saved_stdout_ != -1) {
        dup2(saved_stdout_, STDOUT_FILENO);
        close(saved_stdout_);
        saved_stdout_ = -1;
    }

    if (saved_stderr_ != -1) {
        dup2(saved_stderr_, STDERR_FILENO);
        close(saved_stderr_);
        saved_stderr_ = -1;
    }
}
