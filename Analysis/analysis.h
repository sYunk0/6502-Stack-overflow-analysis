#ifndef ANALYSIS_H_
#define ANALYSIS_H_


#include "parseTree.h"

#define DEBUG_FREE 0
#define DEBUG_FLOWS 0

/*
create a lookup for all variables and labels
*/
typedef struct Flows
{
    struct Flows *next;
    int from;
    int to;
}Flows;

typedef struct LabelChain
{
    Label* lb;
    struct LabelChain *next;
}LabelChain;

typedef struct LabeledStatement
{
    Instruction* inst;
    int nLabels;
    Label **lbs;
    int flowsTo_size;
    int *flowsTo;
    int flowsFrom_size;
    int *flowsFrom;
}LabeledStatement;

typedef struct LabeledStatementChain
{
    LabeledStatement *data;
    struct LabeledStatementChain* next;
}LabeledStatementChain;

Flows* newFlow(int from, int to)
{
    Flows* temp = (Flows*)(malloc(1 * sizeof(Flows)));
    temp->next = NULL;
    temp->from = from;
    temp->to = to;

    return temp;
}

/*
Creates a statement with all the labels stored in an array.
Frees the pointer to lbs once all labels are transfered.
*/
LabeledStatement* newLabledStatement(Instruction* inst, LabelChain *lbs)
{
    LabeledStatement* temp = (LabeledStatement*)(malloc(1 * sizeof(LabeledStatement)));
    temp->inst = inst;
    temp->nLabels = 0;
    temp->lbs = NULL;
    LabelChain* current = lbs;
    if(DEBUG_FLOWS) printf("\titerationg over labels.\n");
    while(current != NULL)
    {
        temp->nLabels++;
        current = current->next;
        if(DEBUG_FLOWS) printf("%d",temp->nLabels);
    }

    temp->lbs = (Label**)(malloc(temp->nLabels * sizeof(Label*)));

    if(DEBUG_FLOWS) printf("\t%d lables in statement.\n",temp->nLabels);
    int i = 0;
    current = lbs;
    while(current != NULL)
    {
        temp->lbs[i] = current->lb;
        i++;
        current= current->next;
        free(lbs);
        lbs = current;
    }
    temp->flowsTo_size = 0;
    temp->flowsFrom_size = 0;
    temp->flowsTo = NULL;
    temp->flowsFrom = NULL;
    return temp;
}

LabeledStatementChain* newLabeledStatementChain(LabeledStatement *stmt)
{
    LabeledStatementChain* temp = (LabeledStatementChain*)(malloc(1 * sizeof(LabeledStatementChain)));
    temp->data =stmt;
    temp->next = NULL;
    return temp;
}

LabelChain* newLabelChain(Label *lb)
{
    LabelChain* temp = (LabelChain*)(malloc(1 * sizeof(LabelChain)));
    temp->lb = lb;
    temp->next = NULL;
}

Label* newEmptyLable(int num)
{
    Label* temp = (Label*)(malloc(1 * sizeof(Label)));
    
    temp->name[0] = 0;
    temp->num = num;
    return temp;
}

void freeLabeledStatement(LabeledStatement* stmt)
{

    freeInstruction(stmt->inst);
    if(DEBUG_FREE) printf("\tInstruction freed.\n");
    for(int i = 0; i < stmt->nLabels; i++)
    {
        freeLabel(stmt->lbs[i]);
        if(DEBUG_FREE) printf("\t\tLabel %d freed.\n",i);
    }
    free(stmt->lbs);
    if(DEBUG_FREE) printf("\tlable array freed.\n");
    free(stmt);
    if(DEBUG_FREE) printf("\tstatement freed.\n");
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

void freeLabeledStatementChain(LabeledStatementChain* stmts)
{
    LabeledStatementChain* current = stmts;
    while(current != NULL)
    {
        current = current->next;
        freeLabeledStatement(stmts->data);
        free(stmts);
        stmts = current;
    }
}

int labelChainLength(LabelChain* lbs)
{
    int counter = 0;
    while(lbs != NULL)
    {
        counter ++;
        lbs = lbs->next;

    }
    return counter;
}

void copyLableChain(LabelChain* source,LabelChain** dest)
{
    if(source != NULL)
    {
        *dest = newLabelChain(source->lb);
        source = source->next;
        LabelChain* temp = *dest;
        while(source!=NULL)
        {
            temp->next = newLabelChain(source->lb);
            temp = temp->next;
            source = source->next;
        }
    }
}

char inLableChain(LabelChain* lbs, char name[MAX_NAME_STRING_SIZE])
{
    while(lbs != NULL)
    {
        if(strcmp(lbs->lb->name,name) == 0)
        {
            return 1;
        }
        lbs = lbs->next;
    }
    return 0;
}

char cmpLabels(Label* lb1, Label* lb2)
{
    if(lb1->num == lb2->num)//compare the numbers
    {   
        return 1;
    }
    else if(lb1->num == -1)
    {
        if(strcmp(lb1->name,lb2->name) == 0)
        {
            return 1;
        }
    }
    return 0;
}

char inLableChain_cmp(LabelChain* lbs, Label* lb)
{
    while(lbs != NULL)
    {
        if(cmpLabels(lbs->lb,lb))
        {
            return 1;
        }
        lbs = lbs->next;
    }
    return 0;
}

/*
Union the elements of source to the linked list pointed to by dest
*/
char unionLableChain(LabelChain* source,LabelChain** dest)
{
    if(source == NULL)
    {
        //nothing to union
        return 0;
    }
    LabelChain* end = (*dest);
    if(end = NULL)
    {
        copyLableChain(source,dest);
        return 1;
    }
    else
    {
        char change = 0;
        //LabelChain* temp;
        while(source != NULL)
        {
            if(inLableChain_cmp(*dest,source->lb) == 0)//if not in dest
            {
                //add to dest;
                end->next = newLabelChain(source->lb);
                end = end->next;
                change = 1;
            }
            source = source->next;
        }
        return change;
    }
}


int getLabelIndex(LabeledStatement **stmts, int size, char name[MAX_NAME_STRING_SIZE], int currentIndex)
{
    if(strcmp(name,":-"))//Find the first empty label above
    {
        for (int i = currentIndex; i >= 0; i--)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,":") == 0)
                {
                    return i;
                }
            }
        } 
        return -1;
    }
    else if(strcmp(name,":+"))//Find the first empty label above
    {
       for (int i = currentIndex; i < size; i++)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,":") == 0)
                {
                    return i;
                }
            }
        } 
        return -1;
    }
    else
    {
        for (int i = 0; i < size; i++)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,name) == 0)
                {
                    return i;
                }
            }
        } 
    }

}

