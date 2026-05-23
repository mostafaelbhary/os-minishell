

#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#define MAX_ARGS 64
#define MAX_PATH 1024
#define MAX_LINE 1024


typedef enum {
    REDIR_TYPE_NONE,
    REDIR_TYPE_INPUT,      
    REDIR_TYPE_OUTPUT,     
    REDIR_TYPE_APPEND      
} RedirType;


typedef struct {
    RedirType type;
    char *filename;
} Redirection;


typedef struct {
    char **args;          
    int argc;              
    Redirection *redirs; 
    int redir_count;       
} SimpleCommand;


typedef struct {
    SimpleCommand *commands[2];  
    int cmd_count;               
    int has_pipe;               
} Command;


extern Command *current_command;


void init_command(void);
void add_simple_command(void);
void add_argument(char *arg);
void add_redirection(RedirType type, char *filename);
void set_pipe(void);
void clear_command(void);


int execute_command(Command *cmd);
int execute_builtin(SimpleCommand *cmd);
int is_builtin(const char *cmd);


int builtin_cd(char **args);
int builtin_pwd(char **args);
int builtin_exit(char **args);


char *expand_env_vars(const char *str);


void print_error(const char *msg);
void print_command(Command *cmd);  


int yyparse(void);
int yylex(void);
void yyerror(const char *s);
extern FILE *yyin;
extern int yylineno;

#endif 
