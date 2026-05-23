%{


#include "shell.h"


Command *current_command = NULL;


static char **temp_args = NULL;
static int temp_argc = 0;
static int temp_args_capacity = 0;
static Redirection *temp_redirs = NULL;
static int temp_redir_count = 0;
static int temp_redir_capacity = 0;


void init_temp_storage(void);
void free_temp_storage(void);
void add_temp_arg(char *arg);
void add_temp_redir(RedirType type, char *filename);
void commit_simple_command(void);

%}

%union {
    char *string;
}

%token <string> WORD
%token NEWLINE
%token PIPE
%token REDIR_IN REDIR_OUT REDIR_APPEND
%token ASSIGNMENT

%%

command_line:
    NEWLINE {
        /* Empty line */
    }
    | pipeline NEWLINE {
        YYACCEPT;
    }
    | error NEWLINE {
        yyerrok;
    }
    ;


pipeline:
    command {
        commit_simple_command();
    }
    | command PIPE {
        commit_simple_command();
        set_pipe();
        init_temp_storage();
    } command {
        commit_simple_command();
    }
    ;

command:
    WORD {
        add_temp_arg($1);
    }
    | command WORD {
        add_temp_arg($2);
    }
    | command redirection
    ;


redirection:
    REDIR_IN WORD {
        add_temp_redir(REDIR_TYPE_INPUT, $2);
    }
    | REDIR_OUT WORD {
        add_temp_redir(REDIR_TYPE_OUTPUT, $2);
    }
    | REDIR_APPEND WORD {
        add_temp_redir(REDIR_TYPE_APPEND, $2);
    }
    ;

%%


void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}

void init_command(void) {
    if (current_command) {
        clear_command();
    }
    current_command = (Command *)malloc(sizeof(Command));
    current_command->commands[0] = NULL;
    current_command->commands[1] = NULL;
    current_command->cmd_count = 0;
    current_command->has_pipe = 0;
    
    init_temp_storage();
}


void init_temp_storage(void) {
    temp_args_capacity = 16;
    temp_args = (char **)malloc(temp_args_capacity * sizeof(char *));
    temp_argc = 0;
    
    temp_redir_capacity = 4;
    temp_redirs = (Redirection *)malloc(temp_redir_capacity * sizeof(Redirection));
    temp_redir_count = 0;
}


void free_temp_storage(void) {
    if (temp_args) {
        free(temp_args);
        temp_args = NULL;
        temp_argc = 0;
        temp_args_capacity = 0;
    }
    if (temp_redirs) {
        free(temp_redirs);
        temp_redirs = NULL;
        temp_redir_count = 0;
        temp_redir_capacity = 0;
    }
}


void add_temp_arg(char *arg) {

    if (!current_command) {
        init_command();
    }
    if (!temp_args) {
        init_temp_storage();
    }
    if (temp_argc >= temp_args_capacity - 1) {
        temp_args_capacity *= 2;
        temp_args = (char **)realloc(temp_args, temp_args_capacity * sizeof(char *));
    }
    temp_args[temp_argc++] = arg;
}


void add_temp_redir(RedirType type, char *filename) {

    if (!current_command) {
        init_command();
    }
    if (!temp_redirs) {
        init_temp_storage();
    }
    if (temp_redir_count >= temp_redir_capacity) {
        temp_redir_capacity *= 2;
        temp_redirs = (Redirection *)realloc(temp_redirs, temp_redir_capacity * sizeof(Redirection));
    }
    temp_redirs[temp_redir_count].type = type;
    temp_redirs[temp_redir_count].filename = filename;
    temp_redir_count++;
}


void commit_simple_command(void) {
    if (!current_command) {
        fprintf(stderr, "Error: current_command is NULL in commit_simple_command\n");
        return;
    }
    
    if (temp_argc == 0) {
        return;  
    }
    
    SimpleCommand *cmd = (SimpleCommand *)malloc(sizeof(SimpleCommand));
    

    cmd->argc = temp_argc;
    cmd->args = (char **)malloc((temp_argc + 1) * sizeof(char *));
    for (int i = 0; i < temp_argc; i++) {
        cmd->args[i] = temp_args[i];
    }
    cmd->args[temp_argc] = NULL;
    

    cmd->redir_count = temp_redir_count;
    if (temp_redir_count > 0) {
        cmd->redirs = (Redirection *)malloc(temp_redir_count * sizeof(Redirection));
        for (int i = 0; i < temp_redir_count; i++) {
            cmd->redirs[i] = temp_redirs[i];
        }
    } else {
        cmd->redirs = NULL;
    }
    

    current_command->commands[current_command->cmd_count++] = cmd;
    

    free_temp_storage();
}


void set_pipe(void) {
    current_command->has_pipe = 1;
}


void clear_command(void) {
    if (!current_command) return;
    
    for (int i = 0; i < current_command->cmd_count; i++) {
        SimpleCommand *cmd = current_command->commands[i];
        if (cmd) {

            if (cmd->args) {
                for (int j = 0; j < cmd->argc; j++) {
                    free(cmd->args[j]);
                }
                free(cmd->args);
            }

            if (cmd->redirs) {
                for (int j = 0; j < cmd->redir_count; j++) {
                    free(cmd->redirs[j].filename);
                }
                free(cmd->redirs);
            }
            free(cmd);
        }
    }
    
    free(current_command);
    current_command = NULL;
}
