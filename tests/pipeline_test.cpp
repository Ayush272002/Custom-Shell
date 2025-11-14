#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <memory>
#include <sstream>
#include <string>

#include "gtest/gtest.h"

std::string trim(const std::string& s) {
    const auto start = std::ranges::find_if_not(s, isspace);
    const auto end = std::find_if_not(s.rbegin(), s.rend(), isspace).base();
    return (start < end ? std::string(start, end) : "");
}

std::string run_shell_command(const std::string& input) {
    std::array<char, 128> buffer{};
    std::string result;

    const std::string cmd = "echo \"" + input + "\" | ./shell";

    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"),
                                                  pclose);
    if (!pipe) return "";

    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }

    return trim(result);
}

TEST(PipelineTest, EchoToWc) {
    const std::string output = run_shell_command("echo hello world | wc -w");
    EXPECT_EQ(output, "2");
}

TEST(PipelineTest, EchoToGrepMatch) {
    const std::string output =
        run_shell_command("echo apple banana cherry | grep banana");
    EXPECT_EQ(output, "apple banana cherry");
}

TEST(PipelineTest, EchoToGrepNoMatch) {
    const std::string output =
        run_shell_command("echo apple banana cherry | grep mango");
    EXPECT_EQ(output, "");
}

TEST(PipelineTest, BuiltinPipe) {
    const std::string output =
        run_shell_command("echo hello world | echo test");
    EXPECT_EQ(output, "test");
}
