; /* target: seg000_C0 */
; /* opts: /ml */
;
; CODE_0:0000..0284, hand-written assembly: TCC's start-up code (C0).
;   0000  BCC_START: the program entry.  Moves SS:SP to the top of DGROUP, fills the
;         DGROUP start-up words (+0Eh..+21h) from the PSP, copies the command tail
;         onto the stack and splits it into argv, clears the BSS and calls the main
;         driver (COMPILER_MAIN_ENTRY).
;   00B3  C0_TERMINATE (terminate): puts back the INT 18h vector, then int 21h AH=4Ch
;         with the status at [bp+4].
;   00CE  the overlay manager's two DOS messages, and C0_OVERLAY_RUNTIME_ERROR (0105)
;         and C0_OVERLAY_INIT_ERROR (0114), which print one and exit with status 4.
;   0119  C0_INT_DISPATCH_HANDLER: an INT handler dispatching through HANDLER_TABLE
;         by the byte after the caller's INT instruction.
;   013C  HANDLER_TABLE (128 words, 9090h until filled).
;   023C  retf / int 40h / retf stubs (the overlay manager's default OVR_HEAP_HOOK).
;   0240  OVERLAY_ERROR: "Runtime overlay error"
;   0257  _abort: report through the status hook, print the message on
;         stderr and exit with status 4.
; BSS_START and BSS_CLEAR_END (DGROUP 589Ah and 866Ch in the original link) are the
; start and end of the area cleared at start-up.
;
; This is not Borland's C0.ASM (Turbo C++ 1.01's STARTUP\C0.ASM): it has no
; SaveVectors, no environment count, no _setargv and no exit-procedure table.  Of
; Borland's names only _abort applies; the local labels are (inferred).  The command
; line splitter is the one in ../../../cpp/src/driver/C0.ASM, by the same author.
;
; 1.01: TCC.EXE's seg000 (file 0C00h, offsets 0000..0284).  1.01 has no DOS extender
; and keeps its stack in DGROUP from the first instruction, so BCC_START is 0B3h bytes
; (2.0: 146h): SS:SP is set to DGROUP:STACK_TOP at once (FA 8E D2 BC 70 9E FB), the
; far heap's bounds come from the paragraph past DGROUP and the PSP's top of memory
; (no int 21h E800h/E802h probe, no DOS_HOST_MODE), argv[0] is always the command
; tail (no int 21h AH=30h and no program path from the environment), and there is no
; stack move and no stack clear before the call.  C0_TERMINATE restores INT 18h
; (int 21h AX=2518h) before exiting; the two "OVERLAY ... ERROR" messages and their
; routines are 1.01's; the dispatch handler builds its frame another way (50 55 8B
; EC 9C 53 06, no sti) and has no padding byte before HANDLER_TABLE.  _abort is 2.0's.
;
; The start-up words are written as numbers (es:[1Ch]) in the code, as names below.
; 1.01's DGROUP lays them out differently from 2.0's; the names are symbols.tsv's
; (PROGRAM_PSP, ENVIRONMENT_SEG) or follow their uses (HEAP_END_SEG: main takes the
; memory size as HEAP_END_SEG - HEAP_START_SEG; _PSP: the second copy of the PSP, as
; in 2.0).  12h, 16h and 1Ah have no name yet.  They stay right while they stay at
; the front of DGROUP, as Borland's C0.ASM needs too (docs/LAYOUT.md).
HEAP_END_SEG	equ	000Eh	; word: the PSP's top of memory
PROGRAM_PSP	equ	001Ch	; word: the PSP's segment
ENVIRONMENT_SEG	equ	001Eh	; word: the environment's segment
_PSP		equ	0020h	; word: the PSP's segment
; the PSP
PSP_MEMORY_TOP	equ	0002h	; word: the paragraph past the program's memory
PSP_ENVIRONMENT	equ	002Ch	; word: the environment's segment
PSP_TAIL_LENGTH	equ	0080h	; byte: the command tail's length
PSP_TAIL	equ	0081h	; the command tail
DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
		extrn	HEAP_STATUS:word,HEAP_HOOK_CALLSITE:dword
_DATA		ends
_BSS		segment word public 'BSS'
		extrn	SAVED_INT18_VECTOR:dword
_BSS		ends
		extrn	COMPILER_MAIN_ENTRY:far
		extrn	BSS_START:byte,BSS_CLEAR_END:byte
		extrn	STACK_TOP:byte	; DS:9E70, DGROUP's size: the top of the stack (the MZ header's SP)
		extrn	DGROUP_END:far
		.186
		locals
CODE0		segment byte public 'CODE'
		assume	cs:CODE0
		public	BCC_START
		public	C0_TERMINATE
		public	C0_OVERLAY_RUNTIME_ERROR
		public	C0_OVERLAY_INIT_ERROR
		public	C0_INT_DISPATCH_HANDLER
		public	_abort

