#include "builtins.hpp"
#include "gtest/gtest.h"
#include "shell.hpp"

class AutocompleteTest_Friend : public ::testing::Test {
protected:
    Shell shell;

    static std::vector<std::string> call_collect_externals(
        const std::string& prefix) {
        return Shell::collect_externals(prefix);
    }
};

TEST_F(AutocompleteTest_Friend, CollectExternalsBasic) {
    auto matches = call_collect_externals("ec");

    const auto it = std::find(matches.begin(), matches.end(), "echo");
    EXPECT_NE(it, matches.end());
}

TEST_F(AutocompleteTest_Friend, CollectExternalsNoMatch) {
    const auto matches = call_collect_externals("nonexistentcommand123");
    EXPECT_TRUE(matches.empty());
}
