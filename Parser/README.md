# COP 5021 Parser Unparser
 
Parser and Unparser for the NES 6502 assembly language.


Built using Flex/Bison in C with a WSL enviroment.
main parser file can be compiled via the command:

`sh comp.sh`


File can be run with the piping opertor.

Two example files included:


`test.asm`, `crane.asm`, and `basic.txt`.


Files can be parsed via the console command:

`./output < test.asm`,  `./output < crane.asm`, or `./output < basic.txt`


Output of each file is given in the coresponding `.out` file.