#define MAX_NAME_STRING_SIZE 30
#ifndef PARSE_TREE_H_
#define PARSE_TREE_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define DEBUG_OUPUT 0


typedef struct Instruction
{/*
    #type
    1 = arithmetic
    2 = stack push
    3 = stack pop
    4 = subroutine
    5 = return
    6 = jump
    7 = branch
    8 = no logic
    */
    char type;
    
    /*
    #format
    0 = address type
    1 = variable address type
    2 = numeric type
    3 = variable numeric type
    4 = No input
    5 = abs_x,number
    6 = abs_x,var
    7 = abs_y,number
    8 = abs_y,var
    9 = relative plus
    10 = relative minus
    */
    char format;
    char name[4];
    char address[MAX_NAME_STRING_SIZE];

    char X_or_Y;// 0 if x, 1 if y
    int value;
    int lineNumber;

}Instruction;

typedef struct Label
{
    int num;
    char name[MAX_NAME_STRING_SIZE];
}Label;

typedef struct Variable
{
    char name[MAX_NAME_STRING_SIZE];
    int value;
}Variable;

typedef struct Statement
{
    /*
    0 = instruction
    1 = lable
    */
    int type;
    Instruction *inst; 
    Label *lb;
    Variable *var;
    int order;
}Statement;

typedef struct statementChain
{
    Statement* data;
    struct statementChain* next;
}statementChain;

typedef struct Segment
{
    int numStatements;
    statementChain *stmts;
    statementChain *last;

}Segment;


typedef struct ProgramTree
{
    char currentSegment;
    Segment *header;
    Segment *zeroPage;
    Segment *startup;

}ProgramTree;

char getInstructionType(char inst[])
{
    /*
    PHP PHA = 2
    PLP PLA = 3
    BRK JSR = 4
    RTS RTI = 5
    JMP = 6
    BCC BCS BEQ BMI BNE BPL BVC BVS = 7
    CLC CLI CLV SEC SED SEI = 8
    arithmetic = 1
    */
    if(strcmp(inst,"PHP") == 0 || strcmp(inst,"PHA") == 0 )
    {
        return 2;
    }
    else if (strcmp(inst,"PLP") == 0 || strcmp(inst,"PLA") == 0 )
    {
        return 3;
    }
    else if (strcmp(inst,"JSR") == 0
         || strcmp(inst,"BRK") == 0)
    {
        return 4;
    }
    else if (strcmp(inst,"RTS") == 0 || strcmp(inst,"RTI") == 0 )
    {
        return 5;
    }
    else if (strcmp(inst,"JMP") == 0)
    {
        return 6;
    }
    else if(strcmp(inst,"BCC") == 0
         || strcmp(inst,"BCS") == 0
         || strcmp(inst,"BEQ") == 0
         || strcmp(inst,"BMI") == 0
         || strcmp(inst,"BNE") == 0
         || strcmp(inst,"BPL") == 0
         || strcmp(inst,"BVC") == 0
         || strcmp(inst,"BVS") == 0)
    {
        return 7;
    }
    else if (strcmp(inst,"CLC") == 0 
        || strcmp(inst,"CLI") == 0  
        || strcmp(inst,"CLV") == 0  
        || strcmp(inst,"SEC") == 0  
        || strcmp(inst,"SED") == 0  
        || strcmp(inst,"SEI") == 0  
        || strcmp(inst,"NOP") == 0)
    {
        return 8;
    }
    else
    {
        return 1;
    }
}

Instruction* createInstruction_number(char name[], int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 0;

    temp->name[0] = name[0];
    temp->name[1] = name[1];
    temp->name[2] = name[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);

    temp->value = val;
    temp->lineNumber = lineNumber;
    if(DEBUG_OUPUT) printf("Instruction(%s) %d -> %d.\n",temp->name,temp->type, temp->value);
    return temp;
}

