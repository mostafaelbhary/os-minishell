%{


#define _POSIX_C_SOURCE 200809L
#include "shell.h"
#include "shell.tab.h"
#include <string.h>


char *strdup(const char *);

void remove_newline(char *str) {
    int len = strlen(str);
    if (len > 0 && str[len-1] == '\n') {
        str[len-1] = '\0';
    }
}

%}


%option noyywrap
%option yylineno
%option interactive

%%

[ \t]+              { /* Skip whitespace */ }

\n                  { return NEWLINE; }

">>"                { return REDIR_APPEND; }

">"                 { return REDIR_OUT; }

"<"                 { return REDIR_IN; }

"|"                 { return PIPE; }

"="                 { return ASSIGNMENT; }

[^ \t\n|<>=]+       { 
                        yylval.string = strdup(yytext);
                        return WORD;
                    }

<<EOF>>             { return 0;  }

.                   { /* Ignore other characters */ }

%%