; ---------------------------------------------------------------------------
; 0000 BCC_START: the program entry, DS = ES = the PSP.  Moves SS:SP to the top of
; DGROUP.  The far heap runs from DGROUP_END (the paragraph past DGROUP and its stack)
; to the PSP's top of memory; 16h and 1Ah get the paragraph halfway between.  Keeps
; the PSP and environment segments.  Copies the command tail onto the stack and splits
; it at blanks and tabs into far argv pointers, built backwards, with a far 0 at the
; end; argv[0] is the tail itself.  Clears the BSS (BSS_START..BSS_CLEAR_END) and calls
; COMPILER_MAIN_ENTRY(argc, argv), cdecl, with BP = 0.  Its result falls into
; C0_TERMINATE as the exit status.
BCC_START:
		mov	dx,DGROUP		; 0000
		mov	es, dx		; 0003
		cli		; 0005: 1.01: the stack is DGROUP's from here on
		mov	ss, dx		; 0006
		mov	sp, offset DGROUP:STACK_TOP		; 0008
		sti		; 000B
		mov	ax, seg DGROUP_END		; 000C: the paragraph past DGROUP (inferred name)
		mov	bx, ax		; 000F
		mov	cx, word ptr ds:[PSP_MEMORY_TOP]		; 0011
		mov	word ptr es:[HEAP_END_SEG], cx		; 0015
		mov	word ptr es:[12h], cx		; 001A: unnamed
		sub	cx, ax		; 001F: halfway between DGROUP_END and the top
		shr	cx, 1		; 0021
		add	cx, bx		; 0023
		mov	word ptr es:[16h], cx		; 0025: unnamed
		mov	word ptr es:[1Ah], cx		; 002A: unnamed
		mov	word ptr es:[PROGRAM_PSP], ds		; 002F
		mov	word ptr es:[_PSP], ds		; 0034
		mov	cx, word ptr ds:[PSP_ENVIRONMENT]		; 0039
		mov	word ptr es:[ENVIRONMENT_SEG], cx		; 003D
		mov	di, sp		; 0042
		mov	si, PSP_TAIL		; 0044
		mov	ch, 0		; 0047
		mov	cl, byte ptr ds:[PSP_TAIL_LENGTH]		; 0049
		mov	ax, cx		; 004D
		sub	di, cx		; 004F: room for the tail below SP, word aligned
		dec	di		; 0051
		and	di, 0FFFEh		; 0052
		mov	sp, di		; 0055
		push	ss		; 0057
		pop	es		; 0058
		cld		; 0059
		rep movsb		; 005A
		mov	bp, di		; 005C: BP = the end of the copy
		mov	ds, dx		; 005E
		mov	es, dx		; 0060
		push	ax		; 0062
		xor	ax, ax		; 0063
		mov	cx, offset DGROUP:BSS_CLEAR_END		; 0065
		mov	di, offset DGROUP:BSS_START		; 0068
		sub	cx, di		; 006B
		rep stosb		; 006D
		pop	cx		; 006F
		mov	bx, 1		; 0070: argc: argv[0] counts
		push	ax		; 0073: argv[argc] = far 0
		push	ax		; 0074
		mov	byte ptr [bp], al		; 0075: end the last argument
		jcxz	@@tail_done		; 0078
@@scan_back:
		dec	bp		; 007A
		cmp	byte ptr [bp], ' '		; 007B
		je	@@blank		; 007F
		cmp	byte ptr [bp], 9		; 0081: tab
		je	@@blank		; 0085
		mov	ah, 1		; 0087: AH = 1: inside an argument
		jmp	short @@next_char		; 0089
@@blank:
		or	ah, ah		; 008B
		mov	byte ptr [bp], al		; 008D: end the argument before this blank
		je	@@next_char		; 0090
		inc	bp		; 0092: push the argument that starts after it
		push	ss		; 0093
		push	bp		; 0094
		dec	bp		; 0095
		inc	bx		; 0096
		xor	ax, ax		; 0097
@@next_char:
		loop	@@scan_back		; 0099
@@tail_done:
		or	ah, ah		; 009B
		je	@@push_argv0		; 009D
		inc	bx		; 009F: the first argument
		push	ss		; 00A0
		push	bp		; 00A1
@@push_argv0:
		push	ss		; 00A2: argv[0] = the tail (1.01: no DOS 3 program path)
		push	bp		; 00A3
		mov	ax, sp		; 00A4: argv
		push	ss		; 00A6
		push	ax		; 00A7
		push	bx		; 00A8: argc
		xor	bp, bp		; 00A9: 1.01: SS is DGROUP already, no stack move or clear
		call	far ptr COMPILER_MAIN_ENTRY		; 00AB
		push	ax		; 00B0: status, for C0_TERMINATE
		push	ax		; 00B1
		push	ax		; 00B2

