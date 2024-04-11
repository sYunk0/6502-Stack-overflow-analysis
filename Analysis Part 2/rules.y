%{
#include <stdio.h>
#include <stdlib.h>
#include "parseTree.h"
#include "analysis.h"
#define YYDEBUG 1

extern int yylex();
int yyerror(char*);

ProgramTree* parseTree;
char  parseError;
%}


%union
{
    int number;
    char name[50];
    char instruction[4];
    struct Instruction* inst;
    struct Statement* stmt;
    struct Label* lb;
    struct Variable* var;
}

%token LABLE VARIABLE NUMBER INSTRUCTION LITERAL WHITESPACE NEWLINE COMMENT EMPTY_LABLE COMMA STRING ASSIGN SEGMENT BYTE RESERVE X Y PLUS MINUS
%type <number> NUMBER 
%type <name> VARIABLE EMPTY_LABLE STRING KEYWORD_SEGMENT
%type <instruction> INSTRUCTION
%type <inst> INSTRUCTION_SET
%type <stmt> STMT
%type <lb> POSITION_LABLE KEYWORD_RESERVE
%type <var> ASSIGNMENT

%%
prog
    : STMTS     
    ;

STMTS    
    : STMT                  {addStatement(parseTree,$1);}
    | STMTS NEWLINE STMT    {addStatement(parseTree,$3);}
    | NEWLINE STMTS
    | STMTS NEWLINE
    ;

STMT    
    : POSITION_LABLE    {$$ = createStatementFromLabel($1);}
    | INSTRUCTION_SET   {$$ = createStatementFromInstruction($1);}
    | ASSIGNMENT        {$$=createStatementFromVariable($1);}
    | KEYWORD_BYTE      {$$=NULL;}
    | KEYWORD_RESERVE   {$$=createStatementFromLabel($1);}
    | KEYWORD_SEGMENT   {$$=NULL; nextSegment(parseTree,$1);}
    ;

INSTRUCTION_SET
    : INSTRUCTION NUMBER COMMA X            {$$=createInstruction_number_X($1,$2);}
    | INSTRUCTION NUMBER COMMA Y            {$$=createInstruction_number_Y($1,$2);}
    | INSTRUCTION VARIABLE COMMA X          {$$=createInstruction_variable_X($1,$2);}
    | INSTRUCTION VARIABLE COMMA Y          {$$=createInstruction_variable_Y($1,$2);}
    
    | INSTRUCTION VARIABLE PLUS NUMBER     {$$=createInstruction_relative_plus($1,$2,$4);}
    | INSTRUCTION VARIABLE MINUS NUMBER     {$$=createInstruction_relative_minus($1,$2,$4);}

    | INSTRUCTION NUMBER            {$$ = createInstruction_number($1,$2);}
    | INSTRUCTION LITERAL NUMBER    {$$=createInstruction_literal($1,$3);}
    | INSTRUCTION VARIABLE          {$$=createInstruction_variable_number($1,$2);}
    | INSTRUCTION LITERAL VARIABLE  {$$=createInstruction_variable_literal($1,$3);}
    | INSTRUCTION EMPTY_LABLE       {$$=createInstruction_variable_literal($1,$2);}
    | INSTRUCTION                   {$$=createInstruction($1);}
    ;

ASSIGNMENT
    : VARIABLE ASSIGN NUMBER {$$ = createVariable($1,$3);}
    ;

KEYWORD_BYTE
    : BYTE STRING
    | BYTE NUMBER
    | BYTE NUMBER BYTE_EXTENSION
    ;

BYTE_EXTENSION
    : COMMA NUMBER
    | COMMA NUMBER BYTE_EXTENSION
    ;

KEYWORD_RESERVE
    : VARIABLE LABLE RESERVE NUMBER {$$ = createLabel($1);}
    ;

KEYWORD_SEGMENT
    : SEGMENT STRING    {strcpy($$,$2);}
    ;

POSITION_LABLE
    : VARIABLE LABLE    {$$ = createLabel($1);}
    | LABLE             {$$ = createLabel(":");}
    ;
%%

int yyerror(char* msg)
{
    parseError = 1;
    printf("Error: %s\n",msg);
    return 0;
}



int main(int argc, char** argv)
{
    parseError = 0;
    parseTree = createProgramTree();
    //yydebug = YYDEBUG;
    //yyin = fopen(argv[1], "r");
    yyparse();
    //fclose(yyin);

    //printParseTree(parseTree);
    if(parseError)
    {
        printf("Error while parsing file.");
    }
    else
    {
        //Rest of the analysis code;
        int size = 0;
        LabeledStatement **analysis_stmts = buildProgramBlocks(parseTree,&size);
        printf("\n");
        //printLabeledStatements(analysis_stmts,size);
        //printf("\n");
        printf("Performing Stack Analysis\n");
        stackCallAnalysis(analysis_stmts,size);
        //LabelChain** RL = ReachingLabelsAnalysis(analysis_stmts,size);
        //printf("Printing Results\n");
        //printf("\nReaching Labels:\n");
        //printReachingLabelsAnswer(analysis_stmts,RL,size);

        //printf("\n\nRTS return to labels:\n");
        //printSubroutineCallsToReturnTo(analysis_stmts,RL,size);

        freeLabeledStatements(analysis_stmts,size);
    }
    printf("\nDone.\n");
    return 0;
}



