#include <filesystem>
#include <iostream>
#include <sstream>

#include "builtins.hpp"
#include "gtest/gtest.h"

class TypeTest : public ::testing::Test {
protected:
    Builtins builtins;

    std::stringstream out_capture;
    std::streambuf* old_cout = nullptr;

    void SetUp() override { old_cout = std::cout.rdbuf(out_capture.rdbuf()); }

    void TearDown() override { std::cout.rdbuf(old_cout); }

    std::string out() {
        std::string s = out_capture.str();
        out_capture.str("");
        out_capture.clear();
        return s;
    }
};

TEST_F(TypeTest, TypeBuiltinEcho) {
    builtins.handle({"type", "echo"});
    EXPECT_EQ(out(), "echo is a shell builtin\n");
}

TEST_F(TypeTest, TypeBuiltinCd) {
    builtins.handle({"type", "cd"});
    EXPECT_EQ(out(), "cd is a shell builtin\n");
}

TEST_F(TypeTest, TypeExternalLs) {
    std::string ls_path;

    for (const auto& dir : {"bin", "/bin", "/usr/bin", "/usr/local/bin"}) {
        std::filesystem::path p = std::filesystem::path(dir) / "ls";
        if (std::filesystem::exists(p)) {
            ls_path = p.string();
            break;
        }
    }

    ASSERT_FALSE(ls_path.empty());

    builtins.handle({"type", "ls"});
    EXPECT_EQ(out(), "ls is " + ls_path + "\n");
}

TEST_F(TypeTest, TypeNotFound) {
    builtins.handle({"type", "no_such_command_xyz"});
    EXPECT_EQ(out(), "no_such_command_xyz: not found\n");
}

TEST_F(TypeTest, TypeMultipleArgs) {
    builtins.handle({"type", "echo", "ls", "nope"});
    std::string s = out();

    EXPECT_NE(s.find("echo is a shell builtin"), std::string::npos);
    EXPECT_NE(s.find("ls is "), std::string::npos);
    EXPECT_NE(s.find("nope: not found"), std::string::npos);
}

TEST_F(TypeTest, TypeDoesNotCrashOnEmpty) {
    builtins.handle({"type"});
    EXPECT_EQ(out(), "");
}

TEST_F(TypeTest, TypeDirectoriesAreIgnored) {
    builtins.handle({"type", "/"});
    EXPECT_EQ(out(), "/: not found\n");
}

TEST_F(TypeTest, TypeExactMatchNotPrefixMatch) {
    builtins.handle({"type", "ca"});
    EXPECT_EQ(out(), "ca: not found\n");
}
