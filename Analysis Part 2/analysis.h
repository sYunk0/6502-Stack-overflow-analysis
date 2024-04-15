#ifndef ANALYSIS_H_
#define ANALYSIS_H_


#include "parseTree.h"

#define DEBUG_FREE 0
#define DEBUG_FLOWS 0
#define DEBUG_PSEUDOFLOW 0
#define DEBUG_ANALYSIS 0
#define DEBUG_REMOVE_EMPTY_LABELS 0
#define DEBUG_RTS_INTERSECTION 0
#define DEBUG_STACK_ANALYSIS 0
#define DEBUG_TRUE_FLOWS 0
#define DEBUG_COPY_HOLDER 0

/*
create a lookup for all variables and labels
stored as a linked list of all possible flows in the program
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
}LabeledStatement;

typedef struct LabeledStatementChain
{
    LabeledStatement *data;
    struct LabeledStatementChain* next;
}LabeledStatementChain;

typedef struct StackCallRatio
{
    int pushes;
    int pops;
    int difference;
}StackCallRatio;

typedef struct StackCallHolder
{
    Instruction *inst;
    int id;
    char isLooped;
    struct StackCallHolder* next;
}StackCallHolder;

StackCallHolder* newHolder(Instruction* inst, int id, char isLooped, StackCallHolder *next)
{
    StackCallHolder *temp = (StackCallHolder*)(malloc(1 * sizeof(StackCallHolder)));
    temp->inst= inst;
    temp->id = id;
    temp->isLooped = isLooped;
    temp->next = next;
    return temp;
}

StackCallRatio* newRatio()
{
    StackCallRatio* temp = (StackCallRatio*)(malloc(1 * sizeof(StackCallRatio)));
    temp->pushes = 0;
    temp->pops = 0;
    temp->difference = 0;

    return temp;
}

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
        //freeLabel(lbs->lb);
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

void copyLableChain(LabelChain* source,LabelChain** programPoints,int pointToChange)
{
    if(DEBUG_ANALYSIS)printf("\t\t\t\tCopying LabelChain to %d\n",pointToChange);
    if(source != NULL)
    {
        //if(programPoints[pointToChange] != NULL) printf("\nBAD\n");
        freeLableChain(programPoints[pointToChange]);
        programPoints[pointToChange] = newLabelChain(source->lb);
        if(DEBUG_ANALYSIS)
        {
            printf("\t\t\t\t\tCopy");
            printLable(source->lb);
        }
        source = source->next;
        
        LabelChain* temp = programPoints[pointToChange];
        while(source!=NULL)
        {
            temp->next = newLabelChain(source->lb);
            if(DEBUG_ANALYSIS)
            {
                printf("\t\t\t\t\tCopy");
                printLable(source->lb);
            }
            temp = temp->next;
            source = source->next;
        }
    }
    else if(DEBUG_ANALYSIS)printf("\t\t\t\t\tSouce is NULL\n");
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

/*
compares two Labels for equivalence.
returns 1 if name and number are equal
else, return 0
*/
char cmpLabels(Label* lb1, Label* lb2)
{
    //printf("4\n");
    if(lb1 == NULL || lb2 == NULL)
    {
        //printf("5\n");
        return 0;//no match if null
    }
    else if((lb1->num != -1) && (lb1->num == lb2->num))//compare the numbers
    {   
        //printf("6\n");
        return 1;
    }
    else if(lb1->num == -1)
    {
        //printf("7\n");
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
char unionLableChain(LabelChain* source,LabelChain** programPoints,int pointToChange)
{
    if(DEBUG_ANALYSIS)printf("\t\t\tUnionLabel Chains\n");
    if(source == NULL)
    {
        if(DEBUG_ANALYSIS)printf("\t\t\t\tNothing to union\n");
        //nothing to union
        return 0;
    }
    LabelChain* end = programPoints[pointToChange];
    if(end == NULL)
    {
        if(DEBUG_ANALYSIS)printf("\t\t\t\tDest = NULL\n");
        copyLableChain(source,programPoints,pointToChange);
        return 1;
    }
    else
    {
        if(DEBUG_ANALYSIS)printf("\t\t\t\tCopying over nonexistant labels.\n");
        while(end->next != NULL)
        {
            end = end->next;
        }
        char change = 0;
        //LabelChain* temp;
        while(source != NULL)
        {
            if(inLableChain_cmp(programPoints[pointToChange],source->lb) == 0)//if not in dest
            {
                if(DEBUG_ANALYSIS)
                {
                    printf("\t\t\t\t\tcopy ");
                    printLable(source->lb);
                }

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
    if(strcmp(name,":-")==0)//Find the first empty label above
    {
        if(DEBUG_PSEUDOFLOW)printf("\t\t\tFinding index of :- above %d\n",currentIndex);
        for (int i = currentIndex; i >= 0; i--)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,":") == 0)
                {
                    if(DEBUG_PSEUDOFLOW)printf("\t\t\t\tFound at %d\n",i);
                    return i;
                }
            }
        } 
        return -1;
    }
    else if(strcmp(name,":+")==0)//Find the first empty label above
    {
        if(DEBUG_PSEUDOFLOW)printf("\t\t\tFinding index of :+ below %d\n",currentIndex);
        for (int i = currentIndex; i < size; i++)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,":") == 0)
                {
                    if(DEBUG_PSEUDOFLOW)printf("\t\t\t\tFound at %d\n",i);
                    return i;
                }
            }
        } 
        return -1;
    }
    else
    {
        if(DEBUG_PSEUDOFLOW)printf("\t\t\tFinding index of '%s'\n",name);
        for (int i = 0; i < size; i++)
        {
            for (int j = 0; j < stmts[i]->nLabels; j++)
            {
                if(strcmp(stmts[i]->lbs[j]->name,name) == 0)
                {
                    if(DEBUG_PSEUDOFLOW)printf("\t\t\t\tFound at %d\n",i);
                    return i;
                }
            }
        } 
    }
    return -1;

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
    if(DEBUG_PSEUDOFLOW)printf("Creating Pseudo flows\n");
    for (int i = 0; i < size; i++)
    {
        if(DEBUG_PSEUDOFLOW)
        {
            printf("\tStatement(%d): ",i);
            printInstruction(stmts[i]->inst);
        }
        //if the instruction is not a jump/branch/subroutine function, then it flows to it's index +1
        //if the instruction is a branch it will flow to the instruction with the branch label AND it's index +1
        //if the instruction is a JMP or JSR it will flow to the label.
        //if the instruction is a RTS it will flow to an end of program statement

        //Since we have an array of statements, the flows will be listed by index.
        switch (stmts[i]->inst->type)
        {
        case 4: //subroutine
            if(DEBUG_PSEUDOFLOW)printf("\t\tIs subroutine\n");
            //find the label to jump to
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);//go to the label
            lastFlow = lastFlow->next;
            lastFlow->next = newFlow(i,i+1); // then go to the next statement
            lastFlow = lastFlow->next;
            break;
        case 5: // Return subroutine
            if(DEBUG_PSEUDOFLOW)printf("\t\tIs RTS\n");
            lastFlow->next = newFlow(i,-1);
            lastFlow = lastFlow->next;
            break; 
        case 6://jump
            //find the label to jump to
            if(DEBUG_PSEUDOFLOW)printf("\t\tIs jump\n");
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);
            lastFlow = lastFlow->next;
            break;
        case 7: // branch
            if(DEBUG_PSEUDOFLOW)printf("\t\tIs branch\n");
            //find the label to jump to
            tempLabel = getLabelIndex(stmts,size,stmts[i]->inst->address,i);
            lastFlow->next = newFlow(i,tempLabel);
            lastFlow = lastFlow->next;
            lastFlow->next = newFlow(i,i+1);
            lastFlow = lastFlow->next;
            break;
        default: // normal flow
            if(DEBUG_PSEUDOFLOW)printf("is normalFlow\n");
            lastFlow->next = newFlow(i,i+1);
            lastFlow = lastFlow->next;
            break;
        }

    }

    return flows;
}

