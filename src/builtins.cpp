#include "builtins.hpp"

#include <readline/history.h>
#include <readline/readline.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <print>
#include <ranges>
#include <sstream>
#include <unordered_set>

#include "parser.hpp"

Builtins::Builtins() {
    handlers_ = {
        {"exit", &Builtins::handle_exit},
        {"echo", &Builtins::handle_echo},
        {"type",
         [this](const std::vector<std::string>& t) { return handle_type(t); }},
        {"pwd", &Builtins::handle_pwd},
        {"cd", &Builtins::handle_cd},
        {"history", &Builtins::handle_history}};
}

bool Builtins::is_builtin(const std::string_view cmd) const {
    return handlers_.contains(cmd);
}

bool Builtins::handle(const std::vector<std::string>& input) {
    if (input.empty()) return false;
    const std::string& cmd = input[0];

    const auto it = handlers_.find(cmd);
    if (it == handlers_.end()) return false;

    return it->second(input);
}

std::vector<std::string> Builtins::list_commands() const {
    std::vector<std::string> cmds;
    cmds.reserve(handlers_.size());
    for (const auto& name : handlers_ | std::views::keys) {
        cmds.push_back(name);
    }
    return cmds;
}

bool Builtins::handle_exit(const std::vector<std::string>& tokens) {
    int code = 0;
    if (tokens.size() > 1) code = std::stoi(tokens[1]);

    // write history to file
    const char* histfile = std::getenv("HISTFILE");
    if (histfile && *histfile) {
        if (std::ofstream out(histfile, std::ios::trunc); out) {
            for (int i = history_base; i < history_base + history_length; i++) {
                if (const HIST_ENTRY* e = history_get(i)) {
                    if (e->line && *e->line != '\0') out << e->line << "\n";
                }
            }
        }
    }

    std::exit(code);
}

bool Builtins::handle_echo(const std::vector<std::string>& tokens) {
    for (size_t i = 1; i < tokens.size(); ++i) {
        if (i > 1) std::cout << " ";
        std::cout << tokens[i];
    }
    std::cout << std::endl;
    return true;
}

bool Builtins::handle_type(const std::vector<std::string>& tokens) const {
    if (tokens.size() < 2) return true;

    for (size_t i = 1; i < tokens.size(); ++i) {
        const std::string& arg = tokens[i];

        // case 1 : builtin
        if (is_builtin(arg)) {
            std::println(std::cout, "{} is a shell builtin", arg);
            continue;
        }

        // case 2 : search path
        bool found = false;
        if (const char* path_env = std::getenv("PATH")) {
            std::string path_var(path_env);
            std::stringstream ss(path_var);
            std::string dir;

            while (std::getline(ss, dir, ':')) {
                std::filesystem::path full_path =
                    std::filesystem::path(dir) / arg;

                std::error_code ec;
                auto st = std::filesystem::status(full_path, ec);
                if (!ec && std::filesystem::exists(full_path) &&
                    std::filesystem::is_regular_file(full_path)) {
                    auto perms = st.permissions();
                    bool executable =
                        (perms & std::filesystem::perms::owner_exec) !=
                            std::filesystem::perms::none ||
                        (perms & std::filesystem::perms::group_exec) !=
                            std::filesystem::perms::none ||
                        (perms & std::filesystem::perms::others_exec) !=
                            std::filesystem::perms::none;

                    if (executable) {
                        std::println(std::cout, "{} is {}", arg,
                                     full_path.string());
                        found = true;
                        break;
                    }
                }
            }
        }

        // case 3 : not found
        if (!found) std::println(std::cout, "{}: not found", arg);
    }

    return true;
}

bool Builtins::handle_pwd(const std::vector<std::string>& tokens) {
    std::println(std::cout, "{}", std::filesystem::current_path().string());
    return true;
}

bool Builtins::handle_cd(const std::vector<std::string>& tokens) {
    static std::filesystem::path oldpwd = std::filesystem::current_path();
    std::filesystem::path target;

    // cd (no args) → $HOME
    if (tokens.size() == 1) {
        const char* home = std::getenv("HOME");
        if (!home) {
            std::println(std::cout, "cd: HOME not set");
            return true;
        }
        target = home;
    }
    // cd - (switch to previous dir)
    else if (tokens[1] == "-") {
        std::filesystem::path cur = std::filesystem::current_path();
        target = oldpwd;

        std::error_code ec;
        std::filesystem::current_path(target, ec);
        if (ec) {
            std::println(std::cout, "cd: -: No such file or directory");
            return true;
        }

        oldpwd = cur;  // swap
        return true;
    } else {
        // handle '~' expansion
        if (const std::string& path = tokens[1]; path.starts_with('~')) {
            const char* home = std::getenv("HOME");
            if (!home) {
                std::println(std::cout, "cd: HOME not set");
                return true;
            }

            if (path == "~")
                target = home;
            else
                target = std::filesystem::path(home) / path.substr(2);
        } else if (path.starts_with('/'))
            target = path;
        else
            target = std::filesystem::current_path() / path;
    }

    std::error_code ec;
    const std::filesystem::path resolved =
        std::filesystem::weakly_canonical(target, ec);

    if (ec || !std::filesystem::exists(resolved) ||
        !std::filesystem::is_directory(resolved)) {
        std::println(std::cout, "cd: {}: No such file or directory", tokens[1]);
        return true;
    }

    if (chdir(resolved.c_str()) != 0) {
        std::println(std::cout, "cd: {}: No such file or directory", tokens[1]);
        return true;
    }

    return true;
}

bool Builtins::handle_history(const std::vector<std::string>& tokens) {
    static int last_append = history_base;

    // history -r <file>
    if (tokens.size() >= 3 && tokens[1] == "-r") {
        const std::string& path = tokens[2];
        std::ifstream file(path);
        if (!file) {
            std::println(std::cerr, "history: {}: cannot read file", path);
            return true;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) add_history(line.c_str());
        }

        return true;
    }

    // history -w
    if (tokens.size() >= 3 && tokens[1] == "-w") {
        const std::string& path = tokens[2];
        std::ofstream out(path, std::ios::trunc);

        if (!out) {
            std::println(std::cerr, "history: {}: cannot write file", path);
            return true;
        }

        for (int i = history_base; i < history_base + history_length; i++) {
            if (HIST_ENTRY* e = history_get(i)) {
                if (e->line && *e->line != '\0') out << e->line << "\n";
            }
        }

        last_append = history_base + history_length;
        return true;
    }

    // history -a <file>
    if (tokens.size() >= 3 && tokens[1] == "-a") {
        const std::string& path = tokens[2];
        std::ofstream out(path, std::ios::app);

        if (!out) {
            std::println(std::cerr, "history: {}: cannot append file", path);
            return true;
        }

        int start = last_append;
        int end = history_base + history_length;

        for (int i = start; i < end; i++) {
            if (HIST_ENTRY* e = history_get(i)) {
                if (e->line) out << e->line << "\n";
            }
        }

        last_append = end;
        return true;
    }

    // history N
    int limit = -1;
    if (tokens.size() == 2) {
        try {
            limit = std::stoi(tokens[1]);
        } catch (...) {
        }
    }

    // print history
    int start = history_base;
    const int end = history_base + history_length;

    if (limit > 0 && limit < history_length) start = end - limit;

    for (int i = start; i < end; i++) {
        if (HIST_ENTRY* e = history_get(i))
            std::print("{:>5}  {}\n", i, e->line);
    }

    return true;
}
