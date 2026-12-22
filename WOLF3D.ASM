; WOLF3D.ASM - WASD strafing for Wolfenstein 3D 1.4 and Spear of Destiny
;
;   (none)     Wolfenstein 3D, id Software release
;   -DAPOGEE   Wolfenstein 3D 1.4g, Apogee
;   -DGOG      Wolfenstein 3D, GOG release (built for the 386)
;   -DSODDOS   Spear of Destiny, original DOS release
;   -DSODGOG   Spear of Destiny, GOG release (built for the 386)
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. With /K it replaces the
; strafing code at the start of ControlMovement, from
; "if (buttonstate[bt_strafe])" up to the turning code: 115 bytes.
;
; Wolfenstein 3D has no strafe-left and strafe-right keys: PollKeyboardMove
; adds the left and right keys to controlx, which turns. With /K those
; four additions (walk and run, left and right) go to a word of their own
; instead, Keyboard[0x7F]. No key has that scan code. PollKeyboardMove
; scales them by tics and the run key, as it did for turning, and demo
; playback never calls it, so demos play as recorded. This code reads the
; word, clears it for the next tic, and:
;
;   strafe key held:       strafe by controlx + keys, no turning (as before)
;   otherwise:             strafe by the keys, then turn by controlx (mouse)
;
; The keys are capped at 700, run speed at the 10 tics the game allows,
; in case the word built up while the player could not move.
;
; In the GOG releases the strafing code is 106 bytes and uses 386
; instructions, with no far calls, so it is simply replaced. That build
; doesn't save DI, so the code there uses DX for the angle.
;
; In the other two builds, two far calls inside this area have
; relocation records. The first one's bytes are kept where they are and
; jumped around. The second is part of the original "MOVESCALE times
; speed, Thrust" sequence, which is kept as it is and used by this code;
; only its final jump becomes a RET.

        bits 16

%define LXMUL     0x12e5                ; offset of the long multiply

%ifdef GOG
  %define I386
  %define START     0x11e90
  %define TURNING   0x11efa
  %define FORWARD   0x11f2f
  %define THRUST    0x127eb
  %define SEGBASE   0x11e30
  %define CONTROLX  0xa4fc
  %define BT_STRAFE 0xa4ec
  %define KEYBOARD  0x9c4b
%elifdef SODGOG
  %define I386
  %define START     0x1293c
  %define TURNING   0x129a6
  %define FORWARD   0x129db
  %define THRUST    0x132f9
  %define SEGBASE   0x128e0
  %define CONTROLX  0xa2f2
  %define BT_STRAFE 0xa2e2
  %define KEYBOARD  0x98b5
%elifdef SODDOS
  %define START     0x11d94
  %define TURNING   0x11e07
  %define FORWARD   0x11e3c
  %define THRUST    0x127d9
  %define SEGBASE   0x11d20
  %define CONTROLX  0x949a
  %define BT_STRAFE 0x948a
  %define KEYBOARD  0x8c2d
  %undef  LXMUL
  %define LXMUL     0x12b3
%elifdef APOGEE
  %define START     0x11d18
  %define TURNING   0x11d8b
  %define FORWARD   0x11dc0
  %define THRUST    0x126fd
  %define SEGBASE   0x11cb0             ; start of this code segment
  %define CONTROLX  0x9c2e
  %define BT_STRAFE 0x9c1e
  %define KEYBOARD  0x9353              ; word per scancode
%else
  %define START     0x11e24
  %define TURNING   0x11e97
  %define FORWARD   0x11ecc
  %define THRUST    0x12809
  %define SEGBASE   0x11db0
  %define CONTROLX  0x9c26
  %define BT_STRAFE 0x9c16
  %define KEYBOARD  0x9363
%endif
%define STRAFEX   KEYBOARD + 2 * 0x7f
%define ANGLE     0x2a                  ; objtype.angle
%define MAXK      700
%ifdef I386
  %define SIZE    0x6a
%else
  %define SIZE    0x73
%endif

        org START

%ifdef I386
        cpu     386
; SI = player object. The same as below, but DI must be kept.
        xor     ax, ax
        xchg    ax, [STRAFEX]
        cmp     ax, MAXK
        jle     .notbig
        mov     ax, MAXK
.notbig:
        cmp     ax, -MAXK
        jge     .notsmall
        mov     ax, -MAXK
.notsmall:
        cmp     word [BT_STRAFE], 0
        je      .turn
        add     ax, [CONTROLX]          ; strafe key: strafe, no turning
        push    word FORWARD - SEGBASE
        jmp     short .go
.turn:
        push    word TURNING - SEGBASE
.go:
        test    ax, ax
        jz      .done
        mov     dx, [si + ANGLE]
        jl      .left
        add     dx, 270                 ; angle - 90
        jmp     short .wrap
.left:
        neg     ax
        add     dx, 90
.wrap:
        cmp     dx, 360
        jl      .ok
        sub     dx, 360
.ok:
        movsx   eax, ax                 ; Thrust(angle, amount * MOVESCALE)
        imul    eax, eax, 150
        push    eax
        push    dx
        nop
        push    cs
        call    THRUST
        add     sp, 6
.done:
        ret

%else

; SI = player object, DI is free. The code ends by jumping to TURNING or
; FORWARD through RET, with the address (an offset in this code segment)
; pushed in CX.
        xor     ax, ax                  ; AX = keys, positive to the right
        xchg    ax, [STRAFEX]           ; and clear them
        cmp     ax, MAXK
        jle     .notbig
        mov     ax, MAXK
.notbig:
        cmp     ax, -MAXK
        jge     .notsmall
        mov     ax, -MAXK
.notsmall:
        mov     cx, TURNING - SEGBASE
        cmp     word [BT_STRAFE], 0
        je      part2
        add     ax, [CONTROLX]          ; strafe key: strafe, no turning
        mov     cx, FORWARD - SEGBASE
        jmp     short part2

        times 0x29 - ($ - $$) nop       ; lcall 0000:LXMUL, relocated
        db      0x9a
        dw      LXMUL, 0

; Strafe by AX, as the original strafe code does
part2:
        push    cx
        test    ax, ax
        jz      done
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
        cwd
        push    ax                      ; CX:BX = amount after the POPs
        push    dx

        times 0x5a - ($ - $$) nop
; MOVESCALE times CX:BX, then Thrust(angle, speed): original bytes
        db      0x33, 0xd2              ; xor dx, dx
        mov     ax, 150
        pop     cx
        pop     bx
        db      0x9a                    ; lcall 0000:LXMUL, relocated
        dw      LXMUL, 0
        push    dx
        push    ax
        push    di
        nop
        push    cs
        call    THRUST
        add     sp, 6
done:
        ret
%endif

        times SIZE - ($ - $$) nop
%if $ - $$ != SIZE
  %error "does not fit"
%endif
