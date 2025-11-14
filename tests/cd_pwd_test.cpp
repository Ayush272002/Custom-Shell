#include <filesystem>
#include <iostream>
#include <sstream>

#include "builtins.hpp"
#include "gtest/gtest.h"

class CdPwdTest : public ::testing::Test {
protected:
    Builtins builtins;

    std::stringstream out_capture;
    std::streambuf* old_cout = nullptr;

    void SetUp() override {
        old_cout = std::cout.rdbuf();
        std::cout.rdbuf(out_capture.rdbuf());
    }

    void TearDown() override { std::cout.rdbuf(old_cout); }

    std::string get_out() {
        std::string s = out_capture.str();
        out_capture.str("");
        out_capture.clear();
        return s;
    }

    static std::string canonical_str(const std::filesystem::path& p) {
        return std::filesystem::canonical(p).string();
    }
};

TEST_F(CdPwdTest, PwdShowsCurrentDirectory) {
    builtins.handle({"pwd"});
    std::string out = get_out();

    out.pop_back();

    EXPECT_EQ(
        std::filesystem::canonical(std::filesystem::current_path()).string(),
        out);
}

TEST_F(CdPwdTest, CdIntoTempDir) {
    const auto tmp = std::filesystem::temp_directory_path();
    builtins.handle({"cd", tmp.string()});

    builtins.handle({"pwd"});
    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(tmp), canonical_str(out));
}

TEST_F(CdPwdTest, CdWithTrailingSlash) {
    const auto tmp = std::filesystem::temp_directory_path();
    auto with_slash = tmp.string() + "/";

    builtins.handle({"cd", with_slash});
    builtins.handle({"pwd"});
    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(tmp), canonical_str(out));
}

TEST_F(CdPwdTest, CdDotDot) {
    const auto start = std::filesystem::current_path();
    const auto parent = start.parent_path();

    builtins.handle({"cd", ".."});
    builtins.handle({"pwd"});
    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(parent), canonical_str(out));
}

TEST_F(CdPwdTest, CdRelativeIntoSubdir) {
    const auto cwd = std::filesystem::current_path();
    const auto subdir = cwd / "test_subdir";

    std::filesystem::create_directory(subdir);

    builtins.handle({"cd", "test_subdir"});
    builtins.handle({"pwd"});
    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(subdir), canonical_str(out));

    std::filesystem::current_path(cwd);
    std::filesystem::remove(subdir);
}

TEST_F(CdPwdTest, CdNoArgsGoesToHome) {
    const char* home = std::getenv("HOME");
    ASSERT_NE(home, nullptr);

    builtins.handle({"cd"});
    builtins.handle({"pwd"});

    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(home), canonical_str(out));
}

TEST_F(CdPwdTest, CdNonexistentDirectory) {
    const auto before = std::filesystem::current_path();
    builtins.handle({"cd", "/this/path/does/not/exist"});

    EXPECT_EQ(canonical_str(before),
              canonical_str(std::filesystem::current_path()));
}

TEST_F(CdPwdTest, CdDashSwitchesBack) {
    const auto first = std::filesystem::current_path();
    const auto tmp = std::filesystem::temp_directory_path();

    builtins.handle({"cd", tmp.string()});
    builtins.handle({"cd", "-"});
    builtins.handle({"pwd"});

    std::string out = get_out();
    out.pop_back();

    EXPECT_EQ(canonical_str(first), canonical_str(out));
}
