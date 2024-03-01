%{
#include <stdio.h>
#include <stdlib.h>

extern int yylex();
int yyerror(char*);


%}


%union
{
    int number;
    char name[20];
    char instruction[4];
}

%token LABLE VARIABLE NUMBER INSTRUCTION ADDRESS
%type <number> NUMBER ADDRESS
%type <name> LABLE VARIABLE
%type <instruction> INSTRUCTION


%%
prog
    : STMTS {printf("Start\n");}
    ;

STMTS    
    : STMT {printf("single Statement\n");}
    | STMT '\n' STMTS {printf("double statements\n");}
    ;

STMT    
    : LABLE {printf("Lable1\n");}
    | INSTRUCTION ' ' NUMBER {printf("instruction + number\n");}
    | INSTRUCTION ' ' ADDRESS {printf("instruction + address\n");}
    | INSTRUCTION ' ' VARIABLE {printf("instruction'%s' + variable\n",$1);}
    ;
%%

int yyerror(char* msg)
{
    printf("Error: %s\n",msg);
    return 0;
}


int main(int argc, char** argv)
{
    //yyin = fopen(argv[1], "r");
    yyparse();
    //fclose(yyin);


    printf("\nDone.\n");
    return 0;
}



