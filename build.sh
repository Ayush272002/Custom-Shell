#!/usr/bin/env bash
set -e
set -o pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT_DIR/build"
GENERATOR="Unix Makefiles"

function show_help() {
    echo "Usage: ./build.sh [command] [test_name]"
    echo
    echo "Commands:"
    echo "  all               Build shell executable and all tests"
    echo "  run               Build and run shell executable"
    echo "  test              Build and run all tests"
    echo "  test [name]       Build and run a specific test (by target name)"
    echo "  clean             Remove build directory"
    echo "  help              Show this message"
    echo
    echo "Examples:"
    echo "  ./build.sh all"
    echo "  ./build.sh run"
    echo "  ./build.sh test"
    echo "  ./build.sh test echo_test"
}

function clean_build() {
    if [ -d "$BUILD_DIR" ]; then
        echo "Cleaning build directory..."
        rm -rf "$BUILD_DIR"
    fi
}

function ensure_build() {
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    cmake -G "$GENERATOR" "$ROOT_DIR" -DCMAKE_BUILD_TYPE=Debug
}

function build_all() {
    clean_build
    ensure_build
    cmake --build . --config Debug
}

function run_shell() {
    ensure_build
    cmake --build . --target shell --config Debug
    echo "=== Running shell ==="
    "$BUILD_DIR/shell"
}

function run_tests() {
    local test_name="$1"
    ensure_build
    cmake --build . --config Debug

    if [ -z "$test_name" ]; then
        echo "=== Running all tests ==="
        ctest --output-on-failure
    else
        echo "=== Running test: $test_name ==="
        "$BUILD_DIR/$test_name"
    fi
}

function format_code() {
    echo "=== Formatting C++ code with clang-format ==="
    find . -type f \( -name "*.cpp" -o -name "*.hpp" \) -exec clang-format -i {} +
}

COMMAND="$1"
ARG="$2"

case "$COMMAND" in
    all)
        build_all
        ;;
    run)
        run_shell
        ;;
    test)
        run_tests "$ARG"
        ;;
    clean)
        clean_build
        ;;
    format)
        format_code
        ;;
    help | "")
        show_help
        ;;
    *)
        echo "Unknown command: $COMMAND"
        show_help
        exit 1
        ;;
esac
