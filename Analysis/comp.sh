flex rules.l
bison -d rules.y
gcc lex.yy.c rules.tab.c parseTree.h -o output -ll