Instruction* createInstruction_literal(char name[], int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 2;

    temp->name[0] = name[0];
    temp->name[1] = name[1];
    temp->name[2] = name[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->lineNumber = lineNumber;

    temp->value = val;
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %d.\n",temp->name,temp->type, temp->value);
    return temp;
}

Instruction* createInstruction_variable_number(char inst[], char name[] , int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 1;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->lineNumber = lineNumber;

    strcpy(temp->address,name);
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s.\n",temp->name,temp->type, temp->address);
    return temp;
}

Instruction* createInstruction_variable_literal(char inst[], char name[], int lineNumber )
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 3;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->lineNumber = lineNumber;

    strcpy(temp->address,name);
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s.\n",temp->name,temp->type, temp->address);
    return temp;
}

Instruction* createInstruction_variable_X(char inst[], char name[], int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 6;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = 0;
    temp->X_or_Y = 0;
    temp->lineNumber = lineNumber;

    strcpy(temp->address,name);
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s,X.\n",temp->name,temp->type, temp->address);
    return temp;
}

Instruction* createInstruction_variable_Y(char inst[], char name[], int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 8;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = 0;
    temp->X_or_Y = 1;
    temp->lineNumber = lineNumber;

    strcpy(temp->address,name);
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s,Y.\n",temp->name,temp->type, temp->address);
    return temp;
}

Instruction* createInstruction_number_X(char inst[], int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 5;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = val;
    temp->X_or_Y = 0;
    temp->lineNumber = lineNumber;

    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %d,X.\n",temp->name,temp->type, temp->value);
    return temp;
}

Instruction* createInstruction_number_Y(char inst[], int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 7;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = val;
    temp->X_or_Y = 1;
    temp->lineNumber = lineNumber;

    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %d,Y.\n",temp->name,temp->type, temp->value);
    return temp;
}

Instruction* createInstruction_relative_plus(char inst[],char name1[] ,int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 9;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = val;

    strcpy(temp->address,name1);
    temp->lineNumber = lineNumber;

    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s+%d.\n",temp->name,temp->type, temp->address,temp->value);
    return temp;
}

Instruction* createInstruction_relative_minus(char inst[],char name1[] ,int val, int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 10;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;
    temp->type = getInstructionType(temp->name);
    temp->value = val;

    strcpy(temp->address,name1);
    temp->lineNumber = lineNumber;

    if(DEBUG_OUPUT)  printf("Instruction(%s) %d -> %s-%d.\n",temp->name,temp->type, temp->address,temp->value);
    return temp;
}

Instruction* createInstruction(char inst[], int lineNumber)
{
    Instruction* temp = (Instruction*)(malloc(1 * sizeof(Instruction)));
    temp->format = 4;

    temp->name[0] = inst[0];
    temp->name[1] = inst[1];
    temp->name[2] = inst[2];
    temp->name[3] = 0;

    temp->type = getInstructionType(temp->name);
    temp->value = 0;
    temp->lineNumber = lineNumber;
    if(DEBUG_OUPUT)  printf("Instruction(%s) %d.\n",temp->name,temp->type);
    return temp;
}

Label* createLabel(char name[MAX_NAME_STRING_SIZE])
{
    Label* temp = (Label*)(malloc(1 * sizeof(Label)));
    strcpy(temp->name,name);
    temp->num = -1;
    if(DEBUG_OUPUT)  printf("Label(%s):'%s'.\n",temp->name,name);
    return temp;
}

Variable* createVariable(char name[], int val)
{
    Variable* temp = (Variable*)(malloc(1 * sizeof(Variable)));
    strcpy(temp->name,name);
    temp->value = val;
    
    if(DEBUG_OUPUT)  printf("Variable(%s):='%d'.\n",temp->name,temp->value);
    return temp;

}

Statement* createStatementFromLabel(Label* lb)
{
    Statement* temp = (Statement*)(malloc(1 * sizeof(Statement)));
    temp->type = 1;
    temp->lb = lb;
    temp->order = 0;
    if(DEBUG_OUPUT)  printf("Statement(%d).\n",temp->type);
    return temp;
}

