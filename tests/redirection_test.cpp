#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "gtest/gtest.h"

class RedirectionTest : public ::testing::Test {
protected:
    std::string out_file = "/tmp/test_output.txt";
    std::string in_file = "/tmp/test_input.txt";

    void SetUp() override {
        std::filesystem::remove(out_file);
        std::filesystem::remove(in_file);
    }

    void TearDown() override {
        std::filesystem::remove(out_file);
        std::filesystem::remove(in_file);
    }

    static std::string read_file(const std::string& path) {
        std::ifstream f(path);
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    static std::string run_shell_command(const std::string& cmd) {
        std::array<char, 128> buffer{};
        std::string result;
        const std::string full_cmd = "echo \"" + cmd + "\" | ./shell";

        const std::unique_ptr<FILE, decltype(&pclose)> pipe(
            popen(full_cmd.c_str(), "r"), pclose);
        if (!pipe) throw std::runtime_error("popen() failed");

        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result.append(buffer.data());
        }
        return result;
    }
};

TEST_F(RedirectionTest, OutputOverwrite) {
    run_shell_command("echo hello world > " + out_file);
    std::string content = read_file(out_file);
    EXPECT_EQ(content, "hello world\n");
}

TEST_F(RedirectionTest, OutputAppend) {
    run_shell_command("echo first line > " + out_file);
    run_shell_command("echo second line >> " + out_file);
    std::string content = read_file(out_file);
    EXPECT_EQ(content, "first line\nsecond line\n");
}

TEST_F(RedirectionTest, InputRedirection) {
    std::ofstream(in_file) << "input line 1\ninput line 2\n";

    std::string output = run_shell_command("cat < " + in_file);
    std::erase(output, '\r');
    EXPECT_EQ(output, "input line 1\ninput line 2\n");
}

TEST_F(RedirectionTest, PipeToFile) {
    run_shell_command("echo hello > " + out_file);
    std::string content = read_file(out_file);
    EXPECT_EQ(content, "hello\n");

    std::string output = run_shell_command("echo hello world | tr ' ' ':'");
    std::erase(output, '\n');
    EXPECT_EQ(output, "hello:world");
}

TEST_F(RedirectionTest, FileToPipe) {
    std::ofstream(in_file) << "apple banana cherry\n";
    std::string output =
        run_shell_command("cat < " + in_file + " | grep banana");
    output.erase(std::ranges::remove(output, '\n').begin(), output.end());
    EXPECT_EQ(output, "apple banana cherry");
}
