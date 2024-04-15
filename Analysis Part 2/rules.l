%{
#include <stdio.h>
#include <stdlib.h>
#include "rules.tab.h"

void readLine();
void assignInstruction();
void assignHexVal();
void assignBinVal();
%}

%option yylineno
instruction     "ADC"|"AND"|"ASL"|"BCC"|"BCS"|"BEQ"|"BIT"|"BMI"|"BNE"|"BPL"|"BRK"|"BVC"|"BVS"|"CLC"|"CLD"|"CLI"|"CLV"|"CMP"|"CPX"|"CPY"|"DEC"|"DEX"|"DEY"|"EOR"|"INC"|"INX"|"INY"|"JMP"|"JSR"|"LDA"|"LDX"|"LDY"|"LSR"|"NOP"|"ORA"|"PHA"|"PHP"|"PLA"|"PLP"|"ROL"|"ROR"|"RTI"|"RTS"|"SBC"|"SEC"|"SED"|"SEI"|"STA"|"STX"|"STY"|"TAX"|"TAY"|"TSX"|"TXA"|"TXS"|"TYA"
text            [a-zA-Z_]+[a-zA-Z0-9_]*
hexVal          [$][0-9a-fA-F]+
binVal          [%][01]+
decVal          [0-9]+
newline         [\n|"\r\n"|"\n\r"]

%%

";".*{newline}      {yylval.number = yylineno; return NEWLINE;}
{instruction}       {assignInstruction(); return INSTRUCTION;}
{hexVal}            {assignHexVal(); return NUMBER;}
{binVal}            {assignBinVal(); return NUMBER;}
{decVal}            {int temp = atoi(yytext); yylval.number = temp; return NUMBER;}
"X"                 {return X;}
"Y"                 {return Y;}
{text}              {sscanf(yytext, "%s",  yylval.name); return VARIABLE;}
["]{text}["]        {sscanf(yytext, "%s",  yylval.name); return STRING;}
#                   {return LITERAL;}
":+"|":-"           {sscanf(yytext, "%s",  yylval.name);return EMPTY_LABLE;}
:                   {return LABLE;}
,                   {return COMMA;}
":="                {return ASSIGN;}
".segment"          {return SEGMENT;}
".byte"             {return BYTE;}
".res"              {return RESERVE;}
"+"                 {return PLUS;}
"-"                 {return MINUS;}

{newline}+          {yylval.number = yylineno; return NEWLINE;}
%%

yywrap() {return -1;}
void readLine()
{
    //printf("'");
    char var[50];
    sscanf(yytext, "%s", var);
    //printf("%s'\n",var);
}

void assignInstruction()
{
    //char var[4];
    sscanf(yytext, "%s",  yylval.instruction);
    //printf("%s'\n",var);
    //yylval.instruction = var;
}

void assignHexVal()
{
    char var[6];
    sscanf(yytext, "%s", var);
    int val = 0;
    for (int i = 1; i <= 4; i++)
    {
        char hexNum = var[i];
        if(hexNum >= '0' && hexNum <= '9')
        {
            val = (val << 4) + (int)(hexNum - '0');
        }
        else if(hexNum >= 'a' && hexNum <= 'f')
        {
            val = (val << 4) + ((int)(hexNum - 'a') + 10);
        }
        else if(hexNum >= 'A' && hexNum <= 'F')
        {
            val = (val << 4) + ((int)(hexNum - 'A') + 10);
        }
        else
        {
            break;
        }
    }
    yylval.number = val;
}

void assignBinVal()
{
    char var[18];//%(up to 16 1's or 0's) null 0;
    sscanf(yytext, "%s", var);
    int val = 0;
    for (int i = 1; i <= 16; i++)
    {
        char hexNum = var[i];
        if(hexNum == '0')
        {
            val = (val << 1) + 0;
        }
        else if(hexNum == '1')
        {
            val = (val << 1) + 1;
        }
        else
        {
            break;
        }
    }
    yylval.number = val;
}

