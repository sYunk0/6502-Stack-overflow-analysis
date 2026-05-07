flex rules.l
bison -d rules.y
gcc lex.yy.c rules.tab.c parseTree.h analysis.h -o output -ll

./output < allWarnings.asm > allWarnings.out
./output < badSyntax.asm > badSyntax.out
./output < Crane.asm > Crane.out
./output < emptyFile.txt > emptyFile.out
./output < test.asm > test.out