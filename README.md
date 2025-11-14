# Custom Shell in C++

A simple Unix-like shell written in C++ with support for:

* **Built-in commands:** `echo`, `pwd`, `cd`, `history`, `type`
* **External command execution**
* **Pipes (`|`)** and **I/O redirection (`>`, `>>`, `<`)**
* **Command history** with `arrow up/down` navigation
* **Auto-completion** for built-ins and external commands
* **Pipeline execution**

This project uses **CMake**, **GNU Readline**, and **GoogleTest** for testing.

---

## Requirements

* C++23 compatible compiler (Clang, GCC)
* CMake >= 3.13
* GNU Readline library
* GoogleTest (fetched automatically by CMake)
* Unix-like OS (macOS/Linux)

---

## Build & Run

Clone the repository:
   ```bash
   git clone git@github.com:Ayush272002/Custom-Shell.git
   cd Custom-Shell
   ```

A helper script `build.sh` is provided to simplify building, testing, and running.

```bash
# Make the script executable
chmod +x build.sh
```

### Build everything (shell + tests)

```bash
./build.sh all
```

### Run the shell

```bash
./build.sh run
```

The shell reads commands from stdin and supports all implemented features.

### Run tests

#### Run all tests

```bash
./build.sh test
```

#### Run a specific test binary

```bash
./build.sh test echo_test
```

### Clean build directory

```bash
./build.sh clean
```

### Help

```bash
./build.sh help
```

---

## Features

### Built-in commands

* **`echo`** — print arguments to stdout
* **`pwd`** — print current working directory
* **`cd [path]`** — change directory (supports `~` and `-`)
* **`history`** — display command history
* **`type [command]`** — check if a command is builtin or external

### History

* Supports reading from and writing to a history file.
* Supports **`history -a <file>`** to append commands.

### External commands

* Executes commands in PATH with arguments.
* Supports **pipes** and **redirection**.

### Pipes and Redirection

* Command chaining: `ls -l | grep txt`
* Output redirection: `echo hello > file.txt`
* Input redirection: `cat < file.txt`

### Auto-completion

* Press **TAB** to autocomplete built-ins and external commands.
* Supports partial matches.

---

## Project Structure

```
.
├── CMakeLists.txt
├── include/        # Header files
├── src/            # Source files
├── tests/          # GoogleTest test files
├── build.sh        # Build and test helper script
└── README.md
```

---

## Running Examples

```bash
$ ./shell
$ echo Hello World
Hello World
$ pwd
/Users/username/projects/shell
$ cd ..
$ pwd
/Users/username/projects
$ echo Testing pipes | tr ' ' '\n'
Testing
pipes
$ history
1 echo Hello World
2 pwd
3 cd ..
4 pwd
5 echo Testing pipes | tr ' ' '\n'
```

---

## Notes

* Tested on macOS and Linux.
* Uses **C++23**, **Readline**, and **GoogleTest**.
* No external `-c` flag required; shell reads input from stdin.

## License
This project is licensed under the ISC License. See the [LICENSE](LICENSE) file for details.

## Contributing
Contributions are welcome! Please open an issue or pull request.
