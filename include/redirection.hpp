#pragma once
#include <string>
#include <vector>

class Redirection {
public:
    enum class Type {
        None,
        Stdout,        // >
        Stderr,        // 2>
        StdoutAppend,  // >>
        StderrAppend   // 2>>
    };

    Redirection() = default;
    ~Redirection();

    std::vector<std::string> process(const std::vector<std::string>& tokens);
    void restore();

private:
    struct Target {
        Type type = Type::None;
        std::string filename;
    };

    static Target detect_type(const std::string& token);
    bool apply_redirection(const Target& target);

    int saved_stdout_ = -1;
    int saved_stderr_ = -1;
};
