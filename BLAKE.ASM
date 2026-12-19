; BLAKE.ASM - WASD strafing for Blake Stone: Aliens of Gold 2.1 and 3.0,
;             and Blake Stone: Planet Strike 1.01
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. With /K it replaces the
; start of ControlMovement, from "if (buttonstate[bt_strafe])" up to the
; turning code: 137 bytes, the same layout in all three.
;
; The original strafes with controlx only while the strafe key is held.
; The game has no strafe-left and strafe-right keys, and PollKeyboardMove
; adds the left and right keys to controlx (turning). With /K those
; additions are removed, and this code reads the two keys itself:
;
;   k = (right key) - (left key), times BASEMOVE or RUNMOVE, times tics
;   if turning around:     no strafing, only the automatic turn (as before)
;   strafe key held:       strafe by controlx + k, no turning (as before)
;   otherwise:             strafe by k, then turn by controlx (the mouse)
;
; During demo playback k is 0, so demos play as recorded.
;
; Two far calls inside this area have relocation records. Their bytes are
; kept exactly where they are (RESERVE), and the code jumps around them.

        bits 16

%ifdef PS
  %define START     0x1c4bc
  %define TURNING   0x1c545
  %define FORWARD   0x1c5e2
  %define THRUST    0x1de5b
  %define CONTROLX  0xc671
  %define TURNAROUND 0x53f9
  %define BT_STRAFE 0xc7de
  %define BT_RUN    0xc7e0
  %define DEMOPLAY  0xc66b
  %define SEGBASE   0x1c410
  %define TICS      0x3bea
  %define KEYBOARD  0x3bed
  %define DIR_EAST  0x0fdc
  %define DIR_WEST  0x0fe0
  %define ANGLE     0x36
  %define LXMUL     0x12ec
%elifdef V30
  %define START     0x1c656
  %define TURNING   0x1c6df
  %define FORWARD   0x1c77c
  %define THRUST    0x1df60
  %define CONTROLX  0xc32b
  %define TURNAROUND 0x51f9
  %define BT_STRAFE 0xc4a1
  %define BT_RUN    0xc4a3
  %define DEMOPLAY  0xc325
%else
  %define START     0x1c64e
  %define TURNING   0x1c6d7
  %define FORWARD   0x1c774
  %define THRUST    0x1df52
  %define CONTROLX  0xc327
  %define TURNAROUND 0x51f5
  %define BT_STRAFE 0xc49d
  %define BT_RUN    0xc49f
  %define DEMOPLAY  0xc321
%endif
%ifndef PS
  %define SEGBASE   0x1c580             ; start of this code segment
  %define TICS      0x3bd4
  %define KEYBOARD  0x3bd7              ; word per scancode
  %define DIR_EAST  0x10c6              ; dirscan[di_east]
  %define DIR_WEST  0x10ca              ; dirscan[di_west]
  %define ANGLE     0x32                ; objtype.angle
  %define LXMUL     0x12d6              ; offset of the long multiply
%endif
%define BASEMOVE  35
%define RUNMOVE   70
%define MOVESCALE 150
%define SIZE      0x89

        org START

%macro  RESERVE 1                       ; lcall 0000:LXMUL, relocated
        times %1 - ($ - $$) nop
        db 0x9a
        dw LXMUL, 0
%endmacro

;----------------------------------------------------------------------
; SI = player object, DI is free. The code ends by jumping to TURNING or
; FORWARD through RET, with the address (an offset in this code segment)
; pushed in CX.
;----------------------------------------------------------------------
        xor     ax, ax                  ; k = 0
        cmp     word [TURNAROUND], 0
        jne     .turnonly
        cmp     word [DEMOPLAY], 0
        jne     .gotk
        mov     bx, [DIR_EAST]          ; k = right - left (each 0 or 1)
        shl     bx, 1
        mov     ax, [bx + KEYBOARD]
        mov     bx, [DIR_WEST]
        shl     bx, 1
        sub     ax, [bx + KEYBOARD]
        mov     dx, BASEMOVE            ; times BASEMOVE or RUNMOVE
        cmp     word [BT_RUN], 0
        je      .walk
        shl     dx, 1
.walk:
        imul    dx
        jmp     short .part2

        RESERVE 0x35

.part2:
        imul    word [TICS]             ; times tics
.gotk:
        cmp     word [BT_STRAFE], 0
        je      .turnonly
        add     ax, [CONTROLX]          ; strafe key: strafe, no turning
        mov     cx, FORWARD - SEGBASE
        jmp     short .go
.turnonly:
        mov     cx, TURNING - SEGBASE
.go:
        push    cx

; Strafe by AX, positive to the right, as the original strafe code does
        test    ax, ax
        jz      .done
        mov     di, [si + ANGLE]
        jl      .left
        add     di, 270                 ; angle - 90
        jmp     short .wrap
.left:
        neg     ax
        add     di, 90
.wrap:
        cmp     di, 360
        jl      .ok
        sub     di, 360
.ok:
        jmp     short .part3

        RESERVE 0x73

.part3:
        mov     dx, MOVESCALE
        imul    dx                      ; DX:AX = amount * MOVESCALE
        push    dx
        push    ax
        push    di
        push    cs                      ; far call to Thrust(angle, speed)
        call    THRUST
        add     sp, 6
.done:
        ret

        times SIZE - ($ - $$) nop
%if $ - $$ != SIZE
  %error "does not fit"
%endif
