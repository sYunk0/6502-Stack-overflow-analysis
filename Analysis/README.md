# COP 5021 Analysis
 
Static analysis for the NES 6502 assembly language.
This tool will scan the file and perform a flow analysis of stack instrutions to detect where the stack may be pushed or popped un-uniformly.
We ask the question:
    "For each program point, what are the possible user defined labels that can lead to this point?"

The code builds an AST of the instructions and paired labels.
We compute the Reaching Labels Analysis and print it to console or to files denoted with the `.out` extension.

Once the Reaching Labels Analysis is output, we compute the labels that can be returned to by a RTS instruction.
We do this by finding all the JSR calls and their associated labels, this is our subroutine labels set.
We extract our Reaching Labels analysis for the entry to all RTS instructions and print the intersection of this with our subroutine labels.
The effect is to get a set of RTS instructions and the JSR labels than can the given RTS instruction can return to.


# Running the code.
Built using Flex/Bison in C with a WSL enviroment.
main parser file can be compiled via the command:

`sh comp.sh`

File can be input with the piping opertor(<).


# Example files
Three example files have been given along with their outputs after running through the program:
- `basic.txt` with output file `basic.out`
- `test.asm` with output file `test.out`
- `crane.asm` with output file `crane.out`