/*
Iterate over the Labeled statements array filling in the flowsTo and FlowsFrom arrays;
*/
Flows* createPseudoFlows(LabeledStatement **stmts, int size)
{
    /*
    Naturally each statement will flow from one to the next unless it is some kind of jump or branch statement
    A branch will flow to its next statement AND its branch
    A jump will flow to only the JUMP address
    A jump to subroutine will flow to that subroutine call address.
    A return from subroutine will flow to an end of program (-1).
    */
    Flows* flows,*lastFlow;
    flows = newFlow(-1,0);//Starter Flow
    lastFlow = flows;
    int tempLabel;

    for (int i = 0; i < size; i++)
    {
        //if the instruction is not a jump/branch/subroutine function, then it flows to it's index +1
        //if the instruction is a branch it will flow to the instruction with the branch label AND it's index +1
        //if the instruction is a JMP or JSR it will flow to the label.
        //if the instruction is a RTS it will flow to an end of program statement

        //Since we have an array of statements, the flows will be listed by index.
        switch (stmts[i]->inst->type)
        {
        case 4: //subroutine
            //find the label to jump to
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);
            lastFlow = lastFlow->next;
            break;
        case 5: // Return subroutine
            lastFlow->next = newFlow(i,-1);
            lastFlow = lastFlow->next;
            break; 
        case 6://jump
            //find the label to jump to
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);
            lastFlow = lastFlow->next;
            break;
        case 7: // branch
            //find the label to jump to
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);
            lastFlow->next->next = newFlow(i,i+1);
            lastFlow = lastFlow->next->next;
            break;
        default: // normal flow
            lastFlow->next = newFlow(i,i+1);
            lastFlow = lastFlow->next;
            break;
        }

    }

    return flows;
}

LabeledStatement ** buildProgramBlocks(ProgramTree *prgm, int* size_ptr)
{
    /*
    Iterate over all the startup segment
    */
    statementChain *temp = prgm->startup->stmts;
    LabelChain *labs,*last_label;
    LabeledStatementChain *stmts,*current;
    labs = NULL;
    last_label = NULL;
    stmts = NULL;
    current = NULL;
    int counter = 0;

    int labelStart = prgm->startup->numStatements;
    while (temp != NULL)    
    {
        //create lable for line number;
        if(labs == NULL)
        {
            labs = newLabelChain(newEmptyLable(counter));
            counter++;
            last_label = labs;
        }
        switch (temp->data->type)
        {
        case 0: //Instruction
            if(DEBUG_FLOWS) printf("Adding statemtn to chain.");
            if(stmts == NULL)
            {
                if(DEBUG_FLOWS) printf("\tFirst.\n");
                stmts = newLabeledStatementChain(newLabledStatement(temp->data->inst,labs));
                current = stmts;
            }
            else
            {
                if(DEBUG_FLOWS) printf("\tnot first.\n");
                current->next = newLabeledStatementChain(newLabledStatement(temp->data->inst,labs));
                current = current->next;
            }
            labs = NULL;
            break;
        case 1: //Lable
            if(DEBUG_FLOWS) 
            {
                printf("adding label to chain\t");
                printLable(temp->data->lb);
            }
            last_label->next = newLabelChain(temp->data->lb);
            last_label = last_label->next;
            break;
        case 2: // Variable
            break;
        default:
            printf("Error on statement type.\n");
            break;
    }
        
        temp = temp->next;
    }

    //Transfer the linked list of labeled statements to an array
    LabeledStatement **stmts_array= (LabeledStatement**)(malloc(counter*sizeof(LabeledStatement*)));
    counter = 0;
    current = stmts;
    while(current != NULL)
    {
        stmts_array[counter] = current->data;
        counter++;
        current = current->next;
        free(stmts); // free each node of the linked list as it is used.
        stmts = current;
    }

    //the size of the array is stored in counter;
    // the array is stored in stmts_array;
    *size_ptr = counter;
    return stmts_array;
}

