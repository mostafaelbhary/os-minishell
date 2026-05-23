# Minishell - A Simple Unix Shell

A minimal Unix shell implementation in C using Lex (Flex) and Yacc (Bison) for parsing, and POSIX system calls for execution.

## Features

- **Command Parsing**: Uses Lex/Flex for tokenization and Yacc/Bison for grammar parsing
- **Built-in Commands**: `cd`, `pwd`, `exit`
- **External Commands**: Execute any program in PATH using `fork()` and `execvp()`
- **I/O Redirection**: 
  - Input redirection: `< file`
  - Output redirection: `> file`
  - Append redirection: `>> file`
- **Pipelines**: Single pipe support (`cmd1 | cmd2`)
- **Error Handling**: Graceful error handling with informative messages
- **Robustness**: No crashes on empty lines or invalid commands

## Architecture

### Project Structure

```
minishell/
├── shell.h         - Header file with data structures and function declarations
├── shell.l         - Lexer (Flex) - tokenizes input
├── shell.y         - Parser (Bison) - defines grammar and builds command structure
├── main.c          - Main shell loop (prompt, parse, execute)
├── execute.c       - Execution engine (fork/exec, redirections, pipes, built-ins)
├── Makefile        - Build automation
└── README.md       - This file
```

### Data Structures

#### Command Structure
```c
typedef struct {
    SimpleCommand *commands[2];  /* Support for at most 2 commands (cmd1 | cmd2) */
    int cmd_count;               /* Number of commands (1 or 2) */
    int has_pipe;                /* Flag indicating if pipeline is present */
} Command;
```

#### SimpleCommand Structure
```c
typedef struct {
    char **args;           /* Command arguments (NULL-terminated) */
    int argc;              /* Number of arguments */
    Redirection *redirs;   /* Array of redirections */
    int redir_count;       /* Number of redirections */
} SimpleCommand;
```

#### Redirection Structure
```c
typedef struct {
    RedirType type;    /* REDIR_INPUT, REDIR_OUTPUT, or REDIR_APPEND */
    char *filename;    /* Filename for redirection */
} Redirection;
```

## Building and Running

### Prerequisites
- GCC compiler
- Flex (lexer generator)
- Bison (parser generator)
- Make

### Build
```bash
make
```

### Run
```bash
./minishell
```

Or use:
```bash
make run
```

### Clean
```bash
make clean
```

## Usage Examples

### Basic Commands
```bash
minishell> ls -la
minishell> pwd
minishell> cd /tmp
minishell> pwd
```

### I/O Redirection
```bash
# Output redirection
minishell> ls > output.txt

# Input redirection
minishell> wc -l < input.txt

# Append redirection
minishell> echo "Hello" >> log.txt
```

### Pipelines
```bash
# Single pipe
minishell> ls -l | grep txt

# With redirection
minishell> cat file.txt | wc -l > count.txt
```

### Built-in Commands
```bash
# Change directory
minishell> cd /home/user

# Print working directory
minishell> pwd

# Exit shell
minishell> exit
```

## Implementation Details

### Phase 1: Lexer (shell.l)
The lexer uses Flex to identify tokens:
- `WORD`: Command names, arguments, filenames
- `PIPE`: `|` character
- `REDIR_IN`: `<` character
- `REDIR_OUT`: `>` character
- `REDIR_APPEND`: `>>` sequence
- `NEWLINE`: End of command line

### Phase 2: Parser (shell.y)
The parser uses Bison to define the grammar:
```
command_line : pipeline NEWLINE
pipeline : simple_command
         | simple_command PIPE simple_command
simple_command : cmd_word arguments redirections
```

The parser builds a `Command` structure that contains:
- Simple commands with their arguments
- Redirections for each command
- Pipeline flag if two commands are connected

### Phase 3: Execution Engine (execute.c)

#### Built-in Commands
- Executed directly in the shell process (no fork)
- `cd`: Changes directory using `chdir()`
- `pwd`: Prints current directory using `getcwd()`
- `exit`: Exits the shell

#### External Commands
1. Fork a child process using `fork()`
2. In child: Setup redirections using `dup2()`
3. In child: Execute command using `execvp()`
4. In parent: Wait for child using `waitpid()`

#### I/O Redirection
- Use `open()` to open files with appropriate flags
- Use `dup2()` to redirect file descriptors
- Close original file descriptors after duplication

#### Pipelines
1. Create pipe using `pipe()`
2. Fork two child processes
3. First child: Redirect stdout to pipe write end
4. Second child: Redirect stdin to pipe read end
5. Parent: Close both pipe ends and wait for both children

## Technical Highlights

### POSIX System Calls Used
- `fork()`: Create child processes
- `execvp()`: Execute commands
- `waitpid()`: Wait for child processes
- `pipe()`: Create inter-process communication pipe
- `dup2()`: Duplicate file descriptors for redirection
- `open()`: Open files for redirection
- `close()`: Close file descriptors
- `chdir()`: Change directory
- `getcwd()`: Get current directory

### Memory Management
- Dynamic allocation for command structures
- Proper cleanup to prevent memory leaks
- Strings are allocated and freed appropriately

### Error Handling
- All system calls check for errors
- Informative error messages using `perror()`
- Graceful handling of invalid commands
- No crashes on empty lines or parse errors

## Limitations

- Single pipe only (no chaining like `cmd1 | cmd2 | cmd3`)
- No background jobs (`&`)
- No environment variable expansion (`$VAR`)
- No command history
- No tab completion
- No wildcards or globbing

## Future Enhancements

- Multiple pipes
- Background job support
- Signal handling (Ctrl+C, Ctrl+Z)
- Environment variable expansion
- Command history and editing
- Wildcards and globbing
- Command substitution
- Conditional execution (`&&`, `||`)

## Authors

Created as an Operating Systems assignment demonstrating:
- Lexical analysis with Flex
- Syntax parsing with Bison
- Process management with POSIX system calls
- Inter-process communication

## License

-MIT-License