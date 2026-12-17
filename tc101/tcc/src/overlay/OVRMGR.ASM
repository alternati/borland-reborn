; /* target: seg002_RG2CEND */
; /* opts: /ml */
;
; TCC.EXE's seg002:3F3B..48EA (file 53CB); the address comments are offsets in seg002.
; 1.01: RH_DOS_DUP, 2.0's head of this file, is a module of its own in 1.01 (HPDOSDUP.ASM,
; after HPDOSCLS).  The manager's data in __OVRGROUP's segment is laid out differently (its
; own words first, from 0; the segment table at 1B0h); __OVRINIT sets the memory limit to
; the largest overlay in paragraphs (2.0: in bytes), and OVR_INIT_SEGMENTS leaves an overlay
; that is not set up linked in.
;
; Hand-written assembly: the overlay manager (Borland's VROOMM, OVERLAY.LIB-like; the
; publics __OVRINIT, __OVRGROUP and __OvrPrepare keep Borland's names).
;
; name: 2.0's BCCX.OVY carries a protected-mode port of this file,
; bc20/xloader/src/ovy/bccx/M00_06.ASM, with its data named in OVRDATA.INC there.  The
; routine names, local labels and most comments here are taken from it.  Where the real-mode
; code differs, the comments say so.  The port works with selectors and linear addresses,
; locks descriptors and faults on not-present segments.  This file works with paragraphs: an
; overlay header is a segment of its own (no XOR 8), its code goes into a block of the far
; heap whose paragraph before it names the header (BLOCK_OWNER), and a call to an unloaded
; overlay always goes through INT 3Fh. Names marked (inferred) below are not in the port.
;
; Overlay code lives in the far heap: each overlay header gets a heap block with no
; memory (ALLOC_BANK5_NODE), and the heap calls OVR_HEAP_EVENT to load, discard or
; move the code.  An entry of an unloaded overlay is "int 3Fh, offset"; the trap
; handler has the heap load the code and rewrites the entries as "jmp far".
;
;   3F3B  __OVRGROUP (the manager's data segment), HEAP_PROGRAM_DS, PATH_PREFIX,
;         PROGRAM_LOAD_SEGMENT
;   3F46  __OVRINIT              open the overlay file, find the FBOV header, set up
;                                the overlays and the memory limit
;   406E  OVR_TOGGLE_TRAP        swap the INT 3Fh vector, open/close the file
;   40C3  OVR_SHUTDOWN
;   40DB  OVR_OPEN_BY_NAME, 40E7 OVR_OPEN_IN_EXE_DIR, 4127 OVR_OPEN_ALONG_PATH,
;   4184  OVR_COPY_NAME_AND_OPEN, 41AA OVR_READ_HEADER
;   41B8  OVR_INIT_SEGMENTS      a heap block for each overlay
;   4288  OVR_READ_AT_OFFSET     read a run of overlays to a segment
;   4314  __OvrPrepare           fix up a loaded overlay and patch its entries
;   4371  LINEAR_TO_PARAGRAPHS   (not called)
;   437E  OVR_LOAD_OVERLAY_FAR, 4389 OVR_SEEK_AND_READ
;   43CA  OVR_RELOCATE_LOADED, 43D7 OVR_RELOCATE, 4407 OVR_FIX_THUNK
;   4467  OVR_LOAD_SEGMENT       read and fix up an overlay
;   4495  OVR_TRAP_HANDLER       INT 3Fh: a call to an overlay not loaded
;   44FE  OVR_MAKE_RESIDENT, 453B OVR_PRELOAD_SEGMENT
;   4579  OVR_PATCH_TRAPS, 45B8 OVR_UNPATCH_TRAPS   entries to jmp far / back to int 3Fh
;   45EB  OVR_FIX_RETURNS, 45F7 OVR_SCAN_RETURNS    return frames on the stack
;   461D  OVR_SPACE_LEFT, 4639 OVR_CODE_PARAGRAPHS, 4645 OVR_LOAD_PARAGRAPHS
;         (sizes; not called)
;   465D  OVR_SEGMENT_TO_STUB    the header of a loaded overlay's segment
;   4694  C45_SETJUMP            overlay-aware setjmp
;   46C5  C45_LONGJUMP           overlay-aware longjmp
;   47D5  OVR_HEAP_EVENT         the heap's callback, dispatching through the word
;         table OVR_EVENT_HANDLERS (ds:66h): 47FB OVR_EVENT_LOAD, 487F
;         OVR_EVENT_DISCARD, 4899 OVR_EVENT_SET_ADDRESS, 48A2 OVR_EVENT_MOVED
;   48D2  OVR_IMAGE_SIZE         overlay image size
;
; Bytes kept as db: call word ptr [bx+66h] at 47EC has a 16-bit displacement, which TASM
; never emits for a small constant (no fixup in the baseline).
;
; The offsets below are plain numbers, so "ds:[NAME]" assembles exactly as "ds:[number]"
; did.

; ---- __OVRGROUP's segment (BCC_SEG_46, _OVERLAY_ in tools/modlink.py), reached as DS ----
OVR_FIXUP_BUFFER	equ	0060h	; word: a heap block (a segment here) for an overlay's
					; fixups when its code and fixups do not fit one segment
OVR_TRAP_VECTOR		equ	0062h	; dword: the INT 3Fh handler not installed now (in the
					; image OVR_TRAP_HANDLER; the old vector while ours is in)
OVR_EVENT_HANDLERS	equ	0066h	; words: near handler for each heap event, by event-1:
					; 1 and 4 discard, 2 load, 3 moved, 5 set address,
					; 6 back to INT 3Fh, 7 to jmp far (OVR_HEAP_EVENT)
OVR_HEAP_HOOK		equ	00D0h	; dword: a far routine told about loads and calls of
					; overlays (AX = -1, 0, 1 or 8; BX = an offset or -1);
					; in the image C0's retf at 0000:0280
OVR_FILE_NAME		equ	00DAh	; the overlay file's path, as it was found
OVR_OPEN_NAME		equ	009Ah	; OVR_FILE_NAME as OVR_TOGGLE_TRAP and OVR_COPY_NAME_AND_OPEN pass it to RH_DOS_OPEN: TCC_SEG_48:9Ah, the same bytes as __OVRGROUP:0DAh
OVR_TRAP_INSN		equ	0000h	; word: the "int 3Fh" an unloaded entry starts with
					; (0CDh, then the number; TLINK writes it, __OVRTRAP__);
					; 0 if there are no overlays
OVR_TRAP_NUMBER		equ	0001h	; byte: the interrupt number in it
OVR_DATA_OFFSET		equ	0004h	; dword: the file offset of the overlay data (FBOV)
OVR_MAX_SIZE		equ	000Ah	; word: the paragraphs of the largest overlay block,
					; plus 2 (the port keeps bytes)
OVR_AREA_BASE		equ	0010h	; word: the base the size routines measure from
OVR_DISABLED		equ	0012h	; word: not 0: __OVRINIT does nothing
OVR_HEAP_START		equ	0014h	; word: the heap's first segment (__OVRINIT's start_seg;
					; the port's OVR_STUB_FIRST)
OVR_HEAP_END		equ	0016h	; word: the segment past the heap (end_seg; the port's
					; OVR_STUB_LIMIT)
OVR_FILE_HANDLE		equ	0018h	; word: the open overlay file, 0 when it is closed
OVR_CURRENT_HEADER	equ	001Ch	; word: the header OVR_READ_AT_OFFSET reads for
OVR_SEGMENT_TABLE	equ	01B0h	; TLINK's segment table, SEGTAB_SIZE bytes per segment
OVR_SEGMENT_TABLE_END	equ	0770h

; ---- an entry of OVR_SEGMENT_TABLE ----
SEGTAB_SEGMENT		equ	0	; word: the segment (an overlay's: its header) (the
					; port's SEGTAB_SELECTOR)
SEGTAB_MAX_OFFSET	equ	2	; word: probably TLINK's maxoff, the segment's size;
					; an entry with 0 here is skipped
SEGTAB_FLAGS		equ	4	; word: SEGTAB_OVERLAY
SEGTAB_OVERLAY		equ	02h	; the segment is an overlay
SEGTAB_SIZE		equ	8

; ---- an overlay header (the stub segment TLINK writes for each overlay), reached as ES ----
OVH_TRAP		equ	0000h	; word: int 3Fh, the same as OVR_TRAP_INSN
OVH_RETURN_LIST		equ	0002h	; word: while the code is out, the real return offset
					; of the first stack frame sent to this header
OVH_FILE_POS		equ	0004h	; dword: where the code is in the file
OVH_CODE_SIZE		equ	0008h	; word: bytes of code
OVH_FIXUP_SIZE		equ	000Ah	; word: bytes of fixups after the code
OVH_ENTRY_COUNT		equ	000Ch	; word: entries at OVH_ENTRIES
OVH_HANDLE		equ	000Eh	; word: the heap handle of the code block (its segment
					; while it has memory)
OVH_LOADED		equ	0010h	; word: the code's segment while it is loaded, else 0
OVH_NEXT		equ	0012h	; word: the next header in the list
OVH_LOADER		equ	0018h	; word: near routine that loads it (OVR_LOAD_SEGMENT)
OVH_FLAGS		equ	001Ah	; byte: 0FFh = not set up; OVH_WAS_UNLOADED
OVH_WAS_UNLOADED	equ	08h	; set while it is made resident from unloaded
OVH_CHAIN		equ	001Ch	; word: the next header OVR_READ_AT_OFFSET read with
					; this one, 0 after the last
OVH_ENTRIES		equ	0020h	; 5 bytes each: "int 3Fh, offset, 0" while the code is
					; out, "jmp far offset:segment" while it is in
OVH_ENTRY_SIZE		equ	5

; ---- the paragraph before a heap block (inferred; the port has no such word) ----
BLOCK_OWNER		equ	000Ch	; word: the overlay header the block's code belongs to
					; (inferred)

; ---- elsewhere ----
SEGTABLE_OVR_NAME	equ	05C0h	; __SEGTABLE__:5C0h, the overlay file name __OVRINIT
					; uses when it is given none
ENVIRONMENT_SEG		equ	001Eh	; DGROUP word: the environment's segment
PROGRAM_PSP		equ	001Ch	; DGROUP word: the PSP's segment
DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
		extrn	OVERLAY_DATA_SIZE:word	; DS:06AC: the overlay data size, from the FBOV header (inferred)
_DATA		ends
_BSS		segment word public 'BSS'
_BSS		ends
		extrn	BCC_SEG_46:far
		extrn	BCC_SEG_47:far
		extrn	TCC_SEG_48:far	; seg048 (0718), 40h into __OVRGROUP's segment
		extrn	__SEGTABLE__:far
		extrn	_abort:far
		extrn	C31_SET_MEMORY_LIMIT:far
		extrn	ALLOC_BANK5_NODE:far
		extrn	POOL_INIT:far
		extrn	HEAP_MODE_SET_BIT13:far
		extrn	HANDLE_ITEM_POINTER:far
		.186
		locals
CODE2		segment byte public 'CODE'
		assume	cs:CODE2
		extrn	RH_DOS_CLOSE:near
		extrn	RH_DOS_SEEK:near
		extrn	RH_DOS_OPEN:near
		extrn	RH_DOS_READ:near
		extrn	RESIZE_HANDLE_BLOCK_NEAR:near
		public	__OVRINIT
		public	OVR_SHUTDOWN
		public	OVR_READ_AT_OFFSET
		public	__OvrPrepare
		public	C45_SETJUMP
		public	C45_LONGJUMP
		public	HEAP_PROGRAM_DS
		public	__OVRGROUP

__OVRGROUP	dw	seg BCC_SEG_46		; 3F3B: the overlay manager's data segment
HEAP_PROGRAM_DS	dw	DGROUP		; 3F3D: the program's DS (DGROUP)
PATH_PREFIX	db	'PATH='		; 3F3F
PROGRAM_LOAD_SEGMENT	dw	0		; 3F44: the program's load segment (PSP+10h)

; ---------------------------------------------------------------------------
; 3F46 __OVRINIT(start_seg, end_seg, name): far pascal (RHINIT.C's INIT_HEAP).
; start_seg..end_seg is the far heap, name a far pointer to the overlay file's
; name (0: SEGTABLE_OVR_NAME).  Does nothing if the manager is disabled or there
; are no overlays.  Opens the file (from the directory of argv[0], by its name as
; given, then along the PATH), finds the overlay data: past the MZ image, the chain
; of blocks up to the 'FBOV' one.  Keeps its offset and size, closes the file and
; installs the INT 3Fh handler (which opens it again), sets up the overlays and
; sets the heap's memory limit to the largest overlay block (the port: three
; times that, and it also knows YO files).  Returns 0, -1 (file trouble or not
; enough memory), -2 (no file), -3 (cannot read) or -4 (no overlay data).
; [bp-14h]: the header buffer.
__OVRINIT:
		push	bp		; 3F46
		mov	bp, sp		; 3F47
		sub	sp, 14h		; 3F49
		push	ds		; 3F4C
		mov	ds, word ptr cs:__OVRGROUP		; 3F4D
		push	si		; 3F52
		push	di		; 3F53
		cmp	word ptr ds:[OVR_DISABLED], 0		; 3F54
		je	@@enabled		; 3F59
		jmp	@@ok		; 3F5B
@@enabled:
		cld		; 3F5E
		cmp	word ptr ds:[OVR_TRAP_INSN], 0		; 3F5F
		jne	@@have_overlays		; 3F64
		jmp	@@ok		; 3F66
@@have_overlays:
		call	OVR_OPEN_IN_EXE_DIR		; 3F69
		jae	@@opened		; 3F6C
		mov	ax, word ptr [bp+6]		; 3F6E
		or	ax, word ptr [bp+8]		; 3F71
		jne	@@have_name		; 3F74
		mov	word ptr [bp+6], SEGTABLE_OVR_NAME		; 3F76
		mov	word ptr [bp+8],seg __SEGTABLE__		; 3F7B
@@have_name:
		call	OVR_OPEN_BY_NAME		; 3F80
		jae	@@opened		; 3F83
		call	OVR_OPEN_ALONG_PATH		; 3F85
		jae	@@opened		; 3F88
		mov	ax, 0FFFEh		; 3F8A: no file
		jmp	@@return		; 3F8D
@@close_fail:
		push	word ptr ds:[OVR_FILE_HANDLE]		; 3F90
		call	RH_DOS_CLOSE		; 3F94
		mov	ax, 0FFFFh		; 3F97
		jmp	@@return		; 3F9A
@@opened:
		mov	bx, ax		; 3F9D
		mov	word ptr ds:[OVR_FILE_HANDLE], bx		; 3F9F
		mov	cx, 14h		; 3FA3
		call	OVR_READ_HEADER		; 3FA6
		mov	cx, 0FFFDh		; 3FA9
		jb	@@close_fail		; 3FAC
		xor	ax, ax		; 3FAE
		xor	dx, dx		; 3FB0
		cmp	word ptr [bp-14h], 5A4Dh		; 3FB2: 'MZ'
		je	@@mz		; 3FB7
		mov	cx, 0FFFCh		; 3FB9
		jmp	@@close_fail		; 3FBC
@@mz:
		mov	ax, word ptr [bp-10h]		; 3FBE: pages
		mov	cx, word ptr [bp-12h]		; 3FC1: bytes in the last page
		jcxz	@@whole_pages		; 3FC4
		dec	ax		; 3FC6
@@whole_pages:
		mov	dx, 200h		; 3FC7
		mul	dx		; 3FCA
		add	ax, cx		; 3FCC
@@next_block:
		push	dx		; 3FCE: DX:AX = the next block
		push	ax		; 3FCF
		push	word ptr ds:[OVR_FILE_HANDLE]		; 3FD0
		push	dx		; 3FD4
		push	ax		; 3FD5
		xor	ax, ax		; 3FD6
		push	ax		; 3FD8
		call	RH_DOS_SEEK		; 3FD9
		mov	cx, 10h		; 3FDC
		call	OVR_READ_HEADER		; 3FDF
		pop	ax		; 3FE2
		pop	dx		; 3FE3
		mov	cx, 0FFFDh		; 3FE4
		jb	@@close_fail		; 3FE7
		add	ax, 10h		; 3FE9
		adc	dx, 0		; 3FEC
		cmp	word ptr [bp-14h], 4246h		; 3FEF: 'FB'
		mov	cx, 0FFFCh		; 3FF4
		jne	@@close_fail		; 3FF7
		cmp	word ptr [bp-12h], 564Fh		; 3FF9: 'OV'
		je	@@found		; 3FFE
		add	ax, word ptr [bp-10h]		; 4000: skip this block
		adc	dx, word ptr [bp-0Eh]		; 4003
		jmp	@@next_block		; 4006
@@found:
		mov	word ptr ds:[OVR_DATA_OFFSET], ax		; 4008
		mov	word ptr ds:[OVR_DATA_OFFSET+2], dx		; 400B
		mov	es, word ptr cs:HEAP_PROGRAM_DS		; 400F
		mov	ax, word ptr [bp-10h]		; 4014
		mov	word ptr es:OVERLAY_DATA_SIZE, ax		; 4017
		mov	ax, word ptr [bp-0Eh]		; 401B
		mov	word ptr es:OVERLAY_DATA_SIZE+2, ax		; 401E
		push	word ptr ds:[OVR_FILE_HANDLE]		; 4022
		call	RH_DOS_CLOSE		; 4026
		mov	word ptr ds:[OVR_FILE_HANDLE], 0		; 4029
		nosmart
		call	far ptr OVR_TOGGLE_TRAP
		smart		; 402F
		mov	ax, word ptr [bp+0Ch]		; 4034
		mov	word ptr ds:[OVR_HEAP_START], ax		; 4037
		mov	ax, word ptr [bp+0Ah]		; 403A
		mov	word ptr ds:[OVR_HEAP_END], ax		; 403D
		call	OVR_INIT_SEGMENTS		; 4040
		or	ax, ax		; 4043
		jne	@@return		; 4045
		xor	di, di		; 1.01: the largest block in paragraphs, not bytes
		push	di
		mov	si, word ptr ds:[OVR_MAX_SIZE]
		push	si
		call	far ptr C31_SET_MEMORY_LIMIT		; 404F
		cmp	dx, di		; 4054
		jb	@@no_memory		; 4056
		ja	@@ok		; 4058
		cmp	ax, si		; 405A
		jae	@@ok		; 405C
@@no_memory:
		mov	ax, 0FFFFh		; 405E
		jmp	short @@return		; 4061
@@ok:
		xor	ax, ax		; 4063
@@return:
		pop	di		; 4065
		pop	si		; 4066
		pop	ds		; 4067
		mov	sp, bp		; 4068
		pop	bp		; 406A
		retf	8		; 406B

; ---------------------------------------------------------------------------
; 406E OVR_TOGGLE_TRAP: far, no arguments (called far from this segment).
; Swaps the INT 3Fh vector with OVR_TRAP_VECTOR, then closes the overlay file if it
; is open, else opens it (OVR_FILE_NAME, read-only).  So the first call installs
; the trap handler and opens the file, the second undoes both.
OVR_TOGGLE_TRAP:
		push	bp		; 406E
		mov	bp, sp		; 406F
		push	ds		; 4071
		mov	ds, word ptr cs:__OVRGROUP		; 4072
		mov	al, byte ptr ds:[OVR_TRAP_NUMBER]		; 4077
		mov	ah, 35h		; 407A
		int	21h		; 407C
		push	es		; 407E
		push	bx		; 407F
		push	ds		; 4080
		mov	al, byte ptr ds:[OVR_TRAP_NUMBER]		; 4081
		mov	dx, word ptr ds:[OVR_TRAP_VECTOR]		; 4084
		mov	ds, word ptr ds:[OVR_TRAP_VECTOR+2]		; 4088
		mov	ah, 25h		; 408C
		int	21h		; 408E
		pop	ds		; 4090
		pop	word ptr ds:[OVR_TRAP_VECTOR]		; 4091
		pop	word ptr ds:[OVR_TRAP_VECTOR+2]		; 4095
		cmp	word ptr ds:[OVR_FILE_HANDLE], 0		; 4099
		je	@@open		; 409E
		push	word ptr ds:[OVR_FILE_HANDLE]		; 40A0
		call	RH_DOS_CLOSE		; 40A4
		mov	word ptr ds:[OVR_FILE_HANDLE], 0		; 40A7
		jmp	short @@done		; 40AD
@@open:
		mov	ax,seg TCC_SEG_48		; 40AF
		push	ax		; 40B2
		mov	ax, OVR_OPEN_NAME		; 40B3
		push	ax		; 40B6
		xor	ax, ax		; 40B7
		push	ax		; 40B9
		call	RH_DOS_OPEN		; 40BA
		mov	word ptr ds:[OVR_FILE_HANDLE], ax		; 40BD
@@done:
		pop	ds		; 40C0
		pop	bp		; 40C1
		retf		; 40C2

; ---------------------------------------------------------------------------
; 40C3 OVR_SHUTDOWN: far, no arguments (HPSHUTDN.C).  Takes the trap handler out and
; closes the file, if __OVRINIT put them in.
OVR_SHUTDOWN:
		push	bp		; 40C3
		mov	bp, sp		; 40C4
		push	ds		; 40C6
		mov	ds, word ptr cs:__OVRGROUP		; 40C7
		cmp	word ptr ds:[OVR_FILE_HANDLE], 0		; 40CC
		je	@@done		; 40D1
		nosmart
		call	far ptr OVR_TOGGLE_TRAP
		smart		; 40D3
@@done:
		pop	ds		; 40D8
		pop	bp		; 40D9
		retf		; 40DA

; ---------------------------------------------------------------------------
; 40DB OVR_OPEN_BY_NAME: near, in __OVRINIT's frame.  Opens the name argument as
; it is.  Returns the handle in AX, or carry set.
OVR_OPEN_BY_NAME:
		push	ds		; 40DB
		nosmart
		lea	di, ds:[OVR_FILE_NAME]		; 40DC
		smart
		push	ds		; 40E0
		pop	es		; 40E1
		call	OVR_COPY_NAME_AND_OPEN		; 40E2
		pop	ds		; 40E5
		ret		; 40E6

; ---------------------------------------------------------------------------
; 40E7 OVR_OPEN_IN_EXE_DIR: near, in __OVRINIT's frame.  Under DOS 3 or later,
; takes the program's path from after its environment, keeps its directory and
; opens the name argument there.  Returns the handle in AX, or carry set (also
; under DOS 2, with AL from function 30h).
OVR_OPEN_IN_EXE_DIR:
		mov	ah, 30h		; 40E7
		int	21h		; 40E9
		cmp	al, 3		; 40EB
		jb	@@done		; 40ED
		push	ds		; 40EF
		mov	ax,DGROUP		; 40F0
		mov	ds, ax		; 40F3
		mov	ds, word ptr ds:[ENVIRONMENT_SEG]		; 40F5
		xor	si, si		; 40F9
		cld		; 40FB
@@skip_variable:
		lodsb		; 40FC: to the empty string at the end
		or	al, al		; 40FD
		jne	@@skip_variable		; 40FF
		lodsb		; 4101
		or	al, al		; 4102
		jne	@@skip_variable		; 4104
		lodsw		; 4106: the string count
		nosmart
		lea	di, ds:[OVR_FILE_NAME]		; 4107
		smart
		mov	ax,seg BCC_SEG_46		; 410B
		mov	es, ax		; 410E
		mov	bx, di		; 4110
@@copy_path:
		lodsb		; 4112
		stosb		; 4113
		or	al, al		; 4114
		je	@@end_of_path		; 4116
		cmp	al, '\'		; 4118
		jne	@@copy_path		; 411A
		mov	bx, di		; 411C: after the last backslash
		jmp	@@copy_path		; 411E
@@end_of_path:
		mov	di, bx		; 4120
		call	OVR_COPY_NAME_AND_OPEN		; 4122
		pop	ds		; 4125
@@done:
		ret		; 4126

; ---------------------------------------------------------------------------
; 4127 OVR_OPEN_ALONG_PATH: near, in __OVRINIT's frame.  Finds PATH= in the
; environment and tries the name argument in each of its directories.  Returns the
; handle in AX, or carry set.
OVR_OPEN_ALONG_PATH:
		push	ds		; 4127
		mov	ax,DGROUP		; 4128
		mov	ds, ax		; 412B
		mov	ds, word ptr ds:[ENVIRONMENT_SEG]		; 412D
		xor	si, si		; 4131
@@compare:
		mov	di, offset PATH_PREFIX		; 4133
		push	cs		; 4136
		pop	es		; 4137
		mov	cx, 5		; 4138
		cld		; 413B
		repe cmpsb		; 413C
		je	@@next_dir		; 413E
		dec	si		; 4140
@@skip_variable:
		lodsb		; 4141
		or	al, al		; 4142
		jne	@@skip_variable		; 4144
		cmp	al, byte ptr [si]		; 4146: the empty string: no PATH
		jne	@@compare		; 4148
@@fail:
		pop	ds		; 414A
		stc		; 414B
		ret		; 414C
@@next_dir:
		cmp	byte ptr [si], 0		; 414D
		je	@@fail		; 4150
		nosmart
		lea	di, ds:[OVR_FILE_NAME]		; 4152
		smart
		mov	ax,seg BCC_SEG_46		; 4156
		mov	es, ax		; 4159
		xor	al, al		; 415B
@@copy_dir:
		mov	ah, al		; 415D
		lodsb		; 415F
		or	al, al		; 4160
		je	@@last_dir		; 4162
		cmp	al, ';'		; 48D0
		je	@@end_of_dir		; 4166
		stosb		; 4168
		jmp	@@copy_dir		; 4169
@@last_dir:
		dec	si		; 416B
@@end_of_dir:
		cmp	ah, ':'		; 416C
		je	@@try		; 416F
		cmp	ah, '\'		; 4171
		je	@@try		; 4174
		mov	al, '\'		; 4176
		stosb		; 4178
@@try:
		push	ds		; 4179
		push	si		; 417A
		call	OVR_COPY_NAME_AND_OPEN		; 417B
		pop	si		; 417E
		pop	ds		; 417F
		jb	@@next_dir		; 4180
		pop	ds		; 4182
		ret		; 4183

; ---------------------------------------------------------------------------
; 4184 OVR_COPY_NAME_AND_OPEN: near, in __OVRINIT's frame.  Appends the name
; argument (up to 12 characters) at ES:DI, then opens OVR_FILE_NAME read-only.
; Returns the handle in AX, or carry set.
OVR_COPY_NAME_AND_OPEN:
		lds	si, dword ptr [bp+6]		; 4184
		mov	ax, ds		; 4187
		or	ax, si		; 4189
		je	@@open		; 418B
		mov	cx, 0Ch		; 418D
@@copy:
		lodsb		; 4190
		stosb		; 4191
		or	al, al		; 4192
		je	@@open		; 4194
		loop	@@copy		; 4196
		sub	al, al		; 4198
		stosb		; 419A
@@open:
		mov	ax,seg TCC_SEG_48		; 419B
		push	ax		; 419E
		mov	ax, OVR_OPEN_NAME		; 419F
		push	ax		; 41A2
		xor	ax, ax		; 41A3
		push	ax		; 41A5
		call	RH_DOS_OPEN		; 41A6
		ret		; 41A9

; ---------------------------------------------------------------------------
; 41AA OVR_READ_HEADER: near, in __OVRINIT's frame.  Reads CX bytes of the
; overlay file into the header buffer at [bp-14h].  Carry set on error.
OVR_READ_HEADER:
		push	word ptr ds:[OVR_FILE_HANDLE]		; 41AA
		push	ss		; 41AE
		nosmart
		lea	ax, [bp-14h]		; 41AF
		smart
		push	ax		; 41B2
		push	cx		; 41B3
		call	RH_DOS_READ		; 41B4
		ret		; 41B7

; ---------------------------------------------------------------------------
; 41B8 OVR_INIT_SEGMENTS: near, DS = __OVRGROUP.  Notes the program's load segment
; (PSP+10h) in PROGRAM_LOAD_SEGMENT.  For each overlay in TLINK's segment table:
; links its header into the list that starts at BCC_SEG_47, makes its file position
; absolute, sets OVR_LOAD_SEGMENT as its loader and makes a heap block for it with
; no memory yet (ALLOC_BANK5_NODE, handle at OVH_HANDLE, callback OVR_HEAP_EVENT), of
; its code and fixups, or its code alone when both do not fit 64K.  A header marked
; 0FFh is unlinked again and gets no block (the port gives it one).  Sets
; OVR_MAX_SIZE to the largest block in paragraphs plus 2 and makes the fixup buffer
; (POOL_INIT) for the largest separate fixups.  Unlike the port it does not tell
; OVR_HEAP_HOOK and leaves the entries as int 3Fh.
; Returns AX = 0; stops the program (abort, 0F000h) if a block cannot be made.
OVR_INIT_SEGMENTS:
		mov	ax,DGROUP		; 41B8
		mov	es, ax		; 41BB
		mov	ax, word ptr es:[PROGRAM_PSP]		; 41BD
		add	ax, 10h		; 41C1
		mov	word ptr cs:PROGRAM_LOAD_SEGMENT, ax		; 41C4: the PSP is 10h paragraphs below the image
		mov	ax,seg BCC_SEG_47		; 41C8
		mov	es, ax		; 41CB
		xor	bx, bx		; 41CD: the largest block
		xor	di, di		; 41CF: the largest separate fixups
		nosmart
		lea	si, ds:[OVR_SEGMENT_TABLE]		; 41D1
		smart
@@entry:
		test	word ptr [si+SEGTAB_FLAGS], SEGTAB_OVERLAY		; 41D5
		je	@@skip		; 41DA
		cmp	word ptr [si+SEGTAB_MAX_OFFSET], 0		; 41DC
		jne	@@overlay		; 41E0
@@skip:
		jmp	@@next		; 41E2
@@overlay:
		mov	ax, word ptr [si]		; 41E5: SEGTAB_SEGMENT: the header
		push	es		; 41E7
		mov	word ptr es:[OVH_NEXT], ax		; 41E8: link it after the previous header
		mov	es, ax		; 41EC
		cmp	byte ptr es:[OVH_FLAGS], 0FFh		; 41EE
		jne	@@set_up		; 41F4
		pop	es		; 41F6 (1.01: left linked)
		jmp	@@next		; 41F7
@@set_up:
		pop	ax		; 41FA
		mov	word ptr es:[OVH_LOADER], offset OVR_LOAD_SEGMENT		; 41FB
		mov	ax, word ptr ds:[OVR_DATA_OFFSET]		; 4202
		mov	dx, word ptr ds:[OVR_DATA_OFFSET+2]		; 4205
		add	word ptr es:[OVH_FILE_POS], ax		; 4209
		adc	word ptr es:[OVH_FILE_POS+2], dx		; 420E
		mov	dx, word ptr es:[OVH_CODE_SIZE]		; 4213
		add	dx, word ptr es:[OVH_FIXUP_SIZE]		; 4218
		jae	@@size_known		; 421D
		mov	dx, word ptr es:[OVH_CODE_SIZE]		; 421F: fixups apart
		cmp	di, word ptr es:[OVH_FIXUP_SIZE]		; 4224
		jae	@@size_known		; 4229
		mov	di, word ptr es:[OVH_FIXUP_SIZE]		; 422B
@@size_known:
		cmp	bx, dx		; 4230
		jae	@@not_larger		; 4232
		mov	bx, dx		; 4234
@@not_larger:
		push	es		; 4236
		push	bx		; 4237
		push	es		; 4238
		mov	ax, OVH_HANDLE		; 4239
		push	ax		; 423C
		push	dx		; 423D
		mov	ax,CODE2		; 423E
		push	ax		; 4241
		mov	ax, offset OVR_HEAP_EVENT		; 4242
		push	ax		; 4245
		call	far ptr ALLOC_BANK5_NODE		; 4246
		pop	bx		; 424B
		pop	es		; 424C
		or	ax, ax		; 424D
		je	@@next		; 424F
		mov	ax, 0F000h		; 4251
		jmp	far ptr _abort		; 4254
@@next:
		add	si, SEGTAB_SIZE		; 4259
		cmp	si, OVR_SEGMENT_TABLE_END		; 425C
		jae	@@last		; 4260
		jmp	@@entry		; 4262
@@last:
		xor	ax, ax		; 4265
		add	bx, 0Fh		; 4267: bytes to paragraphs
		mov	cl, 4		; 426A
		shr	bx, cl		; 426C
		add	bx, 2		; 426E
		mov	word ptr ds:[OVR_MAX_SIZE], bx		; 4271
		or	di, di		; 4275
		je	@@done		; 4277
		mov	ax,seg BCC_SEG_46		; 4279
		push	ax		; 427C
		mov	ax, OVR_FIXUP_BUFFER		; 427D
		push	ax		; 4280
		push	di		; 4281
		call	far ptr POOL_INIT		; 4282
@@done:
		ret		; 4287

; ---------------------------------------------------------------------------
; 4288 OVR_READ_AT_OFFSET(header, segment, size): near pascal, segment and size
; longs of which the low words count (RHAPI.C: target, key, limit).  Reads, from
; header's file position on, the overlays that start before that position plus
; size paragraphs, into memory at segment, and chains the headers it read through
; OVH_CHAIN (the last one read gets 0).  Returns 0, or -1 if there was nothing to
; read or the read failed.  The port takes a linear address instead of the segment.
OVR_READ_AT_OFFSET:
		push	bp		; 4288
		mov	bp, sp		; 4289
		push	ds		; 428B
		mov	ds, word ptr cs:__OVRGROUP		; 428C
		push	si		; 4291
		push	di		; 4292
		mov	cx, word ptr [bp+0Ch]		; 4293: header
		mov	word ptr ds:[OVR_CURRENT_HEADER], cx		; 4296
		mov	ds, cx		; 429A
		mov	si, word ptr ds:[OVH_FILE_POS]		; 429C
		mov	di, word ptr ds:[OVH_FILE_POS+2]		; 42A0
		mov	ax, word ptr [bp+4]		; 42A4: size, paragraphs
		mov	dx, 10h		; 42A7
		mul	dx		; 42AA
		add	si, ax		; 42AC: DI:SI = the end position
		adc	di, dx		; 42AE
		xor	bx, bx		; 42B0
@@follow:
		mov	ds, cx		; 42B2
		mov	cx, word ptr ds:[OVH_NEXT]		; 42B4
		jcxz	@@last		; 42B8
		mov	es, cx		; 42BA
		mov	ax, word ptr es:[OVH_FILE_POS]		; 42BC
		mov	dx, word ptr es:[OVH_FILE_POS+2]		; 42C0
		sub	ax, si		; 42C5
		sbb	dx, di		; 42C7
		jns	@@last		; 42C9: it starts at the end or later
		mov	word ptr ds:[OVH_CHAIN], cx		; 42CB
		mov	bx, ds		; 42CF
		jmp	@@follow		; 42D1
@@last:
		or	bx, bx		; 42D3
		je	@@fail		; 42D5
		mov	si, word ptr ds:[OVH_FILE_POS]		; 42D7: read up to this one
		mov	di, word ptr ds:[OVH_FILE_POS+2]		; 42DB
		mov	ds, bx		; 42DF
		mov	word ptr ds:[OVH_CHAIN], 0		; 42E1
		mov	ds, word ptr cs:__OVRGROUP		; 42E7
		mov	ax, word ptr [bp+8]		; 42EC: the destination segment
		mov	es, word ptr ds:[OVR_CURRENT_HEADER]		; 42EF
		mov	dx, word ptr es:[OVH_FILE_POS]		; 42F3
		mov	cx, word ptr es:[OVH_FILE_POS+2]		; 42F8
		sub	si, dx		; 42FD
		sbb	di, cx		; 42FF
		call	OVR_SEEK_AND_READ		; 4301
		jae	@@ok		; 4304
@@fail:
		mov	ax, 0FFFFh		; 4306
		jmp	short @@done		; 4309
@@ok:
		xor	ax, ax		; 430B
@@done:
		pop	di		; 430D
		pop	si		; 430E
		pop	ds		; 430F
		pop	bp		; 4310
		ret	0Ah		; 4311

; ---------------------------------------------------------------------------
; 4314 __OvrPrepare: near, ES = an overlay header whose code has just been put in
; its block (RHAPI.C's ADOPT_EXTERNAL_REGIONS).  The code becomes the loaded copy
; (OVH_LOADED = OVH_HANDLE) and gets its fixups applied: they follow the code, at
; OVH_LOADED:OVH_CODE_SIZE (OVR_RELOCATE_LOADED), or as a normalized segment:offset
; when code and fixups pass 64K.  Then the entries are patched to jmp far, the block
; names its header (BLOCK_OWNER), and OVR_HEAP_HOOK is told (AX = BX = -1).
; The port locks the descriptor meanwhile and reaches the fixups through a scratch
; selector.
__OvrPrepare:
		push	ds		; 4314
		push	si		; 4315
		push	di		; 4316
		mov	ds, word ptr cs:__OVRGROUP		; 4317
		mov	di, word ptr es:[OVH_HANDLE]		; 431C
		mov	word ptr es:[OVH_LOADED], di		; 4321
		mov	cx, word ptr es:[OVH_FIXUP_SIZE]		; 4326
		jcxz	@@patch		; 432B
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 432D
		add	ax, cx		; 4331
		jae	@@fits		; 4333
		push	cx		; 4335
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 4336: fixups at segment+size/16 : size%16
		mov	si, ax		; 433A
		and	si, 0Fh		; 433C
		mov	cl, 4		; 433F
		shr	ax, cl		; 4341
		add	ax, word ptr es:[OVH_LOADED]		; 4343
		pop	cx		; 4348
		call	OVR_RELOCATE		; 4349
		jmp	short @@patch		; 434C
@@fits:
		call	OVR_RELOCATE_LOADED		; 434E
@@patch:
		call	OVR_PATCH_TRAPS		; 4351
		mov	ax, word ptr es:[OVH_LOADED]		; 4354
		dec	ax		; 4358
		mov	ds, ax		; 4359
		mov	word ptr ds:[BLOCK_OWNER], es		; 435B: the block names its header
		mov	ax, 0FFFFh		; 435F
		mov	bx, ax		; 4362
		mov	ds, word ptr cs:__OVRGROUP		; 4364
		call	dword ptr ds:[OVR_HEAP_HOOK]		; 4369
		pop	di		; 436D
		pop	si		; 436E
		pop	ds		; 436F
		ret		; 4370

; ---------------------------------------------------------------------------
; 4371 LINEAR_TO_PARAGRAPHS: near.  DX:AX, a linear address, as a paragraph number
; in AX.  Nothing calls it.
LINEAR_TO_PARAGRAPHS:
		mov	cl, 4		; 4371
		shr	ax, cl		; 4373
		ror	dx, cl		; 4375
		and	dx, 0F000h		; 4377
		or	ax, dx		; 437B
		ret		; 437D

; ---------------------------------------------------------------------------
; 437E OVR_LOAD_OVERLAY_FAR: far, ES = an overlay header.  OVR_LOAD_SEGMENT with
; DS = __OVRGROUP.  Nothing in this file calls it; its name is the one symbols.tsv
; gives it.
OVR_LOAD_OVERLAY_FAR:
		push	ds		; 437E
		mov	ax,seg BCC_SEG_46		; 437F
		mov	ds, ax		; 4382
		call	OVR_LOAD_SEGMENT		; 4384
		pop	ds		; 4387
		retf		; 4388

; ---------------------------------------------------------------------------
; 4389 OVR_SEEK_AND_READ: near, DS = __OVRGROUP.  Reads DI:SI bytes of the overlay
; file from offset CX:DX into memory at segment AX, 0FFF0h bytes at a time, moving
; the segment on by 0FFFh paragraphs after each piece (the port moves a selector's
; base).  Carry set on error.
OVR_SEEK_AND_READ:
		push	ax		; 4389
		push	word ptr ds:[OVR_FILE_HANDLE]		; 438A
		push	cx		; 438E
		push	dx		; 438F
		xor	ax, ax		; 4390
		push	ax		; 4392
		call	RH_DOS_SEEK		; 4393
		mov	bx, word ptr ds:[OVR_FILE_HANDLE]		; 4396
		pop	ax		; 439A
		push	ds		; 439B
		mov	ds, ax		; 439C
		jmp	short @@piece		; 439E
@@advance:
		mov	ax, ds		; 43A0
		add	ax, 0FFFh		; 43A2
		mov	ds, ax		; 43A5
@@piece:
		mov	cx, 0FFF0h		; 43A7
		or	di, di		; 43AA
		jne	@@read		; 43AC
		mov	cx, si		; 43AE: the rest
@@read:
		push	bx		; 43B0
		push	bx		; 43B1
		push	ds		; 43B2
		xor	ax, ax		; 43B3
		push	ax		; 43B5
		push	cx		; 43B6
		call	RH_DOS_READ		; 43B7
		pop	bx		; 43BA
		jb	@@done		; 43BB
		sub	si, ax		; 43BD
		sbb	di, 0		; 43BF
		mov	ax, si		; 43C2
		or	ax, di		; 43C4
		jne	@@advance		; 43C6
@@done:
		pop	ds		; 43C8
		ret		; 43C9

; ---------------------------------------------------------------------------
; 43CA OVR_RELOCATE_LOADED: near, ES = a loaded overlay's header, CX = bytes of
; fixups.  The fixups follow the code in its block.
; 43D7 OVR_RELOCATE: near, the same with the fixups at AX:SI.
; Each fixup is the offset of a segment word in the code; the word holds a segment
; number (times 8) with flags in its low bits, and becomes that segment's paragraph
; from __SEGTABLE__.  With flag 1 the word may be part of a pushed far address
; (OVR_FIX_THUNK).  The port also handles a flag 4 (far pointers to an entry) that
; this code does not have.
OVR_RELOCATE_LOADED:
		push	ds		; 43CA
		push	es		; 43CB
		mov	si, word ptr es:[OVH_CODE_SIZE]		; 43CC
		mov	ax, word ptr es:[OVH_LOADED]		; 43D1
		jmp	short OVR_RELOCATE_ENTRY		; 43D5
OVR_RELOCATE:
		push	ds		; 43D7
		push	es		; 43D8
OVR_RELOCATE_ENTRY:
		mov	ds, ax		; 43D9
		mov	es, word ptr es:[OVH_LOADED]		; 43DB
		shr	cx, 1		; 43E0
		cld		; 43E2
@@fixup:
		lodsw		; 43E3
		mov	bx, ax		; 43E4
		mov	di, word ptr es:[bx]		; 43E6: segment number and flags
		push	ds		; 43E9
		mov	ax,seg __SEGTABLE__		; 43EA
		mov	ds, ax		; 43ED
		mov	ax, di		; 43EF
		and	di, 0FFF8h		; 43F1
		mov	dx, word ptr [di]		; 43F4: its paragraph
		mov	word ptr es:[bx], dx		; 43F6
		test	ax, 1		; 43F9
		je	@@next		; 43FC
		call	OVR_FIX_THUNK		; 43FE
@@next:
		pop	ds		; 4401
		loop	@@fixup		; 4402
		pop	es		; 4404
		pop	ds		; 4405
		ret		; 4406

; ---------------------------------------------------------------------------
; 4407 OVR_FIX_THUNK: near, from OVR_RELOCATE.  ES:BX = the fixed segment word, DX
; its segment.  If the word is the immediate of "mov r16, segment / push r16 /
; mov r16, offset / push r16" (the same register throughout), and the segment is an
; overlay header with an entry whose offset is that offset, the offset becomes the
; entry's offset in the header.  Here the entries are still "int 3Fh, offset", so
; the offset is compared at entry+2; the port compares a jmp far's target at +1.
OVR_FIX_THUNK:
		push	cx		; 4407
		mov	ds, dx		; 4408
		mov	ah, byte ptr es:[bx-1]		; 440A: mov r16, imm16
		mov	al, ah		; 440E
		and	ax, 0F807h		; 4410
		cmp	ah, 0B8h		; 4413
		jne	@@done		; 4416
		mov	cx, ax		; 4418
		mov	ah, byte ptr es:[bx+2]		; 441A: push r16
		mov	al, ah		; 441E
		and	ax, 0F807h		; 4420
		cmp	ah, 50h		; 4423
		jne	@@done		; 4426
		cmp	al, cl		; 4428
		jne	@@done		; 442A
		mov	dx, ax		; 442C
		mov	ah, byte ptr es:[bx+3]		; 442E: mov r16, imm16
		mov	al, ah		; 4432
		and	ax, 0F807h		; 4434
		cmp	cx, ax		; 4437
		jne	@@done		; 4439
		mov	ah, byte ptr es:[bx+6]		; 443B: push r16
		mov	al, ah		; 443F
		and	ax, 0F807h		; 4441
		cmp	ax, dx		; 4444
		jne	@@done		; 4446
		mov	di, OVH_ENTRIES		; 4448
		mov	cx, word ptr ds:[OVH_ENTRY_COUNT]		; 444B
		mov	ax, word ptr es:[bx+4]		; 444F: the offset
@@search:
		cmp	ax, word ptr [di+2]		; 4453: an unpatched entry's offset
		je	@@found		; 4456
		add	di, OVH_ENTRY_SIZE		; 4458
		loop	@@search		; 445B
		jmp	short @@not_found		; 445D
@@found:
		mov	word ptr es:[bx+4], di		; 445F
@@done:
		pop	cx		; 4463
		ret		; 4464
@@not_found:
		pop	cx		; 4465
		ret		; 4466

; ---------------------------------------------------------------------------
; 4467 OVR_LOAD_SEGMENT: near, ES = an overlay header, DS = __OVRGROUP; the
; header's OVH_LOADER.  Reads its code and fixups into its loaded block and
; applies the fixups.  Carry set on a read error.
OVR_LOAD_SEGMENT:
		mov	si, word ptr es:[OVH_CODE_SIZE]		; 4467
		xor	di, di		; 446C
		add	si, word ptr es:[OVH_FIXUP_SIZE]		; 446E
		adc	di, 0		; 4473
		mov	dx, word ptr es:[OVH_FILE_POS]		; 4476
		mov	cx, word ptr es:[OVH_FILE_POS+2]		; 447B
		mov	ax, word ptr es:[OVH_LOADED]		; 4480
		call	OVR_SEEK_AND_READ		; 4484
		jb	@@done		; 4487
		mov	cx, word ptr es:[OVH_FIXUP_SIZE]		; 4489
		jcxz	@@ok		; 448E
		call	OVR_RELOCATE_LOADED		; 4490
@@ok:
		clc		; 4493
@@done:
		ret		; 4494

; ---------------------------------------------------------------------------
; 4495 OVR_TRAP_HANDLER: the INT 3Fh handler, installed from OVR_TRAP_VECTOR.  An
; entry of an overlay that is not loaded is "int 3Fh, offset": the return address
; points at the offset word in the header, and the return segment is the header.
; Stops the program (abort, 0F001h) if SP is odd.  Makes the overlay resident
; (OVR_MAKE_RESIDENT) and points the return address back 2 bytes, at the entry, now
; a jmp far, so the call goes on into the overlay.  If that leaves offset 0, the
; header's own int 3Fh was hit: a return into an overlay that was discarded
; (OVR_UNPATCH_TRAPS pointed its frame there), which the load fixes like any other
; return frame.  For a call through an entry, the word above the interrupt frame
; trades places with the saved BP during the load, so that the scan of return
; frames starts at the caller's.  Then tells OVR_HEAP_HOOK: AX = 8 if the overlay had
; to be loaded, else 0; BX = the offset.
OVR_TRAP_HANDLER:
		push	bp		; 4495
		mov	bp, sp		; 4496
		test	bp, 1		; 4498
		je	@@even		; 449C
		mov	ax, 0F001h		; 449E
		jmp	far ptr _abort		; 44A1
@@even:
		push	ax		; 44A6
		push	bx		; 44A7
		push	cx		; 44A8
		push	dx		; 44A9
		push	si		; 44AA
		push	di		; 44AB
		push	ds		; 44AC
		push	es		; 44AD
		mov	ax,seg BCC_SEG_46		; 44AE
		mov	ds, ax		; 44B1
		sti		; 44B3
		les	bx, dword ptr [bp+2]		; 44B4: ES:BX = the entry's offset word
		push	word ptr es:[bx]		; 44B7
		sub	word ptr [bp+2], 2		; 44BA: back to the entry
		jne	@@entry_call		; 44BE
		call	OVR_MAKE_RESIDENT		; 44C0
		jmp	short @@tell_hook		; 44C3
@@entry_call:
		add	bp, 6		; 44C5
		mov	ax, word ptr [bp]		; 44C8
		xchg	word ptr [bp-6], ax		; 44CB
		mov	word ptr [bp], ax		; 44CE
		call	OVR_MAKE_RESIDENT		; 44D1
		mov	ax, word ptr [bp]		; 44D4
		xchg	word ptr [bp-6], ax		; 44D7
		mov	word ptr [bp], ax		; 44DA
@@tell_hook:
		pop	bx		; 44DD
		mov	al, byte ptr es:[OVH_FLAGS]		; 44DE
		and	al, OVH_WAS_UNLOADED		; 44E2
		and	byte ptr es:[OVH_FLAGS], not OVH_WAS_UNLOADED		; 44E4
		cbw		; 44EA
		mov	ds, word ptr cs:__OVRGROUP		; 44EB
		call	dword ptr ds:[OVR_HEAP_HOOK]		; 44F0
		pop	es		; 44F4
		pop	ds		; 44F5
		pop	di		; 44F6
		pop	si		; 44F7
		pop	dx		; 44F8
		pop	cx		; 44F9
		pop	bx		; 44FA
		pop	ax		; 44FB
		pop	bp		; 44FC
		iret		; 44FD

; ---------------------------------------------------------------------------
; 44FE OVR_MAKE_RESIDENT: near, ES = an overlay header (the port gets its code
; selector and XORs it with 8).  Notes in OVH_FLAGS if the code was not loaded, and
; has the heap give the block memory (HEAP_MODE_SET_BIT13, which loads it through
; OVR_HEAP_EVENT).  Then OVH_LOADED = OVH_HANDLE, the block names its header
; (BLOCK_OWNER) and the entries are patched to jmp far.  Stops the program (abort,
; 0F004h) if the heap fails.
OVR_MAKE_RESIDENT:
		cmp	word ptr es:[OVH_LOADED], 0		; 44FE
		je	@@unloaded		; 4504
		jmp	short @@load		; 4506
@@unloaded:
		or	byte ptr es:[OVH_FLAGS], OVH_WAS_UNLOADED		; 4508
@@load:
		push	es		; 450E
		push	es		; 450F
		mov	ax, OVH_HANDLE		; 4510
		push	ax		; 4513
		call	far ptr HEAP_MODE_SET_BIT13		; 4514
		pop	es		; 4519
		or	ax, ax		; 451A
		jne	@@fail		; 451C
		mov	ax, word ptr es:[OVH_HANDLE]		; 451E
		mov	word ptr es:[OVH_LOADED], ax		; 4522
		push	ds		; 4526
		dec	ax		; 4527
		mov	ds, ax		; 4528
		mov	word ptr ds:[BLOCK_OWNER], es		; 452A
		pop	ds		; 452E
		call	OVR_PATCH_TRAPS		; 452F
		ret		; 4532
@@fail:
		mov	ax, 0F004h		; 4533
		jmp	far ptr _abort		; 4536

; ---------------------------------------------------------------------------
; 453B OVR_PRELOAD_SEGMENT(header): far pascal (HEAPMAIN.C's PIN_SEGMENT).  Makes an
; overlay resident unless it is loaded and its handle is 1000h or above, and tells
; OVR_HEAP_HOOK as the trap handler does (BX = -1).  Name from symbols.tsv.
OVR_PRELOAD_SEGMENT:
		push	bp		; 453B
		mov	bp, sp		; 453C
		push	ds		; 453E
		mov	ds, word ptr cs:__OVRGROUP		; 453F (1.01: SI and DI are not saved)
		mov	es, word ptr [bp+6]		; 4544
		cmp	word ptr es:[OVH_LOADED], 0		; 4547
		je	@@load		; 454D
		cmp	word ptr es:[OVH_HANDLE], 1000h		; 454F
		jae	@@done		; 4556
@@load:
		call	OVR_MAKE_RESIDENT		; 4558
		mov	bx, 0FFFFh		; 455B
		mov	al, byte ptr es:[OVH_FLAGS]		; 455E
		and	al, OVH_WAS_UNLOADED		; 4562
		and	byte ptr es:[OVH_FLAGS], not OVH_WAS_UNLOADED		; 4564
		cbw		; 456A
		mov	ds, word ptr cs:__OVRGROUP		; 456B
		call	dword ptr ds:[OVR_HEAP_HOOK]		; 4570
@@done:
		pop	ds		; 4574
		pop	bp		; 4575
		retf	2		; 4576

; ---------------------------------------------------------------------------
; 4579 OVR_PATCH_TRAPS: near, ES = an overlay header (heap event 7).  If its entries
; are still "int 3Fh, offset", points the return frames that name the header at the
; loaded code (OVR_FIX_RETURNS) and rewrites each entry as
; "jmp far offset:OVH_LOADED".
OVR_PATCH_TRAPS:
		cmp	word ptr es:[OVH_ENTRY_COUNT], 0		; 4579
		jne	@@have_entries		; 457F
		ret		; 4581
@@have_entries:
		cmp	byte ptr es:[OVH_ENTRIES], 0EAh		; 4582
		je	@@done		; 4588
		mov	cx, word ptr es:[OVH_RETURN_LIST]		; 458A
		jcxz	@@no_returns		; 458F
		mov	ax, word ptr es:[OVH_LOADED]		; 4591
		mov	dx, es		; 4595
		call	OVR_FIX_RETURNS		; 4597
@@no_returns:
		mov	bx, word ptr es:[OVH_LOADED]		; 459A
		mov	cx, word ptr es:[OVH_ENTRY_COUNT]		; 459F
		mov	di, OVH_ENTRIES		; 45A4
		cld		; 45A7
@@entry:
		mov	dx, word ptr es:[di+2]		; 45A8: the offset
		mov	al, 0EAh		; 45AC
		stosb		; 45AE
		mov	ax, dx		; 45AF
		stosw		; 45B1
		mov	ax, bx		; 45B2
		stosw		; 45B4
		loop	@@entry		; 45B5
@@done:
		ret		; 45B7

; ---------------------------------------------------------------------------
; 45B8 OVR_UNPATCH_TRAPS: near, ES = an overlay header (heap event 6, and the first
; step of a discard).  The reverse of OVR_PATCH_TRAPS: points the return frames that
; name the loaded code back at the header, keeping the first in OVH_RETURN_LIST,
; and rewrites each entry as "int 3Fh, offset, 0".
OVR_UNPATCH_TRAPS:
		cmp	byte ptr es:[OVH_ENTRIES], 0CDh		; 45B8
		je	@@done		; 45BE
		mov	ax, es		; 45C0
		mov	dx, word ptr es:[OVH_LOADED]		; 45C2
		xor	cx, cx		; 45C7
		call	OVR_FIX_RETURNS		; 45C9
		mov	word ptr es:[OVH_RETURN_LIST], cx		; 45CC
		mov	cx, word ptr es:[OVH_ENTRY_COUNT]		; 45D1
		mov	di, OVH_ENTRIES		; 45D6
		cld		; 45D9
@@entry:
		mov	dx, word ptr es:[di+1]		; 45DA: the jmp far's offset
		mov	ax, word ptr ds:[OVR_TRAP_INSN]		; 45DE
		stosw		; 45E1
		mov	ax, dx		; 45E2
		stosw		; 45E4
		xor	al, al		; 45E5
		stosb		; 45E7
		loop	@@entry		; 45E8
@@done:
		ret		; 45EA

; ---------------------------------------------------------------------------
; 45EB OVR_FIX_RETURNS: near.  OVR_SCAN_RETURNS, then, if a frame was changed,
; swaps CX with the first one's return offset.
OVR_FIX_RETURNS:
		call	OVR_SCAN_RETURNS		; 45EB
		or	bx, bx		; 45EE
		je	@@done		; 45F0
		xchg	word ptr ss:[bx+2], cx		; 45F2
@@done:
		ret		; 45F6

; ---------------------------------------------------------------------------
; 45F7 OVR_SCAN_RETURNS: near.  Walks the chain of BP frames on the stack from
; BP and, in each frame whose return segment is DX, puts AX instead (frames
; whose saved BP has bit 0 set are not checked).  Returns BX = the first frame
; changed, or 0.
OVR_SCAN_RETURNS:
		xor	bx, bx		; 45F7
		push	cx		; 45F9
		push	bp		; 45FA
		jmp	short @@frame		; 45FB
@@link:
		shl	cx, 1		; 45FD
		mov	bp, cx		; 45FF
@@frame:
		mov	cx, word ptr [bp]		; 4601
		shr	cx, 1		; 4604
		je	@@done		; 4606
		jb	@@link		; 4608
		cmp	dx, word ptr [bp+4]		; 460A
		jne	@@link		; 460D
		mov	word ptr [bp+4], ax		; 460F
		or	bx, bx		; 4612
		jne	@@link		; 4614
		mov	bx, bp		; 4616
		jmp	@@link		; 4618
@@done:
		pop	bp		; 461A
		pop	cx		; 461B
		ret		; 461C

; ---------------------------------------------------------------------------
; 461D OVR_SPACE_LEFT, 4639 OVR_CODE_PARAGRAPHS, 4645 OVR_LOAD_PARAGRAPHS: size
; routines, in paragraphs; nothing calls them.  OVR_SPACE_LEFT: the current
; header's loaded segment, or OVR_HEAP_END (then carry set), less OVR_AREA_BASE.
; OVR_CODE_PARAGRAPHS: AX = the paragraphs of ES's code (plus a spare byte).
; OVR_LOAD_PARAGRAPHS: the same in AX, and DX = that plus the fixups' paragraphs.
OVR_SPACE_LEFT:
		mov	ax, word ptr ds:[OVR_CURRENT_HEADER]		; 461D
		or	ax, ax		; 4620
		je	@@from_limit		; 4622
		mov	es, ax		; 4624
		mov	ax, word ptr es:[OVH_LOADED]		; 4626
		sub	ax, word ptr ds:[OVR_AREA_BASE]		; 462A
		jae	@@done		; 462E
@@from_limit:
		mov	ax, word ptr ds:[OVR_HEAP_END]		; 4630
		sub	ax, word ptr ds:[OVR_AREA_BASE]		; 4633
		stc		; 4637
@@done:
		ret		; 4638
OVR_CODE_PARAGRAPHS:
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 4639
		add	ax, 11h		; 463D
		mov	cl, 4		; 4640
		shr	ax, cl		; 4642
		ret		; 4644
OVR_LOAD_PARAGRAPHS:
		mov	cl, 4		; 4645
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 4647
		add	ax, 11h		; 464B
		shr	ax, cl		; 464E
		mov	dx, word ptr es:[OVH_FIXUP_SIZE]		; 4650
		add	dx, 0Fh		; 4655
		shr	dx, cl		; 4658
		add	dx, ax		; 465A
		ret		; 465C

; ---------------------------------------------------------------------------
; 465D OVR_SEGMENT_TO_STUB: far (C45_SETJUMP calls it).  AX = a segment.  If it lies
; in the heap (OVR_HEAP_START..OVR_HEAP_END) and its handle item is an overlay
; header whose loaded code is AX, returns the header in AX; else AX = 0 and carry
; set.  The port tests the heap's selector range instead.
OVR_SEGMENT_TO_STUB:
		push	ds		; 465D
		push	es		; 465E
		mov	ds, word ptr cs:__OVRGROUP		; 465F
		cmp	ax, word ptr ds:[OVR_HEAP_START]		; 4664
		jb	@@fail		; 4668
		cmp	ax, word ptr ds:[OVR_HEAP_END]		; 466A
		jae	@@fail		; 466E
		push	ax		; 4670
		push	ax		; 4671
		call	far ptr HANDLE_ITEM_POINTER		; 4672
		pop	ax		; 4677
		mov	es, dx		; 4678
		mov	bx, word ptr ds:[OVR_TRAP_INSN]		; 467A
		cmp	bx, word ptr es:[OVH_TRAP]		; 467E
		jne	@@fail		; 4683
		cmp	ax, word ptr es:[OVH_LOADED]		; 4685
		mov	ax, es		; 468A
		je	@@done		; 468C
@@fail:
		xor	ax, ax		; 468E
		stc		; 4690
@@done:
		pop	es		; 4691
		pop	ds		; 4692
		retf		; 4693

; ---------------------------------------------------------------------------
; 4694 C45_SETJUMP(jmp_buf): far pascal, a far pointer.  setjmp: saves BP, the
; caller's BP, the return address, DI, DS and SI in the buffer, returns 0.  A
; return segment that is a loaded overlay's code is saved as its header
; (OVR_SEGMENT_TO_STUB), so that C45_LONGJUMP can find the code wherever it is then.
; The port does not need this step.
C45_SETJUMP:
		push	bp		; 4694
		mov	bp, sp		; 4695
		push	di		; 4697
		push	di		; 4698
		les	di, dword ptr [bp+6]		; 4699
		cld		; 469C
		mov	ax, bp		; 469D
		stosw		; 469F
		mov	ax, word ptr [bp]		; 46A0
		stosw		; 46A3
		mov	ax, word ptr [bp+2]		; 46A4
		stosw		; 46A7
		mov	ax, word ptr [bp+4]		; 46A8: the return segment
		nosmart
		call	far ptr OVR_SEGMENT_TO_STUB
		smart		; 46AB
		jae	@@save_segment		; 46B0
		mov	ax, word ptr [bp+4]		; 46B2
@@save_segment:
		stosw		; 46B5
		pop	ax		; 46B6
		stosw		; 46B7
		mov	ax, ds		; 46B8
		stosw		; 46BA
		mov	ax, si		; 46BB
		stosw		; 46BD
		xor	ax, ax		; 46BE
		pop	di		; 46C0
		pop	bp		; 46C1
		retf	4		; 46C2

; ---------------------------------------------------------------------------
; 46C5 C45_LONGJUMP(jmp_buf, value): far pascal.  longjmp: restores what C45_SETJUMP
; saved and returns value from it (1 if value is 0).  The port's is only the restore.
; Here, first, the stack frames being dropped (from BP up to the saved caller's
; BP) are searched for a return parked at a discarded overlay's header (return
; segment below OVR_HEAP_START, offset 0, the segment starting with int 3Fh): that
; header's OVH_RETURN_LIST is cleared.  If one was found, the frames that stay are
; searched for returns to such a header with no parked return yet, and the first
; for each header becomes the parked one (its offset goes to OVH_RETURN_LIST, the
; frame gets offset 0), as OVR_UNPATCH_TRAPS would have done.  Then, if the saved
; return segment is a header whose code is out or still unpatched, the overlay is
; made resident and OVR_HEAP_HOOK told (BX = the return offset); the return goes to
; its loaded segment.  The loop's names and this description are (inferred).
C45_LONGJUMP:
		push	bp		; 46C5
		mov	bp, sp		; 46C6
		sub	sp, 2		; 46C8
		mov	ds, word ptr cs:__OVRGROUP		; 46CB
		mov	byte ptr [bp-2], 0		; 46D0
		les	si, dword ptr [bp+8]		; 46D4
		mov	cx, word ptr es:[si]		; 46D7: the caller's BP (1.01: at +0): the frames below it are dropped
		mov	bx, bp		; 46DA
		mov	ax, word ptr ds:[OVR_TRAP_INSN]		; 46DC
		mov	dx, word ptr ds:[OVR_HEAP_START]		; 46DF
		jmp	short @@dropped_frame		; 46E3
@@next_dropped:
		shl	si, 1		; 46E5
		mov	bx, si		; 46E7
@@dropped_frame:
		cmp	bx, cx		; 46E9
		ja	@@dropped_done		; 46EB (1.01: ja)
		mov	si, word ptr ss:[bx]		; 46ED
		shr	si, 1		; 46F0
		je	@@dropped_done		; 46F2
		jb	@@next_dropped		; 46F4
		mov	di, word ptr ss:[bx+4]		; 46F6: return segment
		cmp	di, dx		; 46FA
		jae	@@next_dropped		; 46FC
		mov	es, di		; 46FE
		mov	di, word ptr ss:[bx+2]		; 4700: return offset; 0 = parked at the header
		or	di, di		; 4704
		jne	@@next_dropped		; 4706
		cmp	word ptr es:[di], ax		; 4708
		jne	@@next_dropped		; 470B
		mov	byte ptr [bp-2], 1		; 470D: one was found
		mov	word ptr es:[di+2], di		; 4711: OVH_RETURN_LIST = 0
		jmp	@@next_dropped		; 4715
@@dropped_done:
		cmp	byte ptr [bp-2], 1		; 4717
		je	@@kept_frame		; 471B
		jmp	@@restore		; 471D
@@next_kept:
		shl	si, 1		; 4720
		mov	bx, si		; 4722
@@kept_frame:
		mov	si, word ptr ss:[bx]		; 4724
		shr	si, 1		; 4727
		je	@@restore		; 4729
		jb	@@next_kept		; 472B
		mov	di, word ptr ss:[bx+4]		; 472D
		cmp	di, dx		; 4731
		jae	@@next_kept		; 4733
		mov	es, di		; 4735
		mov	di, word ptr ss:[bx+2]		; 4737
		or	di, di		; 473B
		je	@@next_kept		; 473D
		cmp	word ptr es:[OVH_TRAP], ax		; 473F: an overlay header
		jne	@@next_kept		; 4744
		cmp	word ptr es:[OVH_RETURN_LIST], 0		; 4746: with no parked return yet
		jne	@@next_kept		; 474C
		xchg	word ptr es:[OVH_RETURN_LIST], di		; 474E: park this one
		mov	word ptr ss:[bx+2], di		; 4753
		jmp	@@next_kept		; 4757
@@restore:
		mov	di, word ptr [bp+6]		; 4759: value
		les	si, dword ptr [bp+8]		; 475C
		cld		; 475F
		lods	word ptr es:[si]		; 4760
		xchg	bp, ax		; 4762
		lods	word ptr es:[si]		; 4763
		mov	word ptr [bp], ax		; 4765
		lods	word ptr es:[si]		; 4768
		mov	word ptr [bp+2], ax		; 476A
		lods	word ptr es:[si]		; 476D
		push	es		; 476F
		mov	es, ax		; 4770
		mov	cx, word ptr ds:[OVR_TRAP_INSN]		; 4772
		cmp	cx, word ptr es:[OVH_TRAP]		; 4776: the return segment is a header?
		jne	@@set_segment		; 477B
		cmp	word ptr es:[OVH_LOADED], 0		; 477D
		je	@@load_target		; 4783
		cmp	byte ptr es:[OVH_ENTRIES], 0CDh		; 4785
		jne	@@target_loaded		; 478B
@@load_target:
		mov	word ptr [bp+4], 0		; 478D: keep the scan off this frame (inferred)
		push	si		; 4792
		push	di		; 4793
		call	OVR_MAKE_RESIDENT		; 4794
		pop	di		; 4797
		pop	si		; 4798
		mov	bx, word ptr [bp+2]		; 4799
		push	es		; 479C
		mov	al, byte ptr es:[OVH_FLAGS]		; 479D
		and	al, OVH_WAS_UNLOADED		; 47A1
		and	byte ptr es:[OVH_FLAGS], not OVH_WAS_UNLOADED		; 47A3
		cbw		; 47A9
		mov	ds, word ptr cs:__OVRGROUP		; 47AA
		call	dword ptr ds:[OVR_HEAP_HOOK]		; 47AF
		pop	es		; 47B3
@@target_loaded:
		mov	ax, word ptr es:[OVH_LOADED]		; 47B4
@@set_segment:
		pop	es		; 47B8
		mov	word ptr [bp+4], ax		; 47B9
		mov	dx, di		; 47BC
		lods	word ptr es:[si]		; 47BE
		xchg	di, ax		; 47C0
		lods	word ptr es:[si]		; 47C1
		mov	ds, ax		; 47C3
		lods	word ptr es:[si]		; 47C5
		xchg	si, ax		; 47C7
		cmp	dx, 1		; 47C8
		adc	dx, 0		; 47CB
		xchg	dx, ax		; 47CE
		mov	sp, bp		; 47CF
		pop	bp		; 47D1
		retf	4		; 47D2

; ---------------------------------------------------------------------------
; 47D5 OVR_HEAP_EVENT(event, handle, arg): far pascal, the callback
; OVR_INIT_SEGMENTS registers for each overlay's block; handle is the far pointer
; to the block's handle word, OVH_HANDLE in the header.  Calls the event's handler
; in OVR_EVENT_HANDLERS with ES = the header and arg at [bp+6].  Returns 0.
OVR_HEAP_EVENT:
		push	bp		; 47D5
		mov	bp, sp		; 47D6
		sub	sp, 2		; 47D8
		push	ds		; 47DB
		mov	ds, word ptr cs:__OVRGROUP		; 47DC
		push	si		; 47E1
		push	di		; 47E2
		mov	es, word ptr [bp+0Ah]		; 47E3: the handle's segment: the header
		mov	bx, word ptr [bp+0Ch]		; 47E6: event
		dec	bx		; 47E9
		shl	bx, 1		; 47EA
		db	0FFh,97h		; 47EC: call word ptr [bx+OVR_EVENT_HANDLERS] with a 16-bit
		dw	OVR_EVENT_HANDLERS	; displacement, which TASM never emits for a small constant
		pop	di		; 47F0
		pop	si		; 47F1
		xor	ax, ax		; 47F2
		pop	ds		; 47F4
		mov	sp, bp		; 47F5
		pop	bp		; 47F7
		retf	8		; 47F8

; ---------------------------------------------------------------------------
; 47FB OVR_EVENT_LOAD: heap event 2, the block has memory: read the overlay into
; it.  Its code and fixups in one read when they fit one segment: then the fixups
; are applied in place and the block shrinks to the code.  Else the fixups are
; read into OVR_FIXUP_BUFFER and applied from there.  Stops the program (abort,
; 0F002h) on a read error.  (Reached through OVR_EVENT_HANDLERS.)
OVR_EVENT_LOAD:
		mov	ax, word ptr es:[OVH_HANDLE]		; 47FB
		mov	word ptr es:[OVH_LOADED], ax		; 47FF
		push	word ptr ds:[OVR_FILE_HANDLE]		; 4803
		push	word ptr es:[OVH_FILE_POS+2]		; 4807
		push	word ptr es:[OVH_FILE_POS]		; 480C
		xor	ax, ax		; 4811
		push	ax		; 4813
		call	RH_DOS_SEEK		; 4814
		mov	cx, word ptr es:[OVH_CODE_SIZE]		; 4817
		add	cx, word ptr es:[OVH_FIXUP_SIZE]		; 481C
		jae	@@one_read		; 4821
		mov	cx, word ptr es:[OVH_CODE_SIZE]		; 4823
@@one_read:
		pushf		; 4828: carry: the fixups apart
		push	word ptr ds:[OVR_FILE_HANDLE]		; 4829
		push	word ptr es:[OVH_LOADED]		; 482D
		xor	ax, ax		; 4832
		push	ax		; 4834
		push	cx		; 4835
		call	RH_DOS_READ		; 4836
		jb	@@read_error		; 4839
		mov	cx, word ptr es:[OVH_FIXUP_SIZE]		; 483B
		popf		; 4840
		jcxz	@@done		; 4841
		jb	@@separate		; 4843
		call	OVR_RELOCATE_LOADED		; 4845
		push	es		; 4848
		push	es		; 4849
		mov	ax, OVH_HANDLE		; 484A
		push	ax		; 484D
		push	word ptr es:[OVH_CODE_SIZE]		; 484E
		call	RESIZE_HANDLE_BLOCK_NEAR		; 4853
		pop	es		; 4856
		jmp	short @@done		; 4857
@@separate:
		push	word ptr ds:[OVR_FILE_HANDLE]		; 4859
		push	word ptr ds:[OVR_FIXUP_BUFFER]		; 485D
		xor	ax, ax		; 4861
		push	ax		; 4863
		push	word ptr es:[OVH_FIXUP_SIZE]		; 4864
		call	RH_DOS_READ		; 4869
		jb	@@read_error		; 486C
		mov	ax, word ptr ds:[OVR_FIXUP_BUFFER]		; 486E
		xor	si, si		; 4871
		call	OVR_RELOCATE		; 4873
@@done:
		ret		; 4876
@@read_error:
		mov	ax, 0F002h		; 4877
		jmp	far ptr _abort		; 487A

; ---------------------------------------------------------------------------
; 487F OVR_EVENT_DISCARD: heap events 1 and 4, the block loses its memory.  Puts
; the entries back to int 3Fh (OVR_UNPATCH_TRAPS; the port leaves that to event 6),
; then if arg is not 0 tells OVR_HEAP_HOOK (AX = 1).  The overlay is no longer
; loaded.
OVR_EVENT_DISCARD:
		call	OVR_UNPATCH_TRAPS		; 487F
		cmp	word ptr [bp+6], 0		; 4882
		je	@@forget		; 4886
		push	es		; 4888
		mov	ax, 1		; 4889
		call	dword ptr ds:[OVR_HEAP_HOOK]		; 488C
		pop	es		; 4890
@@forget:
		mov	word ptr es:[OVH_LOADED], 0		; 4891
		ret		; 4898

; ---------------------------------------------------------------------------
; 4899 OVR_EVENT_SET_ADDRESS: heap event 5: OVH_LOADED = OVH_HANDLE.
OVR_EVENT_SET_ADDRESS:
		mov	ax, word ptr es:[OVH_HANDLE]		; 4899
		mov	word ptr es:[OVH_LOADED], ax		; 489D
		ret		; 48A1

; ---------------------------------------------------------------------------
; 48A2 OVR_EVENT_MOVED: heap event 3, the code is now at segment arg.  Return
; frames into the old copy and the patched entries (when they are jmp far) get
; the new segment, and the block at the new place names its header (BLOCK_OWNER).
OVR_EVENT_MOVED:
		mov	ax, word ptr [bp+6]		; 48A2
		cmp	byte ptr es:[OVH_ENTRIES], 0CDh		; 48A5
		je	@@set		; 48AB
		mov	dx, word ptr es:[OVH_LOADED]		; 48AD
		call	OVR_SCAN_RETURNS		; 48B2
		mov	cx, word ptr es:[OVH_ENTRY_COUNT]		; 48B5
		mov	di, OVH_ENTRIES+3		; 48BA: the jmp far's segment
		cld		; 48BD
@@entry:
		stosw		; 48BE
		add	di, 3		; 48BF
		loop	@@entry		; 48C2
@@set:
		mov	word ptr es:[OVH_LOADED], ax		; 48C4
		push	ds		; 48C8
		dec	ax		; 48C9
		mov	ds, ax		; 48CA
		mov	word ptr ds:[BLOCK_OWNER], es		; 48CC
		pop	ds		; 48D0
		ret		; 48D1

; ---------------------------------------------------------------------------
; 48D2 OVR_IMAGE_SIZE(header): near pascal, a far pointer whose segment is a header
; (HPEVICT.C).  Returns its code and fixups' size, or the code's alone when the sum
; does not fit 16 bits.  Name from symbols.tsv.
OVR_IMAGE_SIZE:
		push	bp		; 48D2
		mov	bp, sp		; 48D3
		mov	es, word ptr [bp+6]		; 48D5
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 48D8
		add	ax, word ptr es:[OVH_FIXUP_SIZE]		; 48DC
		jae	@@done		; 48E1
		mov	ax, word ptr es:[OVH_CODE_SIZE]		; 48E3
@@done:
		pop	bp		; 48E7
		ret	4		; 48E8

CODE2		ends
		end
