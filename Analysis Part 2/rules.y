%{
#include <stdio.h>
#include <stdlib.h>
#include "parseTree.h"
#include "analysis.h"
//#define YYDEBUG 1

extern int yylex();
int yyerror(char*);

ProgramTree* parseTree;
char  parseError;
int lineNumber;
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

%token LABLE VARIABLE NUMBER INSTRUCTION LITERAL WHITESPACE NEWLINE COMMENT EMPTY_LABLE COMMA STRING ASSIGN SEGMENT BYTE RESERVE X Y PLUS MINUS LINE_NUMBER
%type <number> NUMBER LINE_NUMBER NEWLINE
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
    | STMTS NEWLINE STMT    {addStatement(parseTree,$3);lineNumber=$2+1;}
    | STMTS NEWLINE         {lineNumber=$2+1;}
    | NEWLINE               {lineNumber=$1+1;}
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
    : INSTRUCTION NUMBER COMMA X            {$$=createInstruction_number_X($1,$2,lineNumber);}
    | INSTRUCTION NUMBER COMMA Y            {$$=createInstruction_number_Y($1,$2,lineNumber);}
    | INSTRUCTION VARIABLE COMMA X          {$$=createInstruction_variable_X($1,$2,lineNumber);}
    | INSTRUCTION VARIABLE COMMA Y          {$$=createInstruction_variable_Y($1,$2,lineNumber);}
    
    | INSTRUCTION VARIABLE PLUS NUMBER     {$$=createInstruction_relative_plus($1,$2,$4,lineNumber);}
    | INSTRUCTION VARIABLE MINUS NUMBER     {$$=createInstruction_relative_minus($1,$2,$4,lineNumber);}

    | INSTRUCTION NUMBER            {$$ = createInstruction_number($1,$2,lineNumber);}
    | INSTRUCTION LITERAL NUMBER    {$$=createInstruction_literal($1,$3,lineNumber);}
    | INSTRUCTION VARIABLE          {$$=createInstruction_variable_number($1,$2,lineNumber);}
    | INSTRUCTION LITERAL VARIABLE  {$$=createInstruction_variable_literal($1,$3,lineNumber);}
    | INSTRUCTION EMPTY_LABLE       {$$=createInstruction_variable_literal($1,$2,lineNumber);}
    | INSTRUCTION                   {$$=createInstruction($1,lineNumber);}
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
    lineNumber = 1;
    //yydebug = YYDEBUG;
    yyparse();
    //fclose(yyin);
    printf("\n");

    //printParseTree(parseTree);
    if(parseError)
    {
        printf("Could not parse file.\n");
    }
    else
    {
        //Rest of the analysis code;
        
        int size = 0;
        LabeledStatement **analysis_stmts = buildProgramBlocks(parseTree,&size);
        stackCallAnalysis(analysis_stmts,size);
        

        freeLabeledStatements(analysis_stmts,size);
    }
    //printf("\nDone.\n");
    return 0;
}



