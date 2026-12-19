; CORR7.ASM - WASD strafing for Corridor 7: Alien Invasion (CD version)
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. With /K it replaces the
; first 150 bytes of the strafing code in ControlMovement, from
; "if (buttonstate[bt_strafe])". It works like BLAKE.ASM:
;
;   k = (right key) - (left key), times BASEMOVE or RUNMOVE, times tics
;   strafe key held:       strafe by controlx + k, no turning (as before)
;   otherwise:             strafe by k, then turn by controlx (the mouse)
;
; Corridor 7 has no demos to keep in step, and no automatic turn-around.
; On some levels (gamemode >= 5) the original strafing speed comes from a
; game function instead of MOVESCALE. Both ways are kept: the code jumps
; into the original call sequences A and B, which stay exactly where they
; are, because their far calls have relocation records.

        bits 16

%define START     0x118b7
%define TURNING   0x11989
%define FORWARD   0x119c2
%define THRUST    0x124e1
%define SEGBASE   0x11630               ; start of this code segment
%define CONTROLX  0x8f09
%define BT_STRAFE 0x8f05
%define BT_RUN    0x8ee9
%define TICS      0x8c9e
%define KEYBOARD  0x8b6d                ; word per scancode
%define DIR_EAST  0x0b92                ; dirscan[di_east]
%define DIR_WEST  0x0b96                ; dirscan[di_west]
%define GAMEMODE  0x80c0
%define ANGLE     0x2c                  ; objtype.angle
%define BASEMOVE  35
%define SIZE      0x96

        org START

; SI = player object, DI is free. The code ends by jumping to TURNING or
; FORWARD through RET, with the address (an offset in this code segment)
; pushed in CX.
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
        imul    word [TICS]             ; times tics
        mov     cx, TURNING - SEGBASE
        jmp     short part2

        times 0x2e - ($ - $$) nop
; A: speed from the game function, times CX:BX (original bytes)
seqa:
        db      0x9a, 0x26, 0x09, 0x17, 0x23    ; lcall 2317:0926
        pop     cx
        pop     bx
        db      0x9a, 0xae, 0x13, 0x00, 0x00    ; lcall 0000:13AE (LXMUL)
        jmp     short thrust

part2:
        cmp     word [BT_STRAFE], 0
        je      .go
        add     ax, [CONTROLX]          ; strafe key: strafe, no turning
        mov     cx, FORWARD - SEGBASE
.go:
        push    cx
        jmp     short strafe

        times 0x4e - ($ - $$) nop
; B: MOVESCALE times CX:BX (original bytes)
seqb:
        db      0x33, 0xd2              ; xor dx, dx
        mov     ax, 150
        pop     cx
        pop     bx
        db      0x9a, 0xae, 0x13, 0x00, 0x00    ; lcall 0000:13AE (LXMUL)

thrust:
        push    dx                      ; Thrust(angle, speed)
        push    ax
        push    di
        push    cs
        call    THRUST
        add     sp, 6
done:
        ret

; Strafe by AX, positive to the right, as the original strafe code does
strafe:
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
        cmp     word [GAMEMODE], 5
        jl      seqb
        jmp     seqa

        times SIZE - ($ - $$) nop
%if $ - $$ != SIZE
  %error "does not fit"
%endif
