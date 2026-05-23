
#include "shell.h"


typedef struct {
    const char *name;
    int (*func)(char **args);
} BuiltinCmd;

static BuiltinCmd builtins[] = {
    {"cd", builtin_cd},
    {"pwd", builtin_pwd},
    {"exit", builtin_exit},
    {NULL, NULL}
};


int is_builtin(const char *cmd) {
    if (!cmd) return 0;
    for (int i = 0; builtins[i].name != NULL; i++) {
        if (strcmp(cmd, builtins[i].name) == 0) {
            return 1;
        }
    }
    return 0;
}


int execute_builtin(SimpleCommand *cmd) {
    if (!cmd || !cmd->args || !cmd->args[0]) return -1;
    
    for (int i = 0; builtins[i].name != NULL; i++) {
        if (strcmp(cmd->args[0], builtins[i].name) == 0) {
            return builtins[i].func(cmd->args);
        }
    }
    return -1;
}


int builtin_cd(char **args) {
    const char *dir;
    
    if (args[1] == NULL) {

        dir = getenv("HOME");
        if (dir == NULL) {
            fprintf(stderr, "cd: HOME not set\n");
            return 1;
        }
    } else {
        dir = args[1];
    }
    
    if (chdir(dir) != 0) {
        perror("cd");
        return 1;
    }
    return 0;
}


int builtin_pwd(char **args) {
    char cwd[MAX_PATH];
    
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
        return 0;
    } else {
        perror("pwd");
        return 1;
    }
}


int builtin_exit(char **args) {
    int exit_code = 0;
    
    if (args[1] != NULL) {
        exit_code = atoi(args[1]);
    }
    
    exit(exit_code);
}


int setup_redirections(SimpleCommand *cmd) {
    for (int i = 0; i < cmd->redir_count; i++) {
        Redirection *redir = &cmd->redirs[i];
        int fd;
        
        switch (redir->type) {
            case REDIR_TYPE_INPUT:
                fd = open(redir->filename, O_RDONLY);
                if (fd < 0) {
                    perror(redir->filename);
                    return -1;
                }
                if (dup2(fd, STDIN_FILENO) < 0) {
                    perror("dup2");
                    close(fd);
                    return -1;
                }
                close(fd);
                break;
                
            case REDIR_TYPE_OUTPUT:
                fd = open(redir->filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) {
                    perror(redir->filename);
                    return -1;
                }
                if (dup2(fd, STDOUT_FILENO) < 0) {
                    perror("dup2");
                    close(fd);
                    return -1;
                }
                close(fd);
                break;
                
            case REDIR_TYPE_APPEND:
                fd = open(redir->filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (fd < 0) {
                    perror(redir->filename);
                    return -1;
                }
                if (dup2(fd, STDOUT_FILENO) < 0) {
                    perror("dup2");
                    close(fd);
                    return -1;
                }
                close(fd);
                break;
                
            default:
                break;
        }
    }
    return 0;
}


int execute_simple_external(SimpleCommand *cmd) {
    pid_t pid;
    int status;
    
    pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    } else if (pid == 0) {
        /* Child process */
        

        if (setup_redirections(cmd) < 0) {
            exit(1);
        }
        

        execvp(cmd->args[0], cmd->args);
        

        perror(cmd->args[0]);
        exit(127);
    } else {

        if (waitpid(pid, &status, 0) < 0) {
            perror("waitpid");
            return -1;
        }
        
        if (WIFEXITED(status)) {
            return WEXITSTATUS(status);
        }
    }
    return 0;
}

 
int execute_pipeline(Command *cmd) {
    int pipefd[2];
    pid_t pid1, pid2;
    int status;
    

    if (pipe(pipefd) < 0) {
        perror("pipe");
        return -1;
    }
    

    pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    } else if (pid1 == 0) {

        
      
        close(pipefd[0]);
        

        if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
            perror("dup2");
            exit(1);
        }
        close(pipefd[1]);
        

        if (setup_redirections(cmd->commands[0]) < 0) {
            exit(1);
        }
        

        execvp(cmd->commands[0]->args[0], cmd->commands[0]->args);
        perror(cmd->commands[0]->args[0]);
        exit(127);
    }
    

    pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    } else if (pid2 == 0) {

        

        close(pipefd[1]);
        

        if (dup2(pipefd[0], STDIN_FILENO) < 0) {
            perror("dup2");
            exit(1);
        }
        close(pipefd[0]);
        

        if (setup_redirections(cmd->commands[1]) < 0) {
            exit(1);
        }
        

        execvp(cmd->commands[1]->args[0], cmd->commands[1]->args);
        perror(cmd->commands[1]->args[0]);
        exit(127);
    }
    

    close(pipefd[0]);
    close(pipefd[1]);
    

    waitpid(pid1, &status, 0);
    waitpid(pid2, &status, 0);
    
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 0;
}


int execute_command(Command *cmd) {
    if (!cmd || cmd->cmd_count == 0) {
        return 0;  /* Empty command */
    }
    

    if (cmd->has_pipe && cmd->cmd_count == 2) {

        if (is_builtin(cmd->commands[0]->args[0]) || 
            is_builtin(cmd->commands[1]->args[0])) {
            fprintf(stderr, "Error: built-in commands cannot be used in pipelines\n");
            return 1;
        }
        return execute_pipeline(cmd);
    }
    

    SimpleCommand *simple_cmd = cmd->commands[0];
    

    if (is_builtin(simple_cmd->args[0])) {

        if (simple_cmd->redir_count > 0) {

            pid_t pid = fork();
            if (pid < 0) {
                perror("fork");
                return -1;
            } else if (pid == 0) {

                if (setup_redirections(simple_cmd) < 0) {
                    exit(1);
                }
                int ret = execute_builtin(simple_cmd);
                exit(ret);
            } else {

                int status;
                waitpid(pid, &status, 0);
                if (WIFEXITED(status)) {
                    return WEXITSTATUS(status);
                }
            }
        } else {

            return execute_builtin(simple_cmd);
        }
    } else {

        return execute_simple_external(simple_cmd);
    }
    
    return 0;
}


void print_error(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
}


void print_command(Command *cmd) {
    if (!cmd) {
        printf("Command: NULL\n");
        return;
    }
    
    printf("Command count: %d, Has pipe: %d\n", cmd->cmd_count, cmd->has_pipe);
    for (int i = 0; i < cmd->cmd_count; i++) {
        SimpleCommand *sc = cmd->commands[i];
        if (!sc) {
            printf("  Simple command %d: NULL\n", i);
            continue;
        }
        printf("  Simple command %d:\n", i);
        printf("    Args: ");
        if (sc->args) {
            for (int j = 0; j < sc->argc; j++) {
                printf("[%s] ", sc->args[j] ? sc->args[j] : "NULL");
            }
        } else {
            printf("(args is NULL)");
        }
        printf("\n");
        printf("    Redirections: %d\n", sc->redir_count);
        if (sc->redirs) {
            for (int j = 0; j < sc->redir_count; j++) {
                printf("      Type: %d, File: %s\n", sc->redirs[j].type, 
                       sc->redirs[j].filename ? sc->redirs[j].filename : "NULL");
            }
        }
    }
}
