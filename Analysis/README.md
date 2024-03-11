# COP 5021 Analysis
 
Static analysis for the NES 6502 assembly language.
This tool will scan the file and perform a flow analysis of stack instrutions to detect where the stack may be pushed or popped un-uniformly.
We ask the question:
    "For each program point, what are the possible ratios of stack pushes to stack pops?"

We define a stack push as any instruction that pushes data to the stack and increments the stack pointer. 
These instructions are limited to “Push accumulator to stack”(PHA), “Push processor status to stack”(PHP), “Jump to subroutine”(JSR), and “Break for interrupt”(BRK).

We define a stack pull as any instruction that pulls data from the stack and decrements the stack pointer. 
These instructions are limited to “Pull accumulator from stack”(PLA), “Pull processor status from stack”(PLP), “return from subroutine”(RTS), and “Return from interrupt”(RTI).

Our analysis works over the "STARTUP" segment of the parsed code.
The first step is the generations of the flows for each statement.

The flows of the statements are built by first enumerating over each label.(An error occurs if named labels are defined more than once.)
The Instructions with a label above them are given that label. 



Built using Flex/Bison in C with a WSL enviroment.
main parser file can be compiled via the command:

`sh comp.sh`


File can be input with the piping opertor(<).

