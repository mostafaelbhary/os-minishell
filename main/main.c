

#include "shell.h"


static int shell_running = 1;


void print_prompt(void) {
    printf("minishell> ");
    fflush(stdout);
}


int main(int argc, char **argv) {
    int parse_result;
    

    init_command();
    

    yyin = stdin;
    

    printf("--------------------------\n");
    printf("  Minishell A simple shell\n");
    printf("--------------------------\n");
    printf("Type 'exit' to exit\n\n");
    

    while (shell_running) {

        print_prompt();
        

        parse_result = yyparse();
        

        if (parse_result != 0) {

            if (feof(yyin)) {
                printf("\n");
                break;
            }

            clear_command();
            init_command();
            continue;
        }
        

        if (current_command && current_command->cmd_count > 0) {
            
            execute_command(current_command);
            

            clear_command();
            init_command();
        } else {

            init_command();
        }
    }
    
   
    clear_command();
    
    printf("Goodbye!\n");
    return 0;
}
