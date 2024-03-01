flex rules.l
bison -d rules.y
gcc lex.yy.c rules.tab.c -o output -ll