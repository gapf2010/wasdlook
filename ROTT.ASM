; ROTT.ASM - mouselook code added to ROTT.EXE (Rise of the Triad), both the
;            original DOS release and the GOG one (-DGOG)
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. Like HOOKS.ASM, it goes in
; the unused zero bytes after the end of the game's code, and contains no
; absolute addresses: the addresses of game variables are read out of game
; instructions that the DOS extender has already relocated (OP_*).
;
; The game can already tilt the view up and down. Each player has a
; "horizon", the angle the view rests at, and the view angle (yzangle)
; follows it. The original PollMouseMove turns vertical mouse motion into
; forward movement (MY) and holding the run key. The patch removes both,
; and the mouse moves the horizon instead:
;
;   Single player: the horizon and the view move directly, by two angle
;   units (about a third of a degree) per SMOOTHDIV mouse counts.
;   Network games and demos: everything a player does must travel in the
;   game's own control packets, so the motion goes through the game's own
;   "aim" buttons (bt_horizonup and bt_horizondown), one step of 4 units
;   per STEPDIV counts, at most one step per control update.
;
; In single player the patch also stops the game from re-centring the view
; when the player lands, and from tilting it down while falling, which
; would undo the mouse. In network games and demos both stay as they are.

        bits 32
        org CAVE

%ifdef GOG
  %define OP_DEMOPLAY 0x72a1f           ; operand of mov [demoplayback],dl
  %define OP_DEMOREC  0x72a25           ; operand of mov [demorecord],dl
%else
  %define OP_DEMOPLAY 0x72a5f
  %define OP_DEMOREC  0x72a65
%endif
%define OP_PLAYER   0x42b88             ; operand of mov eax,[player]
%define OP_MODEM    0x42c1e             ; operand of mov bh,[modemgame]
%define OP_BUTTONS  0x42bf2             ; operand of mov eax,buttonpoll
%define OP_PSTATES  0x44be6             ; operand of add ebx,PLAYERSTATE

%define POLLMOVE    0x420f8             ; the functions the hooks replace
%define NORMALHOR   0x44abc             ; calls to: PollMove, SetNormalHorizon

%define OB_STATE    0x1c                ; objtype: player number << 16
%define OB_YZANGLE  0x40                ; objtype: view angle (word)
%define PS_SIZE     0xd8                ; size of a playertype
%define PS_HORIZON  0x88                ; playertype: horizon
%define BT_UP       8                   ; buttonpoll[bt_horizonup]
%define BT_DOWN     9                   ; buttonpoll[bt_horizondown]
%define HCENTRE     0x200               ; horizon of a level view
%define HLIMIT      170                 ; the game's own limit, 30 degrees

; These two are only defaults: WASDLOOK /S:n writes n and n*2 over them.
%define SMOOTHDIV   8                   ; mouse counts per 2 angle units
%define STEPDIV     16                  ; mouse counts per 4-unit step
%define MAXSTEPS    8                   ; motion kept for later steps

; Fixed entry points
        jmp near hook_mouse             ; CAVE+0
        jmp near hook_move              ; CAVE+5
        jmp near hook_land              ; CAVE+10
invert: db 0                            ; CAVE+15: 1 = inverted mouse
        jmp near hook_fall              ; CAVE+16

remain:   dd 0                          ; motion not yet turned into units
lastunit: dd 0                          ; last reading, in angle units
lastcnt:  dd 0                          ; last reading, in mouse counts
stepacc:  dd 0                          ; counts not yet sent as steps

%macro  GETDELTA 0
        call    %%here
%%here: pop     edi
        sub     edi, %%here
%endmacro

; ZF set in single player: no network game and no demo. EDI = load delta.
; EBX is clobbered.
issingle:
        mov     ebx, [edi + OP_MODEM]
        cmp     byte [ebx], 0
        jne     .no
        mov     ebx, [edi + OP_DEMOREC]
        cmp     byte [ebx], 0
        jne     .no
        mov     ebx, [edi + OP_DEMOPLAY]
        cmp     byte [ebx], 0
.no:    ret

