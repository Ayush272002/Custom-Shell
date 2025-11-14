#pragma once
#include "builtins.hpp"

class Shell {
public:
    void run();

private:
    Builtins builtins_;
    static Shell* current_instance_;

    static char* builtin_generator(const char* text, int state);
    static char** builtin_completion(const char* text, int start, int end);
    static std::vector<std::string> collect_externals(
        const std::string& prefix);
    void run_pipeline(const std::vector<std::string>& tokens);
    static void load_history();

    // allow test class to
    friend class AutocompleteTest_Friend;
};
