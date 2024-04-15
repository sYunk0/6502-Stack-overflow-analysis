;This file will include only a set of pull instructions but only 1 push.
;We expect that a warning will arise for the first half of the file.



.segment "HEADER"
.segment "ZEROPAGE"
.segment "STARTUP"
START:
    PLA;1
    PLA;2
    PLA;3
    PLA;4
    PHA; 
    PLA;5
    PLA;6
    PLA;7
    JMP START;