Statement* createStatementFromInstruction(Instruction* inst)
{
    Statement* temp = (Statement*)(malloc(1 * sizeof(Statement)));
    temp->type = 0;
    temp->inst = inst;
    temp->order = 0;
    if(DEBUG_OUPUT)  printf("Statement from instruction(%d).\n",temp->type);
    return temp;
}

Statement* createStatementFromVariable(Variable* var)
{
    Statement* temp = (Statement*)(malloc(1 * sizeof(Statement)));
    temp->type = 2;
    temp->var = var;
    temp->order = 0;
    if(DEBUG_OUPUT)  printf("Statement from Variable(%d).\n",temp->type);
    return temp;
}

void nextSegment(ProgramTree* prgm, char segmentName[])
{
    if(strcmp("\"HEADER\"",segmentName) == 0)
    {
        prgm->currentSegment = 0;
    }
    else if(strcmp("\"ZEROPAGE\"",segmentName) == 0)
    {
        prgm->currentSegment = 1;
    }
    else if(strcmp("\"STARTUP\"",segmentName) == 0)
    {
        prgm->currentSegment = 2;
    }
    else
    {
        if(DEBUG_OUPUT)  printf("Incorect segment name = %s.\n",segmentName);
    }
}

Segment* createSegment()
{
    Segment* temp = (Segment*)(malloc(1 * sizeof(Segment)));
    temp ->numStatements = 0;
    temp ->stmts = NULL;
    temp ->last = NULL;
    return temp;
}

ProgramTree* createProgramTree()
{
    ProgramTree* temp = (ProgramTree*)(malloc(1 * sizeof(ProgramTree)));
    temp->currentSegment = -1;
    temp->header = createSegment();
    temp->zeroPage = createSegment();
    temp->startup = createSegment();
    return temp;
}

void addStatement(ProgramTree* prgm, Statement* stmt)
{
    //if(DEBUG_OUPUT)  printf("\n\t%d\n",1);
    if(stmt != NULL)
    {
        //if(DEBUG_OUPUT)  printf("\n\tseg type %d\n",prgm->currentSegment);;
        Segment* seg;
        switch (prgm->currentSegment)
        {
        case 0:
            seg = prgm->header;
            //if(DEBUG_OUPUT)  printf("\n\tsegment num: %d\n",0);
            break;
        case 1:
            seg = prgm->zeroPage;
            //if(DEBUG_OUPUT)  printf("\n\tsegment num: %d\n",1);
            break;
        case 2:
            seg = prgm->startup;
            //if(DEBUG_OUPUT)  printf("\n\tsegment num: %d\n",2);
            break;
        
        default:
            //if(DEBUG_OUPUT)  printf("Error on current segemnt(%d).\n",prgm->currentSegment);
            return;
        }
        //if(DEBUG_OUPUT)  printf("\n\t%d\n",seg);
        if(seg->numStatements <= 0)
        {
            //printf("\n\t%d\n",4);
            statementChain* temp = (statementChain*)(malloc(1 * sizeof(statementChain)));
            temp ->data = stmt;
            temp->data->order = 1;
            temp->next = NULL;

            seg->last = temp;
            seg->stmts = temp;
            seg->numStatements = 1;
            if(DEBUG_OUPUT)  printf("Adding first statement to parse tree(%d).\n",seg->numStatements);
            //printf("\n\t%d\n",4);
        }
        else
        {
            //printf("\n\t%d\n",5);
            statementChain* temp = (statementChain*)(malloc(1 * sizeof(statementChain)));
            temp ->data = stmt;
            temp->next = NULL;
            temp->data->order = seg->numStatements + 1;
            
            seg->last->next = temp;
            seg->last = seg->last->next;
            seg->numStatements++;
            if(DEBUG_OUPUT)  printf("Adding next statement to parse tree(%d).\n",seg->numStatements);

        }
    }
}

