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

Button_a := %10000000
Button_b := %01000000
Button_select := %00100000
Button_start := %00010000
Button_up := %00001000
Button_down := %00000100
Button_left := %000000010
Button_right := %00000001

.segment "ZEROPAGE"
world: .res 2 ; 2 bytes
controller_1_input: .res 1; 1 byte for to store the input of controller 1
in_main_loop: .res 1; 1 byte to store every 256 frames passed
player_1_y: .res 1; 1byte to store the players current Y location, outside of the splrite data
player_1_x: .res 1; 1byte to store the players current X location, outside of the splrite data
current_linkage_segments: .res 1; 1 byte to store the number of linkage segments being draw to screen. This is needed for when we need to stop drawing them
claw_movement_flags: .res 1; 1 byte to store flags about how the claw is moving
; if all bits are 0 then the claw is under player movement
; if bit 7 is set then the claw is droping
; if bit 6 is set then the claw is rising
claw_waiting_timer: .res 1; 1 byte to store the frame counter for the claw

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
; We 0 out X and loop while x != 8, incrementing x at each run.
; The sprite data for mario, offset by X, is then leaded into RAM at address $0200, offset by X.
    LDX #$00
LoadSprites:
    LDA Sprite_Crane_Head, X
    STA $0200,X
    INX
    CPX #$08
    BNE LoadSprites

    LDA Sprite_Crane_Head+0
    STA player_1_y
    LDA Sprite_Crane_Head+3
    STA player_1_x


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
    
    LDA claw_movement_flags
    BNE LOWWER_CRANE; if the flags are not 0'ed out then skip the player input

    ;Player input logic, the crane can only move left or right
    JSR REFRESH_CONTROLLER_INPUT
    LDA controller_1_input
    AND #Button_right
    BEQ :+
    LDA player_1_x
    CMP #$F0
    BEQ :+
    INC player_1_x
:
    LDA controller_1_input
    AND #Button_left
    BEQ :+
    LDA player_1_x
    CMP #$10
    BEQ :+
    DEC player_1_x
:
    LDA controller_1_input
    AND #Button_down
    BEQ DRAW_CRANE_HEAD 
    LDA claw_movement_flags ; load the claw movement flags
    ORA #%10000000; set the highest bit to denote the command
    STA claw_movement_flags
LOWWER_CRANE:
    JSR MOVE_CRANE_HEAD_DOWN

DRAW_CRANE_HEAD:
    ; draw the main/Head crane sprite based off the values in the reserved player X and Y
    LDA player_1_y;get the player current Y position
    STA $0200 ;Store that Y postion to the sprite data

    LDA player_1_x;get the player current X position
    STA $0203 ;Store that X postion to the sprite data
DRAW_CRANE_CLAWS:
    ;Draw the crane claws, Sprite ID 02

    ;Left Claw, and left claw tip
    LDA player_1_y
    STA $0204 ; Left claw Y
    CLC
    ADC #$07
    STA $0208 ;Left claw tip Y

    LDA #$02
    STA $0205 ; Left Claw ID
    LDA #03
    STA $0209 ;Left claw tip ID
    LDA #$00 
    STA $0206 ; Left Claw Flags
    STA $020a; Left Claw tip Flags
    LDA player_1_x ; player X
    CLC
    SBC #$07 ;7 pixels left
    STA $0207 ; LeftClaw X
    STA $020b ; Left claw tip X

    
    ;Right Claw 020c-020f, and Right claw tip 0210-0213
    LDA player_1_y
    STA $020c ; right claw Y
    CLC
    ADC #$07
    STA $0210 ;right claw tip Y

    LDA #$02
    STA $020d ; right Claw ID
    LDA #03
    STA $0211 ;right claw tip ID
    LDA #%01000000 ;Flags = flip horizontally
    STA $020e ; right Claw Flags
    STA $0212; right Claw tip Flags
    LDA player_1_x ; player X
    CLC
    ADC #$08 ;7 pixels Right
    STA $020f ; right claw X
    STA $0213 ; right claw tip X


DRAW_CRANE_LINKAGE:
; With the head of the crane drawn, we can now draw the linkage that holds the crane to the top of the screen,
; This will be a repeat of sprite 0(the linkage) from the crane head to the top of the screen.
; Step 1 is to find out how many 8 pixel sprites are needed, This will be a division by 8(a bitshift right by 3)

    LDA player_1_y  ;The height of the head from the top of the screen
    LSR ;divide by 2
    LSR ;divide by 4
    LSR ;divide by 8
    TAY ;throw this value into Y for later
    
    LDX #$00    ;X is the offset for our memory
    LDA player_1_y;Load the current player height
    SBC #$07;Subtract 8 to get the next highest sprite postion