;----------------------------------------------------------------------
; In PollMouseMove, in place of the code that sets MY and the run button
; from the vertical motion. CX = vertical motion (word). The game's menu
; also calls PollMouseMove, only to throw away motion, so this hook only
; keeps the latest reading. hook_move uses it.
;----------------------------------------------------------------------
hook_mouse:
        pushad
        GETDELTA
        movsx   eax, cx
        cmp     byte [edi + invert], 0
        jne     .inverted
        neg     eax                     ; mouse forward looks up
.inverted:
        mov     [edi + lastcnt], eax
        add     eax, eax
        add     eax, [edi + remain]
        mov     ebx, SMOOTHDIV
        cdq
        idiv    ebx
        mov     [edi + remain], edx
        mov     [edi + lastunit], eax
        popad
        ret

;----------------------------------------------------------------------
; In PollControls, in place of the call to PollMove, which it calls at
; the end. Applies the motion that PollMouseMove read just before.
;----------------------------------------------------------------------
hook_move:
        pushad
        GETDELTA
        xor     eax, eax
        xchg    eax, [edi + lastunit]
        xor     ecx, ecx
        xchg    ecx, [edi + lastcnt]
        mov     ebx, [edi + OP_DEMOPLAY]
        cmp     byte [ebx], 0
        jne     .clear                  ; demo playback: the mouse does nothing
        call    issingle
        jne     .steps

; Single player: move the horizon and the view
        mov     dword [edi + stepacc], 0
        test    eax, eax
        jz      .done
        mov     esi, [edi + OP_PLAYER]
        mov     esi, [esi]              ; player
        test    esi, esi
        jz      .done
        mov     edx, [esi + OB_STATE]
        sar     edx, 16
        imul    edx, edx, PS_SIZE
        add     edx, [edi + OP_PSTATES] ; playertype of this player
        add     eax, [edx + PS_HORIZON]
        cmp     eax, HCENTRE + HLIMIT
        jle     .nothigh
        mov     eax, HCENTRE + HLIMIT
.nothigh:
        cmp     eax, HCENTRE - HLIMIT
        jge     .notlow
        mov     eax, HCENTRE - HLIMIT
.notlow:
        mov     [edx + PS_HORIZON], eax
        sub     eax, HCENTRE
        and     eax, 0x7ff
        mov     [esi + OB_YZANGLE], ax
        jmp     short .done

; Network game or demo recording: one step of the game's own aim buttons
.steps:
        add     ecx, [edi + stepacc]
        mov     eax, ecx
        mov     ebx, STEPDIV
        cdq
        idiv    ebx                     ; EAX = whole steps waiting
        test    eax, eax
        jz      .keep
        mov     edx, [edi + OP_BUTTONS]
        jl      .down
        mov     byte [edx + BT_UP], 1
        sub     ecx, ebx
        cmp     eax, MAXSTEPS
        jle     .keep
        imul    ecx, ebx, MAXSTEPS
        jmp     short .keep
.down:
        mov     byte [edx + BT_DOWN], 1
        add     ecx, ebx
        cmp     eax, -MAXSTEPS
        jge     .keep
        imul    ecx, ebx, -MAXSTEPS
.keep:
        mov     [edi + stepacc], ecx
        jmp     short .done
.clear:
        mov     dword [edi + stepacc], 0
.done:
        popad
        jmp     POLLMOVE

;----------------------------------------------------------------------
; In PlayerTiltHead, in place of the call to SetNormalHorizon when the
; player lands. EAX = the player object.
;----------------------------------------------------------------------
hook_land:
        push    ebx
        push    edi
        GETDELTA
        call    issingle
        pop     edi
        pop     ebx
        jne     NORMALHOR               ; not single player: as before
        ret

;----------------------------------------------------------------------
; In PlayerTiltHead, in place of "test dh,FL_FLEET>>8 / jnz skip", the
; first test before the view tilts down while falling. Returns to the
; next instruction to go on, or to the skip address (0x4e bytes further)
; to leave the view alone.
;----------------------------------------------------------------------
%define FALLSKIP    0x4e

hook_fall:
        test    dh, 4
        jnz     .skip
        push    ebx
        push    edi
        GETDELTA
        call    issingle
        pop     edi
        pop     ebx
        jne     .go
.skip:
        add     dword [esp], FALLSKIP
.go:
        ret
