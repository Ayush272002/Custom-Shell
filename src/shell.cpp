#include "shell.hpp"

#include <readline/history.h>
#include <readline/readline.h>
#include <sys/wait.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>

#include "builtins.hpp"
#include "external.hpp"
#include "parser.hpp"
#include "redirection.hpp"

Shell* Shell::current_instance_ = nullptr;

void Shell::run() {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    current_instance_ = this;
    rl_attempted_completion_function = builtin_completion;

    // load history on startup
    load_history();

    while (true) {
        char* line = readline("$ ");
        if (!line) break;

        std::string input = line;
        free(line);

        if (input.empty()) continue;

        if (!input.empty()) add_history(input.c_str());

        // 1. tokenize
        auto tokens = Parser::tokenize(input);
        if (tokens.empty()) continue;

        // 2. handle simple 2-command pipeline
        if (std::find(tokens.begin(), tokens.end(), "|") != tokens.end()) {
            run_pipeline(tokens);
            continue;
        }

        // 3. handle redirection
        Redirection redir;
        tokens = redir.process(tokens);
        if (tokens.empty()) continue;

        // 4. builtins
        if (builtins_.handle(tokens)) continue;

        // 5. external commands
        if (!handle_external(tokens))
            std::cerr << input << ": command not found\n";
    }
}

char* Shell::builtin_generator(const char* text, int state) {
    static std::vector<std::string> matches;
    static size_t index;

    if (state == 0) {
        matches.clear();
        index = 0;

        if (!current_instance_) return nullptr;
        const std::string prefix(text);

        // 1. Builtins
        for (const auto commands = current_instance_->builtins_.list_commands();
             const auto& cmd : commands) {
            if (cmd.starts_with(prefix)) matches.push_back(cmd);
        }

        // 2. External executables from PATH
        for (const auto external_cmds = collect_externals(prefix);
             auto& cmd : external_cmds)
            matches.push_back(cmd);
    }

    if (index < matches.size()) return strdup(matches[index++].c_str());
    return nullptr;
}

char** Shell::builtin_completion(const char* text, const int start, const int end) {
    (void)start;
    (void)end;
    return rl_completion_matches(text, builtin_generator);
}

std::vector<std::string> Shell::collect_externals(std::string_view prefix) {
    std::vector<std::string> matches;

    if (const char* path_env = std::getenv("PATH")) {
        std::unordered_set<std::string> seen;
        std::stringstream ss(path_env);
        std::string dir;

        while (std::getline(ss, dir, ':')) {
            std::filesystem::path path_dir(dir);
            if (!std::filesystem::exists(path_dir)) continue;

            for (auto& p : std::filesystem::directory_iterator(
                     path_dir, std::filesystem::directory_options::
                                   skip_permission_denied)) {
                try {
                    if (!p.is_regular_file()) continue;
                    if (const auto& name = p.path().filename().string();
                        name.starts_with(prefix) && seen.insert(name).second)
                        matches.push_back(name);
                } catch (const std::filesystem::filesystem_error&) {
                    continue;
                }
            }
        }
    }

    return matches;
}

void Shell::run_pipeline(const std::vector<std::string>& tokens) {
    // split tokens into stages on "|"
    std::vector<std::vector<std::string> > stages;
    std::vector<std::string> current_stage;

    for (const auto& tok : tokens) {
        if (tok == "|") {
            if (!current_stage.empty()) stages.push_back(current_stage);
            current_stage.clear();
        } else {
            current_stage.push_back(tok);
        }
    }

    if (!current_stage.empty()) stages.push_back(current_stage);
    if (stages.empty()) return;

    const size_t n = stages.size();
    std::vector<std::array<int, 2> > pipes(n - 1);

    for (size_t i = 0; i < n - 1; i++) {
        if (pipe(pipes[i].data()) < 0) {
            perror("pipe");
            return;
        }
    }

    std::vector<pid_t> pids;

    for (size_t i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            // child process

            // stdin from prev pipe
            if (i > 0) dup2(pipes[i - 1][0], STDIN_FILENO);

            // stdout to next pipe
            if (i < n - 1) dup2(pipes[i][1], STDOUT_FILENO);

            // close all pipe fds
            for (size_t j = 0; j < n - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            // execute command
            if (builtins_.is_builtin(stages[i][0])) {
                builtins_.handle(stages[i]);
                _exit(0);
            }
            handle_external(stages[i]);
            _exit(0);
        }

        if (pid > 0) {
            pids.push_back(pid);
        } else {
            perror("fork");
            return;
        }
    }

    // parent closes all pipe fds
    for (size_t i = 0; i < n - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // wait for all childrent
    int status;
    for (pid_t pid : pids) {
        waitpid(pid, &status, 0);
    }
}

void Shell::load_history() {
    const char* histfile = std::getenv("HISTFILE");
    if (histfile && *histfile) {
        if (std::ifstream file(histfile); file) {
            std::string line;
            while (std::getline(file, line)) {
                if (!line.empty()) add_history(line.c_str());
            }
        }
    }
}
