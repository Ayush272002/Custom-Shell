#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

class Builtins {
public:
    Builtins();
    bool handle(const std::vector<std::string>& input);
    [[nodiscard]] std::vector<std::string> list_commands() const;
    [[nodiscard]] bool is_builtin(const std::string& cmd) const;

private:
    using HandlerFunc = std::function<bool(const std::vector<std::string>&)>;
    std::unordered_map<std::string, HandlerFunc> handlers_;

    static bool handle_exit(const std::vector<std::string>& tokens);
    static bool handle_echo(const std::vector<std::string>& tokens);
    [[nodiscard]] bool handle_type(
        const std::vector<std::string>& tokens) const;
    static bool handle_pwd(const std::vector<std::string>& tokens);
    static bool handle_cd(const std::vector<std::string>& tokens);
    static bool handle_history(const std::vector<std::string>& tokens);
};
