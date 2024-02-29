.segment "HEADER"
;look for the header details
.byte "NES"
.byte $1a
.byte $02 ;Size of PRG ROM in 16 KB units
.byte $01 ;Size of CHR ROM in 8 KB units (value 0 means the board uses CHR RAM)
.byte %00000000 ;Flags 6 – Mapper, mirroring, battery, trainer
.byte $00 ;Flags 7 – Mapper, VS/Playchoice, NES 2.0
.byte $00 ;Flags 8 – PRG-RAM size (rarely used extension)
.byte $00 ;Flags 9 – TV system (rarely used extension)
.byte $00 ;Flags 10 – TV system, PRG-RAM presence (unofficial, rarely used extension)
.byte $00,$00,$00,$00,$00; Unused padding (should be filled with zero, but some rippers put their name across bytes 7-15)

PPUCTRL :=  $2000 ;VPHB SINN; 	NMI enable (V), PPU master/slave (P), sprite height (H), background tile select (B), sprite tile select (S), increment mode (I), nametable select (NN)
PPUMASK :=  $2001 ;BGRs bMmG;	  color emphasis (BGR), sprite enable (s), background enable (b), sprite left column enable (M), background left column enable (m), greyscale (G)
PPUSTATUS :=$2002 ;VSO- ----;	  vblank (V), sprite 0 hit (S), sprite overflow (O); read resets write pair for $2005/$2006
OAMADDR :=  $2003 ;aaaa aaaa;	  OAM read/write address
OAMDATA :=  $2004 ;dddd dddd;	  OAM data read/write
PPUSCROLL :=$2005 ;xxxx xxxx;	  fine scroll position (two writes: X scroll, Y scroll)
PPUADDR :=  $2006 ;aaaa aaaa;	  PPU read/write address (two writes: most significant byte, least significant byte)
PPUDATA :=  $2007 ;dddd dddd;	  PPU data read/write
OAMDMA :=   $4014 ;aaaa aaaa;	  OAM DMA high address
JOY1 := $4016; 7-Right; 6-Left; 5-Down; 4-Up; 3-Start; 2-Select; 1-B; 0-A; To read the controller data, A 1/0 write sequence is required beofre reading


.segment "ZEROPAGE"
world: .res 2 ; 2 bytes
controller_1_input: .res 1; 1 byte for to store the input of controller 1
in_main_loop: .res 1; 1 byte to store every 256 frames passed
player_1_y .res 1; 1byte to store the players current Y location, outside of the splrite data
player_1_x .res 1; 1byte to store the players current X location, outside of the splrite data

.segment "STARTUP"
RESET:
    SEI ; disables all interupts
    CLD ; disable decimal mode

    ;dissable sound irq
    LDX #$40
    STX $4017 ; sound frame counter

    ; init the stack register
    LDX #$FF
    TXS

    INX

    ;zero out ppu register
    STX PPUCTRL
    STX PPUMASK

    STX $4010

;Wait for PPU to enter Vblank
:
    BIT PPUSTATUS ; get bit number 7 from adress 2002
    BPL :- ; branch back to previous empty lable

    TXA 

CLEAR_MEM:
;clear out the RAM that is allocated to the CPU at address $0000 - $07FF (2KB)
;Loop over range X = $00 to x = $FF
    STA $0000, X ; $0000 => $00FF
    STA $0100, X
    STA $0300, X
    STA $0400, X
    STA $0500, X
    STA $0600, X
    STA $0700, X ; $0F00 => $0FFF

    ;This second part is to load the sprite data $0200 => $02FF with FF and not 00
    ;The sprite data is stored in RAM at $0200 - $02FF. (256 bytes)
    ; The PPU will dynamically access these addresses to retrieve the any new sprites at V_blank
    ; #$FF is a filler of all 1's in memory, this indicates the empty spirte.
    LDA #$FF
    STA $0200, X ; $0200 => $02FF
    LDA #$00

    INX
    BNE CLEAR_MEM

;Wait for PPU to enter Vblank
;While the PPU status bit is not set, (not negative) jump to this unnamed lable
:
    BIT PPUSTATUS ; get bit number 7 from adress 2002
    BPL :- ; branch back to previous empty lable

;Update sprite data
;Loading the value 2 to the OAM DMA will begin the process of copying the sprite data to the PPU
;We do this right after clearing our sprite data to ensure the PPU data is also empty
    LDA #$02 ;The high byte of our sprite data
    STA OAMDMA ;When writing here the PPU will begin the transfer of data
    NOP

;Now we can access the PPU for storing the Palette data.
;The address $3F00 in the PPU is wher this information should be stored but we cannot access the PPU memory directly.
;We will send to values to the PPU address register for the high and low byte of the address we want to access.
    ;Write to 3f00
    LDA #$3f
    STA PPUADDR
    LDA #$00
    STA PPUADDR
; Once the two numbers have been written to, we can start sending the palette Data to the PPU memory

