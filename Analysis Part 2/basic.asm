;The main file is built with segments
; it is required to have the following 3 segments: HEADER, ZEROPAGE, and STARTUP



.segment "HEADER"
;This is the start of the file, Offset 0x00 when compiled
.byte "header" ; a byte is a reservation of that value to the location where the keyword lies
.byte $1a   ; a byte can reserve ascii text or a numeric value


.segment "ZEROPAGE"
; this is the zeropage address section.
; the zero page is a location where variables can be accessed an extra clock cycle early.
; convention dictates that this is where program variables are assigned.
constant_value := 1 ;constants are defined as such


variable1: .res 2 ; The format is <lable>: .res <number of bytes to reserve>
variable2: .res 1; This will reserve that many bytes in the zeropage section of RAM.


.segment "STARTUP"
;This is the code section
;This segment will have its own offset in the binarys.

    LDA #3 ;comment behind an instruction
    STA 3 
START:  ;comment behind a lable
;Only specific commands can be used.

    LDX #$ff
    STX %00001100
    PHA
    LDA #constant_value
    PLA 
    JSR SUBROUTINE_1
    JMP START;



SUBROUTINE_1:
    LDA #1  ;load A with the value of 1
    PHA     ;Push A to the stack
    SBC #4  ; subract 4 from A with carry

    BCC BRANCH_1    ;Branch if the carry flag is 0(no overflow)
    PLA ;Pull A from stack
    JSR LOOP1
    RTS ;Return from subroutine.

BRANCH_1:
    
    PLA;pull A from stack
    TAX ;transfer A to X
    INX ;Increment X
    RTS ;Return from subroutine.


LOOP1:
    LDX #10
:
    DEX ;decrement X
    BNE :-;Branch if not empty to the empty label above.
    RTS