clawOffset := $0214
:
    STA clawOffset,X ;Store A(the current sprite height) to the next open sprite
    SBC #$08 ; Subtract 8 to get the next valid sprite height
    PHA   ;Push to stack to save the value for later use
    INX ;Go to next offset; sprite ID
    LDA #$00
    STA clawOffset,X ;Store sprite ID as 0
    INX
    STA clawOffset,X ;Store sprite flags as 0
    INX
    LDA player_1_x  ;load the current player X
    STA clawOffset,X ;Set the sprite data to be on the same column as the player
    INX
    PLA ;Pull our value from the stack to be used for the next loop(or to be removed)
    DEY;Decrement Y(if Y is 0 then We are at the top of the screen)
    BNE :-


;END MAIN GAME LOGIC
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
GET_CONTROLLER_BIT_INPUT: ;Loop for the 8 bits in the controller
    ASL controller_1_input
    LDA JOY1; load A with the current controller input; this is only done 1 bit at a time
    AND #$01 ; Get only the bit 0 from the controller input
    ORA controller_1_input ; OR the controller input with the previous bits
    STA controller_1_input ; Store the new input sequence to the variable
    INX
    CPX #$08 ;Loop for all 8 input buttons
    BNE GET_CONTROLLER_BIT_INPUT
    PLA ; pull the previous A register from the stack
    RTS ; return from subroutine

MOVE_CRANE_HEAD_DOWN:
;if the claw is moving down it requires special logic
;WHile the head is moving down, all player input is halted.
; Phase 1 is denoted by bit 7(most significant) of the movement flags being set
; this phase will increment the Y value till the claw is at a prescribed level.
; the second phase is a wait for about 2 second(s) (128 frames) of nothing
; the third phase will bring the claw back to it's orignial position and resume player input
    LDA claw_movement_flags
    AND #%01000000
    BNE MOVE_CRANE_HEAD_DOWN_PHASE_2
    LDA claw_movement_flags
    AND #%00100000
    BNE MOVE_CRANE_HEAD_DOWN_PHASE_3

MOVE_CRANE_HEAD_DOWN_PHASE_1:
    ;increment the Y value till it reaches about the bottom of the screen
    LDA player_1_y ;load the current Y value
    CMP #$DF ;compare to bottom of screen
    BEQ :+ ; if equal move to next phase
    INC player_1_y ; else increment Y to go down the screen
    RTS ;return from subroutine
:
    LDA #%01000000
    STA claw_movement_flags
    LDA #$00
    STA claw_waiting_timer
MOVE_CRANE_HEAD_DOWN_PHASE_2:
;This is the waiting phase. We will use a stored variable to count a set number of frames to do nothing, then return control
    INC claw_waiting_timer
    LDA claw_waiting_timer
    CMP #$7F
    BEQ :+
    RTS
:
    ;End of the wait, clear the flags
    LDA #%00100000
    STA claw_movement_flags
MOVE_CRANE_HEAD_DOWN_PHASE_3:
;Raise the claw up back to its original postion
    LDA player_1_y ;load the current Y value
    CMP #$10 ;compare to original postion
    BEQ :+ ; if equal move to next phase
    DEC player_1_y ; else increment Y to go down the screen
    RTS ;return from subroutine
:
    LDA #$00
    STA claw_movement_flags

MOVE_CRANE_HEAD_DOWN_END:
    RTS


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


Sprite_Crane_Head:
    ;Currently 4 bytes (0x04)
    ;Y,sprite ID, flags, X
    .byte $10,$01,$00,$20


; 76543210
; ||||||||
; ||||||++- Palette (4 to 7) of sprite
; |||+++--- Unimplemented (read 0)
; ||+------ Priority (0: in front of background; 1: behind background)
; |+------- Flip sprite horizontally
; +-------- Flip sprite vertically


.segment "VECTORS" 
    ; the three vectors are the non-maskable intuerupt, reset, and 
    .word V_BLANK ; Non-maskable interupt/ Vblank/ When the screen data should be updated.
    .word RESET ; The code that should run when the reset button is pressed or the device boots up
    ; 

.segment "CHARS"
    .incbin "Crane.chr"