void printInstruction(Instruction* inst)
{
    /*
    #type
    0 = address type
    1 = variable address type
    2 = numeric type
    3 = variable numeric type
    4 = No input
    5 = abs_x
    6 = abs_y
    7 = relative plus
    8 = relative minus
    #format
    1 = arithmetic
    2 = stack push
    3 = stack pop
    4 = subroutine
    5 = return
    6 = jump
    7 = no logic
    */
    switch (inst->format)
    {
    case 0://address
        printf("Instruction(%s): %d @ line: %d",inst->name,inst->value,inst->lineNumber);
        break;
    case 1://variable address type
        printf("Instruction(%s): %s @ line: %d",inst->name,inst->address,inst->lineNumber);
        break;
    case 2://numeric
        printf("Instruction(%s): #%d @ line: %d",inst->name,inst->value,inst->lineNumber);
        break;
    case 3://var numeric
        printf("Instruction(%s): #%s @ line: %d",inst->name,inst->address,inst->lineNumber);
        break;
    case 5://abs_x,number
        printf("Instruction(%s): %d,X @ line: %d",inst->name,inst->value,inst->lineNumber);
        break;
    case 6://abs_x,var
        printf("Instruction(%s): %s,X @ line: %d",inst->name,inst->address,inst->lineNumber);
        break;
    case 7://abs_y,number
        printf("Instruction(%s): %d,Y @ line: %d",inst->name,inst->value,inst->lineNumber);
        break;
    case 8://vabs_y,var
        printf("Instruction(%s): %s,Y @ line: %d",inst->name,inst->address,inst->lineNumber);
        break;
    case 9://relative plus
        printf("Instruction(%s): %s+%d @ line: %d",inst->name,inst->address,inst->value,inst->lineNumber);
        break;
    case 10://relative minus
        printf("Instruction(%s): %s-%d @ line: %d",inst->name,inst->address,inst->value,inst->lineNumber);
        break;
    default:
        printf("Instruction(%s) @ line: %d",inst->name,inst->lineNumber);
    
        break;
    }
    

        
}

void printLable(Label* lb)
{   
    if(strlen(lb->name) == 0)
    {
        printf("Label: #%d\n",lb->num);
    }
    else
    {
        printf("Label: '%s'\n",lb->name);
    }
}

void printVariable(Variable *var)
{
    printf("Variable: %s := %d\n",var->name,var->value);
}

void printStatement(Statement* stmt)
{
   
    printf("%03d |\t",stmt->order);
    switch (stmt->type)
    {
    case 0:
        printInstruction(stmt->inst);
        printf("\n");
        break;
    case 1:
        printLable(stmt->lb);
        break;
    case 2:
        printVariable(stmt->var);
        break;
    default:
        printf("Error on statement type.\n");
        break;
    }
    
}

void printSegment(Segment* seg)
{
    printf("nLines = %d.\n",seg->numStatements);
    statementChain* temp = seg->stmts;
    int counter = 0;
    while (temp != NULL)    
    {
        
        printStatement(temp->data);
        temp = temp->next;

    }
}

void printParseTree(ProgramTree* prgm)
{
    printf("\nParse tree.\n");
    printf("Header segment:\n");
    printSegment(prgm->header);

    printf("Zero Page segment:\n");
    printSegment(prgm->zeroPage);

    printf("Start up segment:\n");
    printSegment(prgm->startup);
    
}

void freeLabel(Label* lb)
{
    //free(lb->name);
    free(lb);
}

void freeInstruction(Instruction* inst)
{

    //free(inst->name);
    //free(inst->address);
    
    free(inst);
}

void freeVariable(Variable* var)
{
    //free(var->name);
    free(var);
}

void freeStatement(Statement* stmt)
{
    if(stmt->inst != NULL)
    {
        freeInstruction(stmt->inst);
    }
    if(stmt->lb != NULL)
    {
        freeLabel(stmt->lb);
    }
    if(stmt->var != NULL)
    {
        freeVariable(stmt->var);
    }
    free(stmt);
}

void freeStatmentChain(statementChain* stmts)
{
    statementChain* current = stmts;
    while(current != NULL)
    {
        current = current->next;
        freeStatement(stmts->data);
        free(stmts);
        stmts = current;
    }
}


#endif