; ---------------------------------------------------------------------------
; 00B3 C0_TERMINATE(status): far pascal (pascal EXIT; also the fall-through from
; BCC_START with the status pushed three times).  1.01: first puts back the INT 18h
; vector that main saved in SAVED_INT18_VECTOR (when it is not 0), since main points
; INT 18h at C0_INT_DISPATCH_HANDLER.  Ends the program with DOS function 4Ch and the
; status's low byte.  Does not return.
C0_TERMINATE:
		mov	ax, word ptr ds:SAVED_INT18_VECTOR		; 00B3
		or	ax, word ptr ds:SAVED_INT18_VECTOR+2		; 00B6
		je	@@exit		; 00BA
		lds	dx, dword ptr ds:SAVED_INT18_VECTOR		; 00BC
		mov	ax, 2518h		; 00C0: set the INT 18h vector
		int	21h		; 00C3
@@exit:
		mov	bp, sp		; 00C5
		mov	al, byte ptr [bp+4]		; 00C7
		mov	ah, 4Ch		; 00CA
		int	21h		; 00CC

; ---------------------------------------------------------------------------
; 00CE 1.01: the overlay manager's fatal errors, printed with DOS function 9 ('$'
; ends them).  C0_OVERLAY_RUNTIME_ERROR and C0_OVERLAY_INIT_ERROR (names inferred;
; no far call or jump in TCC.EXE reaches them) print theirs and exit with status 4.
OVERLAY_RUNTIME_MESSAGE	db	'OVERLAY RUNTIME ERROR',13,10,'$'	; 00CE
OVERLAY_INIT_MESSAGE	db	'OVERLAY INITIALIZATION ERROR',13,10,'$'	; 00E6
C0_OVERLAY_RUNTIME_ERROR:
		mov	dx, offset OVERLAY_RUNTIME_MESSAGE		; 0105
OVERLAY_PRINT_EXIT:			; (name inferred)
		push	cs		; 0108
		pop	ds		; 0109
		mov	ah, 9		; 010A
		int	21h		; 010C
		mov	al, 4		; 010E
		mov	ah, 4Ch		; 0110
		int	21h		; 0112
C0_OVERLAY_INIT_ERROR:
		mov	dx, offset OVERLAY_INIT_MESSAGE		; 0114
		jmp	short OVERLAY_PRINT_EXIT		; 0117

; ---------------------------------------------------------------------------
; 0119 C0_INT_DISPATCH_HANDLER: an interrupt handler (main installs it as INT 18h).
; The INT instruction is followed by a byte n; the handler skips it in the return
; address and goes on to the near routine in HANDLER_TABLE at 023Ah-2n (n = 0 is the
; last word, n = 127 the first), as if called from after that byte with the
; interrupt's flags still on the stack.  1.01: a word is pushed first and becomes the
; routine's address; flags and BX are kept by pushf/popf around the lookup.
C0_INT_DISPATCH_HANDLER:
		push	ax		; 0119: room for the routine's address
		push	bp		; 011A
		mov	bp, sp		; 011B
		pushf		; 011D
		push	bx		; 011E
		push	es		; 011F
		les	bx, dword ptr [bp+4]		; 0120: the caller's CS:IP, at the byte
		inc	word ptr [bp+4]		; 0123: return past it
		mov	bl, byte ptr es:[bx]		; 0126
		mov	bh, 0		; 0129
		shl	bx, 1		; 012B
		pop	es		; 012D
		neg	bx		; 012E
		mov	bx, word ptr cs:[bx+offset HANDLER_TABLE+0FEh]		; 012F: the routine for the byte
		mov	word ptr [bp+2], bx		; 0135: it is the near return address
		pop	bx		; 0138
		popf		; 0139
		pop	bp		; 013A
		ret		; 013B
HANDLER_TABLE	label	word		; 013C: 128 words filled at run time; the handler at
					; 0119 indexes them down from 023Ah
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		dw	9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h,9090h
		retf		; 023C: OVR_HEAP_HOOK's default
		int	40h		; 023D
		retf		; 023F
OVERLAY_ERROR	db	'Runtime overlay error',13,10	; 0240

; ---------------------------------------------------------------------------
; 0257 _abort: reached by jmp far, AX = the error code (the overlay manager's 0F00xh).  Puts the
; code in HEAP_STATUS, tells the heap's hook (HEAP_HOOK_CALLSITE(2, code), pascal),
; writes "Runtime overlay error" on stderr and exits with status 4 through
; C0_TERMINATE.  Borland's _abort writes "Abnormal program termination" and exits
; with 3.
_abort:
		mov	bx,DGROUP		; 0257
		mov	ds, bx		; 025A
		mov	word ptr ds:HEAP_STATUS, ax		; 025C
		mov	bx, 2		; 025F
		push	bx		; 0262
		push	ax		; 0263
		call	dword ptr ds:HEAP_HOOK_CALLSITE		; 0264: HEAP_HOOK_CALLSITE(2, code)
		mov	cx, 17h		; 0268
		mov	dx, offset OVERLAY_ERROR		; 026B
		push	cs		; 026E
		pop	ds		; 026F
		mov	ah, 40h		; 0270: write to stderr
		mov	bx, 2		; 0272
		int	21h		; 0275
		mov	ax, 4		; 0277
		push	ax		; 027A
		mov	ax,DGROUP		; 027B
		mov	ds, ax		; 027E
		nosmart
		call	far ptr C0_TERMINATE
		smart		; 0280

CODE0		ends
		end
