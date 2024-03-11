#ifndef ANALYSIS_H
#define ANALYSIS_H
#include "parseTree.h"


#endif


/*
create a lookup for all variables and labels
*/

typedef struct LabelChain
{
    Lable* lb;
    struct LabelChain *next;
}LabelChain;

typedef struct LabeledStatement
{
    Statement* stmt;
    int nLabels;
    Lable **lbs;
}LabeledStatement;


LabeledStatement* newLabledStatement(Statement* stmt)
{
    LabeledStatement* temp = (LabeledStatement*)(malloc(1 * sizeof(LabeledStatement)));
    temp->stmt = stmt;
    temp->nLabels = 0;
    temp->lbs = NULL;
    return temp;
}

LabelChain* newLabelChain(Lable *lb)
{
    LabelChain* temp = (LabelChain*)(malloc(1 * sizeof(LabelChain)));
    temp->lb = lb;
    temp->next = NULL;
}

void freeLableChain(LabelChain* lbs)
{
    LabelChain* current = lbs;
    while(current != NULL)
    {
        current = current->next;
        freeLabel(lbs->lb);
        free(lbs);
        lbs = current;
    }
}

void buildFlows(ProgramTree *prgm)
{
    /*
    Iterate over all the startup segment
    */
    statementChain* temp = prgm->startup->stmts;
    LabelChain *labs = NULL;
    int counter = 0;
    while (temp != NULL)    
    {
        switch (temp->data->type)
        {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        default:
            printf("Error on statement type.\n");
            break;
    }
        temp = temp->next;

    }
}
