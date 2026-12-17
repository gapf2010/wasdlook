; HOOKS.ASM - mouselook code added to HERETIC.EXE 1.3 and HEXEN.EXE 1.1
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. It is placed in the unused
; zero bytes after the end of the game's code.
;
; The code cannot contain absolute addresses, because the DOS extender
; relocates the program and the new code has no relocation records.
; Instead it reads the addresses of game variables out of existing game
; instructions (the OP_* constants), which have already been relocated.
;
; Single player: vertical mouse motion is converted to view units (pixels)
; and travels in ticcmd.consistancy, which only network games use.
; Network games and demo recording: that field is not available, so motion
; goes through the game's own look command, in steps of 5 units.
; Demo playback: the mouse does nothing.

        bits 32
        org CAVE

%ifdef HERETIC
  %define OP_MOUSEY   0x1a590           ; operand of mov eax,[mousey]
  %define OP_DEMOPLAY 0x1ac61
  %define OP_DEMOREC  0x1ac71
  %define OP_NETGAME  0x1ac82
  %define LOOKDIR     0x26              ; offsets in player_t
  %define CENTERING   0x2a
%else
  %define OP_MOUSEY   0x1e816
  %define OP_DEMOPLAY 0x1efd3
  %define OP_DEMOREC  0x1efe8
  %define OP_NETGAME  0x1effa
  %define LOOKDIR     0x2a
  %define CENTERING   0x2e
%endif

%define CMD_CONSISTANCY 4
%define CMD_LOOKFLY     8
%define LOOKMAX         90              ; the game's own limits
%define LOOKMIN         -110
; These two are only defaults: WASDLOOK /S:n writes n and n*5 over them.
%define SMOOTHDIV       8               ; mouse counts per view unit
%define STEPDIV         40              ; mouse counts per 5-unit step

; Fixed entry points
        jmp near hook_tic               ; CAVE+0
        jmp near hook_move              ; CAVE+5
        jmp near hook_land              ; CAVE+10
invert: db 0                            ; CAVE+15: 1 = inverted mouse
remain: dd 0                            ; CAVE+16: motion not yet used

; ZF clear if the variable is nonzero. EDI = load delta, EBX is clobbered.
%macro  TESTVAR 1
        mov     ebx, [edi + %1]
        cmp     dword [ebx], 0
%endmacro

%macro  GETDELTA 0
        call    %%here
%%here: pop     edi
        sub     edi, %%here
%endmacro

;----------------------------------------------------------------------
; In G_BuildTiccmd, just before "forward += mousey; mousex = mousey = 0;"
; (the addition itself is patched out). ECX = cmd.
;----------------------------------------------------------------------
hook_tic:
%ifdef HERETIC
        mov     edx, [ebp - 4]          ; replaced instructions
        xor     esi, esi
%else
        mov     ebx, [esp + 4 + 0x1c]
        xor     esi, esi
%endif
        pushad
        GETDELTA
        mov     ebx, [edi + OP_MOUSEY]
        mov     eax, [ebx]
        cmp     byte [edi + invert], 0
        je      .notinv
        neg     eax
.notinv:
        TESTVAR OP_DEMOPLAY
        jne     .done
        add     eax, [edi + remain]
        TESTVAR OP_NETGAME
        jne     .stepped
        TESTVAR OP_DEMOREC
        jne     .stepped

        mov     ebx, SMOOTHDIV
        cdq
        idiv    ebx
        mov     [edi + remain], edx
        mov     [ecx + CMD_CONSISTANCY], ax
        jmp     short .done

.stepped:
        mov     ebx, STEPDIV
        cdq
        idiv    ebx
        mov     [edi + remain], edx
        test    eax, eax
        jz      .done
        cmp     eax, 7
        jle     .nothigh
        mov     eax, 7
.nothigh:
        cmp     eax, -7                 ; -8 means "center view"
        jge     .notlow
        mov     eax, -7
.notlow:
%ifdef HERETIC
  %define LOOKVAR ebp - 8
%else
  %define LOOKVAR esp + 32 + 4 + 0x18
%endif
        cmp     dword [LOOKVAR], 0      ; look keys win
        jne     .done
        mov     [LOOKVAR], eax
.done:
        popad
        ret

;----------------------------------------------------------------------
; In P_MovePlayer, at "look = cmd->lookfly&15;". ECX = player, ESI = cmd.
;----------------------------------------------------------------------
hook_move:
        push    ebx
        push    edi
        GETDELTA
        TESTVAR OP_NETGAME
        jne     .done
        TESTVAR OP_DEMOPLAY
        jne     .done
        movsx   eax, word [esi + CMD_CONSISTANCY]
        test    eax, eax
        jz      .done
        add     eax, [ecx + LOOKDIR]
        cmp     eax, LOOKMAX
        jle     .nothigh
        mov     eax, LOOKMAX
.nothigh:
        cmp     eax, LOOKMIN
        jge     .notlow
        mov     eax, LOOKMIN
.notlow:
        mov     [ecx + LOOKDIR], eax
.done:
        pop     edi
        pop     ebx
        mov     al, [esi + CMD_LOOKFLY] ; replaced instructions
        and     al, 15
        ret

;----------------------------------------------------------------------
; Where landing sets "player->centering = true;". EAX = player.
; Skipped when the smooth mouse is in use, so that the view stays put.
;----------------------------------------------------------------------
hook_land:
        push    ebx
        push    edi
        GETDELTA
        TESTVAR OP_NETGAME
        jne     .center
        TESTVAR OP_DEMOPLAY
        jne     .center
        TESTVAR OP_DEMOREC
        je      .done
.center:
        mov     dword [eax + CENTERING], 1
.done:
        pop     edi
        pop     ebx
        ret