void printLabeledStatement(LabeledStatement* stmt)
{
    for (int i = 0; i < stmt->nLabels; i++)
    {
        printLable(stmt->lbs[i]);
    }
    printf("\t");
    printInstruction(stmt->inst);
}

void printLabeledStatements(LabeledStatement **stmts, int size)
{
    for (int i = 0; i < size; i++)
    {
        printLabeledStatement(stmts[i]);
    }
}

void freeLabeledStatements(LabeledStatement **stmts, int size)
{
    if(DEBUG_FREE) printf("FREEING STATEMENTS.\n");
    for (int i = 0; i < size; i++)
    {
        if(DEBUG_FREE) printf("FREEING STATEMENT %d.\n",i);
        freeLabeledStatement(stmts[i]);
    }
    free(stmts);
}

/*
Perform a reaching labels equation for the entry to a program point
*/
char RL_entry(int point, LabeledStatement** stmts, LabelChain **programPoints, Flows* flows)
{
    int statementNumber = point/2;
    if(point == 0)
    {
        //empty set
        if(programPoints[0] != NULL)
        {
            freeLableChain(programPoints[0]);
            return 1;
        }
        else
        {
            return 0;
        }
    }
    else if(point%2 == 0)//is even = entry points
    {
        //Union all flows into this point
        Flows* temp = flows;
        char change = 0;
        while(temp!= NULL)
        {
            if(temp->to == statementNumber && temp->from != -1)
            {
                change += unionLableChain(programPoints[2*(temp->from)+1],&programPoints[point]);
            }
        }
        return change >= 1;
    }
    return 0;
}

/*
Perform a reaching labels equation for the entry to a program point

RL_i = (RL_{i-1} - kill_RL(stmt)) \cup gen_RL(stmt);
*/
char RL_exit(int point, LabeledStatement** stmts, LabelChain **programPoints, Flows* flows)
{
    int statementNumber = point/2;
    char change = 0;
    if(point%2 == 1)//is odd = exit points
    {
        //Take the programPoint -1 and kill if a RTS or
        if(stmts[statementNumber]->inst->format == 5)
        {
            //dont copy the data over
            programPoints[point] = NULL;
        }
        else
        {
            //copy the data over
            change = unionLableChain(programPoints[point-1],&programPoints[point]);
        }

        //union with the generted lables
        if(programPoints[point] == NULL)
        {
            programPoints[point] = newLabelChain(stmts[statementNumber]->lbs[0]);
            LabelChain* end = programPoints[point];
            change = 1;
            for(int i = 1; i < stmts[statementNumber]->nLabels; i++)
            {
                end->next = newLabelChain(stmts[statementNumber]->lbs[i]);
                end = end->next;
            }
        }
        else
        {
            LabelChain* end = programPoints[point];
            for(int i = 0; i < stmts[statementNumber]->nLabels; i++)
            {
                if(inLableChain_cmp(programPoints[point],stmts[statementNumber]->lbs[i]) == 0)
                {
                    change = 1;
                    end->next = newLabelChain(stmts[statementNumber]->lbs[i]);
                    end = end->next;
                }
            }
        }
        return change >= 1;

    }
    return 0;
}


/*
For each program point, what are all possible labels that can lead to that point?

This is a forward may analysis.
*/
void ReachingLabelsAnalysis(LabeledStatement **stmts, int size)
{
    //For each program point, what are all possible labels that can lead to that point?
    Flows* flows = createPseudoFlows(stmts, size);

    LabelChain **programPoints = (LabelChain**)(malloc(2 * size * sizeof(LabelChain*)));
    for (int i = 0; i < 2*size; i++)
    {
        programPoints[i] = NULL; // initalize to the empty set;
    }

    char done = 1;
    char change = 0;
    while(done == 0)
    {
        done = 1;
        //Perform chaotic iterations
        for (int i = 0; i < 2*size; i++)
        {
            if(i%2 == 0)
            {
                //even point = entry;
                if(RL_entry(i,stmts,programPoints,flows))
                {
                    done = 0;
                }
            }
            else
            {
                //even point = entry;
                if(RL_exit(i,stmts,programPoints,flows))
                {
                    done = 0;
                }
            }
            
        }
    }



}


















#endif
