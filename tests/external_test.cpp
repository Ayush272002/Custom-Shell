#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "gtest/gtest.h"

class ExternalCommandTest : public ::testing::Test {
protected:
    std::string tmp_file = "/tmp/external_test.txt";

    void SetUp() override { std::filesystem::remove(tmp_file); }

    void TearDown() override { std::filesystem::remove(tmp_file); }

    static std::string run_shell_command(const std::string& cmd) {
        std::array<char, 128> buffer{};
        std::string result;
        const std::string full_cmd = "echo \"" + cmd + "\" | ./shell";

        const std::unique_ptr<FILE, decltype(&pclose)> pipe(
            popen(full_cmd.c_str(), "r"), pclose);
        if (!pipe) throw std::runtime_error("popen() failed");

        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result.append(buffer.data(), std::strlen(buffer.data()));
        }
        return result;
    }
};

TEST_F(ExternalCommandTest, SimpleLs) {
    std::string output = run_shell_command("ls /");
    EXPECT_NE(output.find("tmp"), std::string::npos);
}

TEST_F(ExternalCommandTest, EchoExternal) {
    const std::string output = run_shell_command("echo hello_external");
    EXPECT_EQ(output, "hello_external\n");
}

TEST_F(ExternalCommandTest, CatFile) {
    std::ofstream(tmp_file) << "line1\nline2\n";
    const std::string output = run_shell_command("cat " + tmp_file);
    EXPECT_EQ(output, "line1\nline2\n");
}

TEST_F(ExternalCommandTest, WcWordCount) {
    std::ofstream(tmp_file) << "one two three\n";
    const std::string output = run_shell_command("wc -w " + tmp_file);

    std::istringstream iss(output);
    std::string word_count;
    iss >> word_count;

    EXPECT_EQ(word_count, "3");
}

TEST_F(ExternalCommandTest, GrepMatch) {
    std::ofstream(tmp_file) << "apple\nbanana\ncherry\n";
    const std::string output = run_shell_command("grep banana " + tmp_file);
    EXPECT_EQ(output, "banana\n");
}

TEST_F(ExternalCommandTest, ExternalWithPipe) {
    std::ofstream(tmp_file) << "apple banana cherry\n";
    const std::string output =
        run_shell_command("cat " + tmp_file + " | grep cherry");
    EXPECT_EQ(output, "apple banana cherry\n");
}

TEST_F(ExternalCommandTest, ExternalWithRedirection) {
    std::ofstream(tmp_file) << "hello world\n";
    run_shell_command("cat " + tmp_file + " > /tmp/output_ext.txt");
    std::string out_content;
    std::ifstream("/tmp/output_ext.txt") >> out_content;
    EXPECT_EQ(out_content, "hello");
}