void printFlows(Flows* flows)
{
    while(flows!= NULL)
    {
        printf("\t(%d,%d)\n",flows->from,flows->to);
        flows = flows->next;
    }
    printf("\n");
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
    if(counter == 0)
    {
        printf("Error, the program is empty.\n");
        *size_ptr = 0;
        return NULL;

    }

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
    printf("\n");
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

void printLabelChain(LabelChain *lbs)
{
    while(lbs!=NULL)
    {
        // if(strlen(lbs->lb->name) == 0)
        // {
        //     printf("'%d', ",lbs->lb->num);
        // }
        // else
        if(strlen(lbs->lb->name) > 0)
        {
            printf("'%s', ",lbs->lb->name);
        }
        lbs = lbs->next;
    }
    printf("\n");
}

/*
Perform a reaching labels equation for the entry to a program point
*/
char RL_entry(int point, LabeledStatement** stmts, LabelChain **programPoints, Flows* flows)
{
    if(DEBUG_ANALYSIS)printf("\tRL_entry: ");
    int statementNumber = point/2;
    if(DEBUG_ANALYSIS)printInstruction(stmts[statementNumber]->inst);
    if(point == 0)
    {
        if(DEBUG_ANALYSIS)printf("\t\tEmptySet\n");
        //empty set
        if(programPoints[0] != NULL)
        {
            if(DEBUG_ANALYSIS)printf("\t\t\tChange\n");
            freeLableChain(programPoints[0]);
            return 1;
        }
        else
        {
            if(DEBUG_ANALYSIS)printf("\t\t\tNo Change\n");
            return 0;
        }
    }
    else if(point%2 == 0)//is even = entry points
    {
        //Union all flows into this point
        if(DEBUG_ANALYSIS)printf("\t\tUnion Flows\n");
        Flows* temp = flows;
        char change = 0;
        while(temp!= NULL)
        {
            if(temp->to == statementNumber && temp->from != -1)
            {
                if(DEBUG_ANALYSIS)printf("\t\t\tLooking at flow (%d,%d)\n",temp->from,temp->to);
                change += unionLableChain(programPoints[2*(temp->from)+1],programPoints,point);
            }
            temp = temp->next;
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
    if(DEBUG_ANALYSIS)printf("\tRL_exit: ");
    int statementNumber = point/2;
    if(DEBUG_ANALYSIS)printInstruction(stmts[statementNumber]->inst);
    char change = 0;
    char isRTS = 0;
    if(point%2 == 1)//is odd = exit points
    {
        //Take the programPoint -1 and kill if a RTS or
        if(stmts[statementNumber]->inst->type == 5)
        {
            if(DEBUG_ANALYSIS)printf("\t\t\tRTS = KILL\n");
            //dont copy the data over
            freeLableChain(programPoints[point]);
            programPoints[point] = NULL;
            isRTS = 1;
        }
        else
        {
            if(DEBUG_ANALYSIS)printf("\t\t\tUnion over previousData\n");
            //copy the data over
            change = unionLableChain(programPoints[point-1],programPoints,point);
        }

        //union with the generated lables
        if(programPoints[point] == NULL)
        {
            if(DEBUG_ANALYSIS)printf("\t\tUnion genRL from NULL\n");
            programPoints[point] = newLabelChain(stmts[statementNumber]->lbs[0]);
            LabelChain* end = programPoints[point];
            if(isRTS == 0)
            {
                change = 1;
            }
            for(int i = 1; i < stmts[statementNumber]->nLabels; i++)
            {
                end->next = newLabelChain(stmts[statementNumber]->lbs[i]);
                end = end->next;
            }
        }
        else
        {
            if(DEBUG_ANALYSIS)printf("\t\tUnion genRL\n");
            LabelChain* end = programPoints[point];
            while(end->next != NULL)
            {
                end = end->next;
            }
            for(int i = 0; i < stmts[statementNumber]->nLabels; i++)
            {
                if(inLableChain_cmp(programPoints[point],stmts[statementNumber]->lbs[i]) == 0)
                {
                    
                    if(DEBUG_ANALYSIS)
                    {
                        printf("\t\t\tgenRL=");
                        printLable(stmts[statementNumber]->lbs[i]);
                    }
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
Remove all empty labels from out programPoints array

*/
void removeIndexLabels(LabelChain **programPoints, int size)
{
    if(DEBUG_REMOVE_EMPTY_LABELS)printf("\tRemoving empty labels\n");
    LabelChain* root,*temp;
    for (int i = 0; i < size; i++)
    {
        if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\tIndex %d\n",i);
        root = programPoints[i];

        //remove all empty labels from the root
        while(root != NULL && root->lb->num >= 0)
        {
            if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\t\tRoot = empty\n");
            //remove temp
            temp = root;
            root = root->next;
            //free(temp);
        }
        if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\tRoot cleaned\n");
        if(root == NULL)
        {
            if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\t\tRoot NULL\n");
            //No non-empty labels in points
            programPoints[i] = NULL;
        }
        else
        {
            if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\tCleaning rest of list\n");
            programPoints[i] = root;
            root = root->next;
            while(root!=NULL)
            {
                if(root->lb->name>=0)
                {
                    if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\t\tfound empty\n");
                    //remove temp
                    temp = root;
                    root = root->next;
                    //free(temp);
                }
                else
                {
                    if(DEBUG_REMOVE_EMPTY_LABELS)printf("\t\t\tNext\n");
                    root = root->next;
                }
            }
        }
    }
}

/*
For each program point, what are all possible labels that can lead to that point?

This is a forward may analysis.
*/
LabelChain** ReachingLabelsAnalysis(LabeledStatement **stmts, int size)
{
    //For each program point, what are all possible labels that can lead to that point?
    Flows* flows = createPseudoFlows(stmts, size);
    
    if(DEBUG_ANALYSIS)
    {
        printf("flows created\n");
        printFlows(flows);
    }
    
    
    LabelChain **programPoints = (LabelChain**)(malloc(2 * size * sizeof(LabelChain*)));
    for (int i = 0; i < 2*size; i++)
    {
        programPoints[i] = NULL; // initalize to the empty set;
    }
    if(DEBUG_ANALYSIS)printf("Program points allocated\n");

    char change = 1;
    int maxRuns = 100;
    while(change == 1 && maxRuns > 0)
    {
        maxRuns--;
        if(DEBUG_ANALYSIS)printf("Loop\n");
        change = 0;
        //Perform chaotic iterations
        for (int i = 0; i < 2*size; i++)
        {
            if(DEBUG_ANALYSIS)printf("\tStatement %d\n",i);
            if(i%2 == 0)
            {
                //even point = entry;
                if(RL_entry(i,stmts,programPoints,flows))
                {
                    if(DEBUG_ANALYSIS)printf("\t\tRL_entry %d has Change\n",i);
                    change = 1;
                }
            }
            else
            {
                //even point = entry;
                if(RL_exit(i,stmts,programPoints,flows))
                {
                    if(DEBUG_ANALYSIS)printf("\t\tRL_exit %d has Change\n",i);
                    change = 1;
                }
            }
            
        }
        //change = 0;
    }
    if(DEBUG_ANALYSIS)printf("Converged at %d\nremoveing empty Labels:\n",maxRuns);

    //remove instruction Labels from set
    removeIndexLabels(programPoints,2*size);
    
    return programPoints;
}

void printReachingLabelsAnswer(LabeledStatement **stmts, LabelChain **programPoints, int sizeOfStatements)
{
    for(int i = 0; i < 2*sizeOfStatements; i++)
    {
        if(i%2 == 0)
        {
            printInstruction(stmts[i/2]->inst);
            printf("\tRL_entry(%d) = ",i);
            if(programPoints[i] == NULL)
            {
                printf("{}\n");
            }
            else
            {
                printLabelChain(programPoints[i]);
            }
        }
        else
        {
            
            printf("\tRL_exit(%d) = ",i);
            if(programPoints[i] == NULL)
            {
                printf("{}\n");
            }
            else
            {
                printLabelChain(programPoints[i]);
            }
        }
    }
}

/*
Return the set of labels that are called by a JSR instruction
*/
LabelChain* getSubroutineLabels(LabeledStatement **stmts, int size)
{
    if(DEBUG_RTS_INTERSECTION)printf("\tgeting subroutine labels\n");
    LabelChain* subroutines = NULL;
    LabelChain* temp = NULL;
    for(int i = 0; i < size; i++)
    {
        
        if(stmts[i]->inst->type == 4) //if JSR
        {
            if(DEBUG_RTS_INTERSECTION)printf("\t\tStatements %d is a JSR\n",i);
            if(subroutines == NULL)
            {
                if(DEBUG_RTS_INTERSECTION)printf("\t\t\tCurrent list is NULL\n");
                subroutines = newLabelChain(createLabel(stmts[i]->inst->address));
                temp = subroutines;
            }
            else//subroutines != NULL
            {
                if(DEBUG_RTS_INTERSECTION)printf("\t\t\tCurrent list not NULL\n");
                temp->next = newLabelChain(createLabel(stmts[i]->inst->address));
            }
        }
    }
    return subroutines;
}

void intersectLabelChain(LabelChain *source,LabelChain **programPoints, int pointToIntersect)
{
    if(DEBUG_RTS_INTERSECTION)printf("\t\t\tIntersecting labels.\n");
    if(source == NULL)
    {
        if(DEBUG_RTS_INTERSECTION)printf("\t\t\tSource is empty set.\n");
        //return empty set
        freeLableChain(programPoints[pointToIntersect]);
        programPoints[pointToIntersect] = NULL;
    }
    else if(programPoints[pointToIntersect] != NULL)
    {
        if(DEBUG_RTS_INTERSECTION)printf("\t\t\tNeither is empty.\n");
        LabelChain *root,*temp,*source_root;
        root = programPoints[pointToIntersect];
        temp = root;
        source_root = source;
        char exists;
        //intersect to find the true root
        if(DEBUG_RTS_INTERSECTION)printf("\t\t\tFinding true root.\n");
        while(root != NULL)
        {
            source = source_root;
            exists = 0;
            
            if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\tLooping over source.\n");
            while(source!=NULL)
            {
                if(cmpLabels(source->lb,root->lb))
                {
                    exists = 1;
                    source = NULL; //exit the loop
                    //find a commonality between the two linked lists.
                    //make that commonality the true root.
                    if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\tFound True root.\n");
                }
                else
                {
                    source = source->next;
                }
            }
            if(exists)
            {
                if(DEBUG_RTS_INTERSECTION)printf("\t\t\tCementing True root.\n");
                programPoints[pointToIntersect] = root;
                root = NULL;
            }
            else
            {
                if(DEBUG_RTS_INTERSECTION)printf("\t\t\tremoving root node.\n");
                temp = root;
                root = root->next;
                //free(temp);
                if(root == NULL)
                {
                    programPoints[pointToIntersect] = NULL;
                }
            }
        }
        //at this point programPoints[pointToIntersect] is either a good intersection to start at or its null
        if(programPoints[pointToIntersect] != NULL)
        {
            if(DEBUG_RTS_INTERSECTION)printf("\t\t\tintersecting rest of set.\n");
            source = source_root;
            root = programPoints[pointToIntersect];
            temp = root;
            while(root->next!=NULL)
            {
                if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\tLooping over source.\n");
                source = source_root;
                exists = 0;
                //printf("0\n");
                while(source!=NULL)
                {
                    //printf("1\n");
                    if(cmpLabels(source->lb,root->next->lb) == 1)
                    {
                        if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\t\t\tfound existance.\n");
                        //not an intersection, delete temp->next
                        exists = 1;
                        source = NULL; // end the loop
                    }
                    else
                    {
                        //printf("2\n");
                        source = source->next;
                    }
                    //printf("3\n");
                }
                //printf("4\n");
                if(exists == 0)
                {
                    if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\t\tno existance removing node.\n");
                    temp = root->next;
                    root->next = root->next->next;
                    //free(temp);
                }
                else
                {
                    
                    //printf("5\n");
                    root = root->next;
                }
                //printf("6\n");
            }
            //printf("7\n");
        }
        else if(DEBUG_RTS_INTERSECTION)printf("\t\t\t\tgiven point is already empty set.\n");
        //else is already an empty set.
    }
    else if(DEBUG_RTS_INTERSECTION)printf("\t\t\tdest is empty set.\n");
    //else (already is empty set.)
}

void printSubroutineCallsToReturnTo(LabeledStatement **stmts, LabelChain **programPoints, int sizeOfStatements)
{
    if(DEBUG_RTS_INTERSECTION)printf("Getting RTS return labels.\n");
    LabelChain* subroutines = getSubroutineLabels(stmts,sizeOfStatements);
    if(DEBUG_RTS_INTERSECTION)
    {
        printf("subroutine labels are:\n");
        printLabelChain(subroutines);
    }
    LabelChain **canReturnTo = (LabelChain **)(malloc(1 * sizeof(LabelChain *)));
    canReturnTo[0] = NULL;
    for (int i = 0; i < sizeOfStatements; i++)
    {
        if(stmts[i]->inst->type == 5)
        {
            printf("RTS instruction at line %d can return to:\n\t",i);
            copyLableChain(programPoints[2*i],canReturnTo,0);//copy over the labels
            if(DEBUG_RTS_INTERSECTION)printf("\tIntersecting.\n");
            intersectLabelChain(subroutines,canReturnTo,0);
            if(canReturnTo[0] == NULL)
            {
                printf("{}\n");
            }
            else
            {
                printLabelChain(canReturnTo[0]);
            }
        }
    }
}

Flows* getTrueFlows(LabeledStatement **stmts, int size)
{
    if(DEBUG_TRUE_FLOWS)printf("Getting true flows.\n");
    LabelChain** reachingLabelsAnswer = ReachingLabelsAnalysis(stmts,size);
    if(DEBUG_TRUE_FLOWS)printf("Reaching labels aquired.\n");
    LabelChain* subroutines = getSubroutineLabels(stmts,size);
    LabelChain **canReturnTo = (LabelChain **)(malloc(1 * sizeof(LabelChain *)));
    Flows* flows = createPseudoFlows(stmts, size);
    Flows* lastFlow = flows;
    while(lastFlow->next != NULL)
    {
        lastFlow = lastFlow->next;
    }
    if(DEBUG_TRUE_FLOWS)printf("basic flows generated.\n");

    LabelChain* currentRtsLabel = NULL;
    canReturnTo[0] = NULL;
    for (int i = 0; i < size; i++)
    {
        if(stmts[i]->inst->type == 5)
        {
            copyLableChain(reachingLabelsAnswer[2*i],canReturnTo,0);//copy over the labels
            if(DEBUG_TRUE_FLOWS)printf("\tIntersecting.\n");
            intersectLabelChain(subroutines,canReturnTo,0);
            currentRtsLabel = canReturnTo[0];
            while(currentRtsLabel != NULL)
            {
                //add the current label to the flows
                //RTS at line `i` can return to all JRS instances of `Label`
                
                //Iterate over the program to find all instaces of JSR with the label
                for (int j = 0; j < size; j++)
                {
                    if(stmts[j]->inst->type == 4 && strcmp(stmts[j]->inst->address,currentRtsLabel->lb->name) == 0) //if JSR and address == label
                    {
                        lastFlow->next = newFlow(i,j);
                        lastFlow = lastFlow->next;
                    }
                }
                currentRtsLabel = currentRtsLabel->next;

            }
        }
    }
    if(DEBUG_TRUE_FLOWS)printf("True Flows created.\n");
    return flows;

}

char SC_entry(int point, LabeledStatement** stmts, StackCallRatio *programPoints, Flows* flows)
{
    if(point == 0)
    {
        programPoints[point].pops = 0;
        programPoints[point].pushes = 0; 
        if(programPoints[point].difference != 0)
        {
            return 1;
        }
        else
        {
            return 0;
        }
    }
    char change = 0;
    while(flows != NULL)
    {
        if(flows->to == point/2)
        {
            programPoints[point].pops += programPoints[2*flows->from+1].pops;
            programPoints[point].pushes += programPoints[2*flows->from+1].pushes;
            int delta = programPoints[point].pushes - programPoints[point].pops;
            if(DEBUG_STACK_ANALYSIS)printf("\t\t\tAdding flow %d to %d to ratio (%d, %d) = %d(%d).\n",flows->from, flows->to, programPoints[point].pushes,programPoints[point].pops,programPoints[point].difference,delta);
            if(delta != programPoints[point].difference)
            {
                change = 1;
                programPoints[point].difference = delta;
            }

        }
        flows = flows->next;
    }
}

char SC_exit(int point, LabeledStatement** stmts, StackCallRatio *programPoints, Flows* flows)
{
    char change = 0;
    //copy from entry
    programPoints[point].pushes = programPoints[point-1].pushes;
    programPoints[point].pops = programPoints[point-1].pops;
    int delta = programPoints[point].pushes - programPoints[point].pops;
    if(delta != programPoints[point].difference)
    {
        change = 1;
        programPoints[point].difference = delta;
    }  

    if(stmts[point/2]->inst->type == 2) // push
    {
        programPoints[point].pushes += 1;
    }
    else if(stmts[point/2]->inst->type == 3) //pop
    {
        programPoints[point].pops += 1;
    }

    return change;
                


}

void freeStackCallHolder(StackCallHolder* source)
{
    //free the chain without freeing the asscsiated instructions.
    if(source == NULL)
    {
        return;
    }
    else
    {
        StackCallHolder* temp;
        while(source != NULL)
        {
            temp = source;
            source = source->next;
            free(temp);
        }
    }
}

StackCallHolder* copyStackCallHolder(StackCallHolder* source)
{
    if(DEBUG_COPY_HOLDER)printf("Copying stack call holder.\n");
    if(source == NULL)
    {
        if(DEBUG_COPY_HOLDER)printf("Source is NULL.\n");
        return NULL;
    }
    if(source->inst == NULL && source->next == NULL)
    {
        if(DEBUG_COPY_HOLDER)printf("Source is empty and has no next.\n");
        return NULL;
    }
    else
    {
        if(source->inst == NULL)
        {
            if(DEBUG_COPY_HOLDER)printf("Source is empty.\n");
            source = source->next;
        }
        if(DEBUG_COPY_HOLDER)printf("Copying first node.\n");
        StackCallHolder *temp = newHolder(NULL,-1,0,NULL);
        temp->inst= source->inst;
        temp->id = source->id;
        temp->isLooped = source->isLooped;
        temp->next = NULL;
        StackCallHolder *end = temp;
        source = source->next;
        while(source != NULL)
        {
            if(DEBUG_COPY_HOLDER)
            {
                printf("\tNext Node.");
                //printStackCallHolderChain(temp);
                printf("\n");
            }
            end->next = newHolder(source->inst,source->id,source->isLooped,NULL);
            end = end->next;
            source = source->next;
        }
        if(DEBUG_COPY_HOLDER)printf("Copy Complete.\n");
        return temp;
    }
}

char compareStackCallHolder(StackCallHolder *p1, StackCallHolder *p2)
{  
    
    if(DEBUG_STACK_ANALYSIS)printf("Comparing holders: p1:%x,p2:%x.\n",p1,p2); 
    if(p1 == NULL && p2 == NULL)
    {

        if(DEBUG_STACK_ANALYSIS)printf("Comparing NULLs.\n"); 
        return 1;
    }
    else if(p1 == NULL || p2 == NULL)
    {
        if(DEBUG_STACK_ANALYSIS)printf("One holder is NULL.\n"); 
        return 0;
    }
    else if(p1->inst != NULL && p2->inst != NULL)
    {
        if(DEBUG_STACK_ANALYSIS)printf("Neither holder is empty.\n"); 
        //char id = (p1->id == p2->id);
        //char type = (p1->inst->type == p2->inst->type);
        //char format = (p1->inst->format == p2->inst->format);
        //char XY = (p1->inst->X_or_Y == p2->inst->X_or_Y);
        //char value = (p1->inst->value == p2->inst->value);
        if((p1->id == p2->id) 
        && (p1->inst->type == p2->inst->type)
        && (p1->inst->format == p2->inst->format)
        && (p1->inst->X_or_Y == p2->inst->X_or_Y)
        && (p1->inst->value == p2->inst->value))
        {
            if(DEBUG_STACK_ANALYSIS)printf("tags match.\n"); 
            if(strcmp(p1->inst->name,p2->inst->name) == 0)
            {
                if(DEBUG_STACK_ANALYSIS)printf("Name match.\n"); 
                return 1;
            }
        }
    }
    if(DEBUG_STACK_ANALYSIS)printf("No match.\n"); 
    return 0;
    
}


/*
Intersect the two stack call holder chains so that dest contains only elements that exist in source

Return 1 if changes have been made
return 0 if dest is a subset of source.
*/
char intersectStackCallHolder(StackCallHolder *source, StackCallHolder **dest)
{
    //make basic checks on source and dest
    if(source == NULL)
    {
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\tempty source.\n");
        if(*dest == NULL)
        {
            if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\tEmpty dest.\n");
            //Source and dest are both empty
            return 0;
        }
        else
        {
            if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\tnon-empty dest.\n");
            //dest must become empty.
            freeStackCallHolder(*dest);
            *dest = NULL;
            return 1;
        }
    }
    else if(*dest == NULL)
    {
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\tempty dest.\n");
        //dest is empty thus intersection is empty.
        return 0;
    }
    else
    {
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\treal intersection.\n");
        char hasChange = 0;
        //dest and source are not empty
        StackCallHolder *currentNode,*sourceRoot;
        currentNode = *dest;
        char foundMatch;
        //Loop over dest for each item in source.
        while(currentNode->next != NULL)
        {
        
            source = sourceRoot;
            

            //if for all nodes in source there is no match to temp, then remove that node from temp.
            foundMatch = 0;
            if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\tChecking node.\n");
            while(source != NULL && foundMatch == 0)
            {
                if(compareStackCallHolder(source,currentNode))
                {
                    foundMatch = 1;
                }
                else
                {
                    source = source->next;
                }
            }
            if(foundMatch == 0)
            {
                if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\t\t\tNo match found, removing node.\n");
                //if no match is found then remove the at currentNode->next.
                StackCallHolder* temp = currentNode->next->next;//this may be null
                free(currentNode->next);
                currentNode->next = temp;
                hasChange = 1;
            }
            currentNode = currentNode->next;
        }
        return hasChange;
    }
}

char compareStackCallHolderSet(StackCallHolder *l1, StackCallHolder *l2)
{
    StackCallHolder *currentNode = l1;
    char foundMatch;
    while(l2!=NULL)
    {   
        currentNode = l1;
        foundMatch = 0;
        while(currentNode != NULL && foundMatch == 0)
        {
            if(compareStackCallHolder(l2,currentNode))
            {
                foundMatch = 1;
            }
            else
            {
                currentNode = currentNode->next;
            }
        }
        if(foundMatch == 0)
        {
            return 0;
        }
        l2=l2->next;
    }
    return 1;
}

char pushCallMust_entry(int point, LabeledStatement** stmts, StackCallHolder *programPoints, Flows* flows)
{
    if(point == 0)
    {
        programPoints[0].inst = NULL;
        programPoints[0].id = -1;
        programPoints[0].isLooped = 0;
        programPoints[0].next = NULL;
        return 0;
    }
    else if(point %2 == 0)//is even
    {
        if(DEBUG_STACK_ANALYSIS)printf("\t\tpushCall_Entry.\n");
        StackCallHolder *possibleIncoming = NULL;
        char hasData = 0;
        char hasChange = 0;
        //intersect all incoming flows
        while(flows != NULL)
        {
            if(flows->to == point/2)
            {
                if(DEBUG_STACK_ANALYSIS)printf("\t\t\tChecking Flow (%d,%d).\n",flows->from,flows->to);
                if(hasData == 0)
                {
                    if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\tNew root.\n");
                    //make this our new posible incoming flow
                    possibleIncoming = copyStackCallHolder(programPoints[2*(flows->from)+1].next);
                    hasData = 1;
                }
                else
                {
                    //intersect possible incoming with the current point
                    if(possibleIncoming != NULL)//not empty intersection.
                    {
                        if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\tNon Empty Intersection.\n");
                        //intersect possible incoming with the current program points
                        intersectStackCallHolder(programPoints[2*(flows->from)+1].next, &possibleIncoming);
                    }
                    else if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\tempty intersection.\n");
                }

            }
            flows = flows->next;
        }
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\t\tChecking for change.\n");
        //compare the current program point to possibleIncoming;
        if(possibleIncoming == NULL && programPoints[point].next==NULL)
        {
            //no change if both empty
            return 0;
        }
        else if(possibleIncoming == NULL)
        {
            //Intersection is null but current is not.
            freeStackCallHolder(programPoints[point].next);
            programPoints[point].next = NULL;
            return 1;
        }
        else if(programPoints[point].next==NULL)
        {
            //program points was null but now has data.
            programPoints[point].next = possibleIncoming;
            return 1;
        }
        else
        {
            //check all nodes;
            if(compareStackCallHolderSet(programPoints[point].next,possibleIncoming))
            {
                //nodes match do nothing.
                return 0;
            }
            else
            {
                //difference exists
                freeStackCallHolder(programPoints[point].next);
                programPoints[point].next = possibleIncoming;
                return 1;
            }
        }
    }

    return 0;
}

char pushCallMust_exit(int point, LabeledStatement** stmts, StackCallHolder *programPoints, Flows* flows,char type)
{
    if(point%2 == 1)//is odd = exit
    {
        if(DEBUG_STACK_ANALYSIS)printf("\t\tpushCall_exit\n");
        //take the current entry(point-1) and copy the data.
        StackCallHolder *possibleIncoming = copyStackCallHolder(programPoints[point-1].next);
        
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\tGenerating new Item\n");

        StackCallHolder *generatedItem = NULL;
        if(stmts[point/2]->inst->type == type)
        {
            generatedItem = newHolder(stmts[point/2]->inst,point,0,NULL);
            StackCallHolder *temp = possibleIncoming;
            char generatedItemExists = 0;
            if(DEBUG_STACK_ANALYSIS)printf("\t\t\tChecking Generated Item\n");
            while(temp != NULL && generatedItem == 0)
            {
                if(compareStackCallHolder(generatedItem,temp))
                {
                    generatedItemExists = 1;
                }
                else
                {
                    temp = temp->next;
                }
            }
            if(generatedItemExists)
            {
                //the generated item exists in the possible incomimg,
                //Tell make that item loop.
                if(temp->isLooped != 1)
                {
                    temp->isLooped = 1;
                    
                }
                
            }
            else
        {
            //add generated item to call.
            if(possibleIncoming == NULL)
            {
                possibleIncoming = generatedItem;
            }
            else
            {
                generatedItem->next = possibleIncoming->next;
                possibleIncoming->next = generatedItem;
            }
        }
        
        }
        
        if(DEBUG_STACK_ANALYSIS)printf("\t\t\tComparing output to current.\n");
        //compare the current program point to possibleIncoming;
        if(possibleIncoming == NULL && programPoints[point].next==NULL)
        {
            //no change if both empty
            return 0;
        }
        else if(possibleIncoming == NULL)
        {
            //Intersection is null but current is not.
            freeStackCallHolder(programPoints[point].next);
            programPoints[point].next = NULL;
            return 1;
        }
        else if(programPoints[point].next==NULL)
        {
            //program points was null but now has data.
            programPoints[point].next = possibleIncoming;
            return 1;
        }
        else
        {
            //check all nodes;
            if(compareStackCallHolderSet(programPoints[point].next,possibleIncoming))
            {
                //nodes match, do nothing.
                return 0;
            }
            else
            {
                //difference exists
                freeStackCallHolder(programPoints[point].next);
                programPoints[point].next = possibleIncoming;
                return 1;
            }
        }
    }
    return 0;
}

void printStackCallHolderChain(StackCallHolder *source)
{
    if(source == NULL)
    {
        printf("{}.\n");
    }
    else
    {
        while(source != NULL)
        {
            printInstruction(source->inst);
            printf(", ");

            source = source->next;
        }
    }
}

/*
Get the set of all calls in the program of the given type
*/
StackCallHolder* getAllTypeCalls(LabeledStatement **stmts, int size,char type)
{
    StackCallHolder *root,*currentNode;
    root = NULL;
    currentNode = NULL;
    for (int i = 0; i < size; i++)
    {
        if(stmts[i]->inst->type == type)
        {
            //matching type
            if(root == NULL)
            {
                //create new root
                root = newHolder(stmts[i]->inst,i,0,NULL);
                currentNode = root;
            }
            else
            {
                currentNode->next = newHolder(stmts[i]->inst,i,0,NULL);
            }
        }
    }
    return root;

}

/*
Given a program and it's flows, for each program point, what are the labels where a push call has been made.

We will test a may and must analysis for this.
This will return a list of all the push instructions that must have been run to reach this point.
The idea being that we should see a similarity comparing the pull calls that must have been made as well.
*/
StackCallHolder* pushCallAnalysis(LabeledStatement **stmts, int size, Flows* flows)
{
    //Initalize program points to universal set(all push calls)
    StackCallHolder *programPoints = (StackCallHolder*)(malloc(2 * size * sizeof(StackCallHolder)));
    StackCallHolder *universalSet = getAllTypeCalls(stmts, size,2);//2=push calls
    for (int i = 0; i < size; i++)
    {
        programPoints[i].inst = NULL;
        programPoints[i].id = -1;
        programPoints[i].isLooped = 0;
        programPoints[i].next = copyStackCallHolder(universalSet);

    }
    
    Flows* currentFlow = NULL;
    int delta;

    char change = 1;
    int maxRuns = 100;
    while(change == 1 && maxRuns > 0)
    {
        maxRuns--;
        change = 0;
        if(DEBUG_STACK_ANALYSIS) printf("Chaotic Iterations: %d.\n",maxRuns);
        for (int i = 0; i < 2*size; i++)
        {
            if(DEBUG_STACK_ANALYSIS)printf("\tStatement %d\n",i);
            if(i%2 == 0)
            {
                //even point = entry;
                if(pushCallMust_entry(i,stmts,programPoints,flows))
                {
                    if(DEBUG_STACK_ANALYSIS)printf("\t\tPushCall_entry %d has Change\n",i);
                    change = 1;
                }
                
            }
            else
            {
                //odd point = exit;
                if(pushCallMust_exit(i,stmts,programPoints,flows,2))
                {
                    if(DEBUG_STACK_ANALYSIS)printf("\t\tpushCall_exit %d has Change\n",i);
                    change = 1;
                }
                
            }
            
        }

    }
    //Print
    if(DEBUG_STACK_ANALYSIS)
    {
        for (int i = 0; i < size; i++)
        {
            printf("Instruction '%s' has:\n\tEntry:",stmts[i]->inst->name);
            printStackCallHolderChain(programPoints[2*i].next);
            printf("\n\tExit:");
            printStackCallHolderChain(programPoints[2*i + 1].next);
            printf("\n");
        }
    }
    return programPoints;


}

void pullCallAnalysis(LabeledStatement **stmts, int size, Flows* flows)
{
    //Initalize program points to empty ratio. No push calls, no Pop calls
    StackCallHolder *programPoints = (StackCallHolder*)(malloc(2 * size * sizeof(StackCallHolder)));
    for (int i = 0; i < size; i++)
    {
        programPoints[i].inst = NULL;
        programPoints[i].id = -1;
        programPoints[i].isLooped = 0;
        programPoints[i].next = NULL;

    }
    
    Flows* currentFlow = NULL;
    int delta;

    char change = 1;
    int maxRuns = 5;
    while(change == 1 && maxRuns > 0)
    {
        maxRuns--;
        change = 0;
        if(DEBUG_STACK_ANALYSIS) printf("Chaotic Iterations: %d.\n",maxRuns);
        for (int i = 0; i < 2*size; i++)
        {
            if(DEBUG_STACK_ANALYSIS)printf("\tStatement %d\n",i);
            if(i%2 == 0)
            {
                //even point = entry;
                if(pushCallMust_entry(i,stmts,programPoints,flows))
                {
                    if(DEBUG_STACK_ANALYSIS)printf("\t\tPushCall_entry %d has Change\n",i);
                    change = 1;
                }
                
            }
            else
            {
                //odd point = exit;
                if(pushCallMust_exit(i,stmts,programPoints,flows,3))
                {
                    if(DEBUG_STACK_ANALYSIS)printf("\t\tpushCall_exit %d has Change\n",i);
                    change = 1;
                }
                
            }
            
        }

    }
    //Print

    for (int i = 0; i < size; i++)
    {
        printf("Instruction '%s' has:\n\tEntry:",stmts[i]->inst->name);
        printStackCallHolderChain(programPoints[2*i].next);
        printf("\n\tExit:");
        printStackCallHolderChain(programPoints[2*i + 1].next);
        printf("\n");
    }


}

/*
Returrns the number of non-null instructions in the stack call holder
*/
int lenStackCallHolder(StackCallHolder *array)
{
    int counter = 0;
    while(array != NULL)
    {
        if(array->inst != NULL)
        {
            counter++;
        }
        array = array->next;
    }
    return counter;
}

/*
Main analysis question
Takes a statement chain and uses reaching labels analysis to find the flows of the program.
Uses the program flows to generate the stack call pushes.
*/
void stackCallAnalysis(LabeledStatement **stmts, int size)
{
    //Use reaching labels analysis to get the true flows of the program.
    Flows* flows = getTrueFlows(stmts,size);

    if(DEBUG_STACK_ANALYSIS)
    {
        printf("true flows created\n");
        printFlows(flows);
    }
    //printf("\nRunning push call analysis.\n");
    StackCallHolder* pushCalls = pushCallAnalysis(stmts,size,flows);


    for (int i = 0; i < size; i++)
    {
        if(stmts[i]->inst->type == 3)//is pull call
        {
            if(lenStackCallHolder(pushCalls[2*i].next) + lenStackCallHolder(pushCalls[2*i+1].next) == 0)
            {
                printf("Waring, ");
                printInstruction(stmts[i]->inst);
                printf(" may be an out of bounds pull call.\n");
            }
        }
    }

    //printf("\nRunning pull call analysis.\n");
    //pullCallAnalysis(stmts,size,flows);

}





#endif
