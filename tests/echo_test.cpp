#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "builtins.hpp"
#include "gtest/gtest.h"

class EchoTest : public testing::Test {
protected:
    Builtins builtins;

    std::stringstream out_capture;
    std::streambuf* old_cout = nullptr;

    void SetUp() override {
        old_cout = std::cout.rdbuf();
        std::cout.rdbuf(out_capture.rdbuf());
    }

    void TearDown() override { std::cout.rdbuf(old_cout); }

    std::string get_output() {
        std::string s = out_capture.str();
        out_capture.str("");
        out_capture.clear();
        return s;
    }
};

TEST_F(EchoTest, EchoSingleWord) {
    builtins.handle({"echo", "hello"});
    EXPECT_EQ(get_output(), "hello\n");
}

TEST_F(EchoTest, EchoMultipleWords) {
    builtins.handle({"echo", "hello", "world"});
    EXPECT_EQ(get_output(), "hello world\n");
}

TEST_F(EchoTest, EchoNoArguments) {
    builtins.handle({"echo"});
    EXPECT_EQ(get_output(), "\n");
}

TEST_F(EchoTest, EchoEmptyArgumentPreservedBetween) {
    builtins.handle({"echo", "hello", "", "world"});
    EXPECT_EQ(get_output(), "hello  world\n");
}

TEST_F(EchoTest, EchoLeadingEmptyArgument) {
    builtins.handle({"echo", "", "lead"});
    EXPECT_EQ(get_output(), " lead\n");
}

TEST_F(EchoTest, EchoTrailingEmptyArgument) {
    builtins.handle({"echo", "trail", ""});
    EXPECT_EQ(get_output(), "trail \n");
}

TEST_F(EchoTest, EchoMultipleConsecutiveEmptyTokens) {
    builtins.handle({"echo", "a", "", "", "b"});
    EXPECT_EQ(get_output(), "a   b\n");
}

TEST_F(EchoTest, EchoTabsAndNewlinesWithinToken) {
    builtins.handle({"echo", "col1\tcol2", "line1\nline2"});
    EXPECT_EQ(get_output(), std::string("col1\tcol2 line1\nline2\n"));
}

TEST_F(EchoTest, EchoSpecialCharacters) {
    builtins.handle({"echo", "!@#$%^&*()_+-=[]{};:,.<>/?\\|`~"});
    EXPECT_EQ(get_output(), "!@#$%^&*()_+-=[]{};:,.<>/?\\|`~\n");
}

TEST_F(EchoTest, EchoUnicode) {
    builtins.handle({"echo", "こんにちは", "世界"});
    EXPECT_EQ(get_output(), "こんにちは 世界\n");
}

TEST_F(EchoTest, EchoVeryLongArgument) {
    const std::string long_arg(10000, 'x');
    builtins.handle(std::vector<std::string>{"echo", long_arg});
    EXPECT_EQ(get_output(), long_arg + "\n");
}

TEST_F(EchoTest, EchoManyArguments) {
    std::vector<std::string> tokens;
    tokens.emplace_back("echo");
    constexpr int N = 1000;
    for (int i = 0; i < N; ++i) tokens.push_back(std::to_string(i));
    builtins.handle(tokens);

    std::string expected;
    for (int i = 0; i < N; ++i) {
        if (i) expected += " ";
        expected += std::to_string(i);
    }
    expected += "\n";

    EXPECT_EQ(get_output(), expected);
}

TEST_F(EchoTest, EchoDoesNotTrimTokens) {
    builtins.handle({"echo", "  leading", "trailing  ", "  both  "});
    EXPECT_EQ(get_output(), "  leading trailing     both  \n");
}

TEST_F(EchoTest, EchoStatelessBetweenCalls) {
    builtins.handle({"echo", "first"});
    EXPECT_EQ(get_output(), "first\n");
    builtins.handle({"echo", "second"});
    EXPECT_EQ(get_output(), "second\n");
}

TEST_F(EchoTest, EchoNoExtraOutput) {
    builtins.handle({"echo", "x", "y"});
    std::string out = get_output();
    EXPECT_EQ(out, "x y\n");
    EXPECT_EQ(out.back(), '\n');
    EXPECT_NE(out[out.size() - 2], '\r');
}

TEST_F(EchoTest, EchoExplicitEmptyVector) {
    builtins.handle(std::vector<std::string>{"echo"});
    EXPECT_EQ(get_output(), "\n");
}