; We start by 0'ing out the x register for incrementing.
;Then while we are under 0x20(32) bytes which is the size of our palette, we add the Palette data(offset by x) to the PPU data register.
; The PPU is smart enough to know that all the data should not be written to the same $3F00 register that we initalized above
; Each time we write to the PPU data register, it automaically increments on its own to the next space in memory
; This means that after our first write to $3F00, the PPU increments to $3F01, then our next write goes there.
; This increment happens at each write to the PPU data register.
    LDX #$00
LoadPaletes:
    LDA PaletteData, X
    STA PPUDATA
    INX
    CPX #$20
    BNE LoadPaletes

;The loading of the sprites is similar to the Palette but we are only loading to our sprite memory in RAM($0200-$02FF).
; We 0 out X and loop while x != 20, incrementing x at each run.
; The sprite data for mario, offset by X, is then leaded into RAM at address $0200, offset by X.
    LDX #$00
LoadSprites:
    LDA SpriteData_Mario, X
    STA $0200,X
    INX
    CPX #$20
    BNE LoadSprites




;Now that this has finished. We are done with the inital set up and we can enable interupts again.
; Enable interupts
    CLI

    LDA #%10010000 ;enable NMI and change backgroud to use second CHR set of tiles ($1000)
    STA PPUCTRL
    ;Enable sprites and bacgroud for left-most 8 pixels
    ; enable sprites and background
    LDA #%00011110
    STA PPUMASK




WAIT_FOR_V_BLANK:
    ;Each time main loop flag is 0, move the sprite in the direction of the control
    LDA in_main_loop
    CMP #$00 ;Check if main loop flag is zero
    BNE WAIT_FOR_V_BLANK ;If zero then vblank has been run, so if zero then continue. i.e if not zero then main loop has run so stay in INF loop

MAIN_GAME_LOOP:
    LDA #%00000001
    ORA in_main_loop
    STA in_main_loop ;The main game loop will set the main loop flag so that the main loop flag is always >0 durring game logic
    ; The 
    
    JSR REFRESH_CONTROLLER_INPUT
    LDA controller_1_input
    AND #%00000100 ; bit 3 is down
    BNE SPRITE_DOWN;Jump if not zero
    JMP WAIT_FOR_V_BLANK ;else got to loop

; SPRITE_UP:
SPRITE_DOWN:
    ;Take the memory loaded into our RAM for the sprite data.
    ; Decrement the values coresponding to the Y value of the sprite DATA
    ;The Y variable starts at 0 for each 4 byte value
    LDX #$00
:
    INC $0200,X ;Can decrement by abosulte, X

    INX;Increment X 4 times to get us back to the start of the next Y value
    INX
    INX
    INX
    CPX #$20
    BNE :-
    INC in_main_loop
    JMP WAIT_FOR_V_BLANK

REFRESH_CONTROLLER_INPUT:
    PHA ;transfer whatever data we had to the stack
    LDA #$01 ;load A with 1
    STA JOY1; Set the 0 bit of the controller register to high, this will begin refreshing the controller input
    LDA #$00 
    STA JOY1; Set the 0 bit of the controller register to low, this will stop refreshing the controller input for us to read
    LDA #$00
    STA controller_1_input ; Zero out the current controller variable
    LDX #$00
GET_CONTROLLER_INPUT: ;Loop for the 8 bits in the controller
    ASL controller_1_input
    LDA JOY1; load A with the current controller input; this is only done 1 bit at a time
    AND #$01 ; Get only the bit 0 from the controller input
    ORA controller_1_input ; OR the controller input with the previous bits
    STA controller_1_input ; Store the new input sequence to the variable
    INX
    CPX #$08 ;Loop for all 8 input buttons
    BNE GET_CONTROLLER_INPUT
    PLA ; pull the previous A register from the stack
    RTS ; return from subroutine


    


V_BLANK:
; On every V blank, we want to have the PPU refresh it's memory of the sprite data in RAM
    LDA #$02 
    STA OAMDMA ;OAM DMA high address
    NOP ; Delay for a few ticks to allow the tmemory transfer to work

    LDA #$00; On each V blank, zero out our main loop flags.
    STA in_main_loop
    RTI 

PaletteData:
    .byte $22,$29,$1A,$0F,$22,$36,$17,$0F,$22,$30,$21,$0F,$22,$27,$17,$0F ;Background palette Data
    .byte $22,$16,$27,$18,$22,$1A,$30,$27,$22,$16,$30,$27,$22,$0F,$36,$17 ;sprite Palette Data


SpriteData_Mario:
    ;Mario data
    ;Y,sprite ID, flags, X
    .byte $08,$00,$00,$09
    .byte $08,$01,$00,$11
    .byte $10,$02,$00,$09
    .byte $10,$03,$00,$11
    .byte $18,$04,$00,$09
    .byte $18,$05,$00,$11
    .byte $20,$06,$00,$09
    .byte $20,$07,$00,$11



.segment "VECTORS" 
    ; the three vectors are the non-maskable intuerupt, reset, and 
    .word V_BLANK ; Non-maskable interupt/ Vblank/ When the screen data should be updated.
    .word RESET ; The code that should run when the reset button is pressed or the device boots up
    ; 

.segment "CHARS"
    .incbin "Crane.chr"
