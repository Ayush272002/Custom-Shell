#include "external.hpp"

#include <sys/wait.h>
#include <unistd.h>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <vector>

bool handle_external(const std::vector<std::string>& tokens) {
    if (tokens.empty()) return false;

    const std::string& command = tokens[0];

    // search in PATH
    std::string exec_path;
    if (const char* path_env = std::getenv("PATH")) {
        std::stringstream ss(path_env);
        std::string dir;
        while (std::getline(ss, dir, ':')) {
            std::filesystem::path full_path =
                std::filesystem::path(dir) / command;
            if (std::filesystem::exists(full_path) &&
                access(full_path.c_str(), X_OK) == 0) {
                exec_path = full_path.string();
                break;
            }
        }
    }

    // If not found in PATH, try as a direct path
    if (exec_path.empty()) {
        if (std::filesystem::exists(command) &&
            access(command.c_str(), X_OK) == 0) {
            exec_path = command;
        } else {
            return false;
        }
    }

    // build argv for execvp()
    std::vector<char*> argv;
    argv.reserve(tokens.size() + 1);
    for (auto& arg : const_cast<std::vector<std::string>&>(tokens)) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);

    pid_t pid = fork();
    if (pid == 0) {
        execvp(exec_path.c_str(), argv.data());
        std::cerr << command << ": execution failed" << std::endl;
        std::exit(1);
    }
    if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
    } else {
        std::cerr << command << "fork failed" << std::endl;
    }

    return true;
}
