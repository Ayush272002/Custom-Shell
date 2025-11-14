#include <readline/history.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "builtins.hpp"
#include "gtest/gtest.h"

class HistoryTest : public testing::Test {
protected:
    Builtins builtins;
    std::string hist_file = "/tmp/test_history.txt";

    void SetUp() override {
        using_history();
        clear_history();
        std::ofstream(hist_file, std::ios::trunc);
    }

    void TearDown() override {
        clear_history();
        std::remove(hist_file.c_str());
    }

    static std::string capture_stdout(std::function<void()> func) {
        int fds[2];
        pipe(fds);

        int old_stdout = dup(STDOUT_FILENO);
        dup2(fds[1], STDOUT_FILENO);
        close(fds[1]);

        func();

        fflush(stdout);
        dup2(old_stdout, STDOUT_FILENO);

        char buffer[4096];
        const int n = read(fds[0], buffer, sizeof(buffer) - 1);
        buffer[n] = '\0';
        close(fds[0]);

        return {buffer};
    }
};

TEST_F(HistoryTest, HistoryWriteAndRead) {
    add_history("echo first");
    add_history("echo second");

    builtins.handle({"history", "-w", hist_file});

    std::ifstream file(hist_file);
    ASSERT_TRUE(file.is_open());

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) lines.push_back(line);
    }

    EXPECT_EQ(lines.size(), 2);
    EXPECT_EQ(lines[0], "echo first");
    EXPECT_EQ(lines[1], "echo second");
}

TEST_F(HistoryTest, HistoryRead) {
    std::ofstream file(hist_file);
    file << "echo a\n";
    file << "echo b\n";
    file.close();

    clear_history();

    builtins.handle({"history", "-r", hist_file});

    std::vector<std::string> lines;
    for (int i = history_base; i < history_base + history_length; i++) {
        if (HIST_ENTRY* e = history_get(i)) lines.emplace_back(e->line);
    }

    ASSERT_GE(lines.size(), 2);
    EXPECT_EQ(lines[lines.size() - 2], "echo a");
    EXPECT_EQ(lines[lines.size() - 1], "echo b");
}

TEST_F(HistoryTest, HistoryList) {
    add_history("echo first");
    add_history("echo second");

    std::string output =
        capture_stdout([&]() { builtins.handle({"history"}); });

    EXPECT_NE(output.find("echo first"), std::string::npos);
    EXPECT_NE(output.find("echo second"), std::string::npos);
}

TEST_F(HistoryTest, HistoryAppend) {
    std::ofstream file(hist_file);
    file << "echo old\n";
    file.close();

    add_history("echo new");

    builtins.handle({"history", "-a", hist_file});

    std::ifstream file2(hist_file);
    std::string content((std::istreambuf_iterator(file2)),
                        std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("echo old"), std::string::npos);
    EXPECT_NE(content.find("echo new"), std::string::npos);
}
