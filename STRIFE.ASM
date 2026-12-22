; STRIFE.ASM - mouselook code added to STRIFE1.EXE (Strife: Quest for the
;              Sigil), versions 1.2 and 1.31. Everything it uses is at the
;              same address in both; only CAVE differs.
;
; Assembled by mkhooks.py (NASM) into HOOKS.H. Like HOOKS.ASM, it goes in
; the unused zero bytes after the end of the game's code, and contains no
; absolute addresses: the addresses of game variables are read out of game
; instructions that the DOS extender has already relocated (OP_*).
;
; Strife can already look up and down: player->pitch, from -110 (down) to
; 90 (up), the same units as Heretic. Its look keys set bits in the tic
; command's buttons2, and P_PlayerThink moves pitch by 6 per tic. There is
; no field in the tic command for a finer amount. So:
;
;   Single player: vertical mouse motion moves pitch directly, one unit per
;   SMOOTHDIV mouse counts, and stops any re-centring that is under way.
;   Network games and demo recording: everything a player does must travel
;   in the tic command, so the motion presses the game's own look-up and
;   look-down buttons, one 6-unit step per STEPDIV counts, at most one step
;   per tic.
;   Demo playback: the mouse does nothing.
;
; The patch also removes "forward += mousey" in G_BuildTiccmd (this hook
; replaces it), and two things that would undo the mouse:
;   - Holding the run key sets the centre-view button on every tic. That
;     is only input, so the patch removes it (outside this file) in every
;     game, without affecting network games or demos.
;   - Landing sets player->centerview. That happens in the game itself, so
;     it is skipped in single player only (hook_land).

        bits 32
        org CAVE

; Operands of game instructions; the same addresses in both versions
%define OP_CONSOLE  0x157ac             ; mov edx,[consoleplayer]
%define OP_HEALTH   0x157b8             ; cmp [players.health + ...],15
%define OP_DEMOPLAY 0x17954             ; mov esi,[demoplayback]
%define OP_NETGAME  0x179ad             ; mov [netgame],ecx
%define OP_DEMOREC  0x179f3             ; cmp [demorecording],0

%define PL_SIZE     0x401               ; player_t, packed
%define PL_STATE    0x04                ; playerstate: 0 = alive
%define PL_HEALTH   0x25
%define PL_PITCH    0x51
%define PL_CENTER   0x55                ; centerview
%define CMD_BUTTONS2 8
%define BT2_LOOKUP  1
%define BT2_LOOKDOWN 2
%define LOOKMAX     90                  ; the game's own limits
%define LOOKMIN     -110

; These two are only defaults: WASDLOOK /S:n writes n and n*5 over them.
%define SMOOTHDIV   8                   ; mouse counts per pitch unit
%define STEPDIV     40                  ; mouse counts per 6-unit step
%define MAXSTEPS    8                   ; motion kept for later steps

; Fixed entry points
        jmp near hook_tic               ; CAVE+0
        jmp near hook_land              ; CAVE+5
        times 15 - ($ - $$) db 0xcc
invert: db 0                            ; CAVE+15: 1 = inverted mouse

remain:  dd 0                           ; motion not yet turned into units
stepacc: dd 0                           ; counts not yet sent as steps

%macro  GETDELTA 0
        call    %%here
%%here: pop     edi
        sub     edi, %%here
%endmacro

; ZF set in single player: no network game and no demo. EDI = load delta.
; ESI is clobbered.
issingle:
        mov     esi, [edi + OP_NETGAME]
        cmp     dword [esi], 0
        jne     .no
        mov     esi, [edi + OP_DEMOREC]
        cmp     dword [esi], 0
        jne     .no
        mov     esi, [edi + OP_DEMOPLAY]
        cmp     dword [esi], 0
.no:    ret

;----------------------------------------------------------------------
; In G_BuildTiccmd, in place of "forward += mousey", which is
; "add ebp,eax / mov [esp],ebp". EAX = mousey (positive: mouse forward),
; EBP = forward, EBX = cmd. [esp+4] is the forward variable.
;----------------------------------------------------------------------
hook_tic:
        mov     [esp + 4], ebp          ; forward, without the mouse
        pushad
        GETDELTA
        cmp     byte [edi + invert], 0
        je      .notinv
        neg     eax
.notinv:
        mov     ecx, eax                ; mouse counts, positive looks up
        mov     esi, [edi + OP_DEMOPLAY]
        cmp     dword [esi], 0
        jne     .clear                  ; demo playback: nothing
        call    issingle
        jne     .steps

; Single player: move pitch directly
        mov     dword [edi + stepacc], 0
        add     eax, [edi + remain]
        mov     ebx, SMOOTHDIV
        cdq
        idiv    ebx
        mov     [edi + remain], edx
        test    eax, eax
        jz      .done
        mov     esi, [edi + OP_CONSOLE]
        imul    esi, [esi], PL_SIZE
        add     esi, [edi + OP_HEALTH]  ; = players + PL_HEALTH
        sub     esi, PL_HEALTH          ; &players[consoleplayer]
        cmp     dword [esi + PL_STATE], 0
        jne     .done                   ; dead: the game moves the view
        add     eax, [esi + PL_PITCH]
        cmp     eax, LOOKMAX
        jle     .nothigh
        mov     eax, LOOKMAX
.nothigh:
        cmp     eax, LOOKMIN
        jge     .notlow
        mov     eax, LOOKMIN
.notlow:
        mov     [esi + PL_PITCH], eax
        mov     dword [esi + PL_CENTER], 0
        jmp     short .done

; Network game or demo recording: the game's own look buttons
.steps:
        add     ecx, [edi + stepacc]
        mov     eax, ecx
        mov     ebx, STEPDIV
        cdq
        idiv    ebx                     ; EAX = whole steps waiting
        test    eax, eax
        jz      .keep
        mov     edx, [esp + 16]         ; cmd (EBX before PUSHAD)
        jl      .down
        or      byte [edx + CMD_BUTTONS2], BT2_LOOKUP
        sub     ecx, ebx
        cmp     eax, MAXSTEPS
        jle     .keep
        imul    ecx, ebx, MAXSTEPS
        jmp     short .keep
.down:
        or      byte [edx + CMD_BUTTONS2], BT2_LOOKDOWN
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
        ret

;----------------------------------------------------------------------
; In P_ZMovement, in place of "player->centerview = 1" when the player
; lands (mov dword [eax+PL_CENTER],1). EAX = player.
;----------------------------------------------------------------------
hook_land:
        push    edi
        push    esi
        GETDELTA
        call    issingle
        pop     esi
        pop     edi
        je      .skip                   ; single player: leave the view
        mov     dword [eax + PL_CENTER], 1
.skip:
        ret
