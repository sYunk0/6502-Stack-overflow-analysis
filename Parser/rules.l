%{
#include <stdio.h>
#include <stdlib.h>
#include "rules.tab.h"

%}

text [a-zA-Z_][a-zA-Z0-9_]*
hexVal [$][0-9a-f]+
binVal [%][01]+
decVal [0-9]+
instruction [A-Z]{3}
newline \n

%%

;[.]* {printf("Comment\n");}
{decVal} {printf("decimal value\n"); yylval.number = atoi(yytext); return NUMBER;}
{hexVal} {printf("hex value\n");}
{instruction} {printf("instrction.\n"); sscanf(yytext, "%s", yylval.instruction); return INSTRUCTION;}
{text}: {printf("lable\n");return VARIABLE;}
:{text} {printf("variable\n"); return LABLE;}
. {printf("N/a\n"); return 0;}
\n {printf("newline\n");}

%%

yywrap() {return -1;}
