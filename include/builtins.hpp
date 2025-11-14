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
    [[nodiscard]] bool is_builtin(std::string_view cmd) const;

private:
    struct TransparentHash {
        using is_transparent = void;
        size_t operator()(const std::string_view sv) const noexcept {
            return std::hash<std::string_view>{}(sv);
        }
        size_t operator()(const std::string& s) const noexcept {
            return std::hash<std::string>{}(s);
        }
    };

    struct TransparentEqual {
        using is_transparent = void;

        template <class A, class B>
        bool operator()(const A& a, const B& b) const noexcept {
            return std::string_view(a) == std::string_view(b);
        }
    };

    using HandlerFunc = std::function<bool(const std::vector<std::string>&)>;
    std::unordered_map<std::string, HandlerFunc, TransparentHash, TransparentEqual> handlers_;

    static bool handle_exit(const std::vector<std::string>& tokens);
    static bool handle_echo(const std::vector<std::string>& tokens);
    [[nodiscard]] bool handle_type(
        const std::vector<std::string>& tokens) const;
    static bool handle_pwd(const std::vector<std::string>& tokens);
    static bool handle_cd(const std::vector<std::string>& tokens);
    static bool handle_history(const std::vector<std::string>& tokens);
};
