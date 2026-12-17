; /* target: seg002_RG2BREST */
; /* opts: /ml */
;
; TCC.EXE's seg002:38F2..3F35 (file 4D82), hand-written assembly; the address comments are
; offsets in seg002.
; 1.01: changes from 2.0, all in the bytes: the data in __OVRGROUP's segment sits 40h higher
; (the VDISK name and the callback table words) and 60h higher (the EMS and extended-memory
; words) than 2.0's; HEAP_DEFAULT_OWNER_TAG is DS:5AAE; 1.01 has no flag for an EMS
; handle of its own (DETECT_EMS does not clear the flags when EMS is missing,
; ALLOCATE_EMS_PAGES does not set it, FREE_EMS_HANDLE tests the whole flag byte).
;
; The overlay manager's EMS and extended-memory support (its data in __OVRGROUP's segment,
; BCC_SEG_46), part of the same library as OVRMGR (OVERLAY.LIB-like; the set-ups in
; heap/EMSBANK.C and heap/EXTBANK.C call it), the heap's far callback table, and the mode
; stubs into CHANGE_HEAP_NODE_MODE.
;
; name: the names and comments come from the sources of 2.0's protected-mode programs (BCCX,
; TLINKX) that have this module too, bc20/xloader/src/ovy/bccx/M00_05.ASM and
; tlinkx/OVREXMEM.ASM ("the ports" below).  Where this real-mode code differs from them: EMS
; is reached by int 67h itself (the ports call EMS_CALL); the real DETECT_EXTENDED_MEMORY is
; here (the ports have a stub, so the labels and comments in it are written for this file,
; marked "inferred"); RH_DISPATCH_NODE reads the node's byte at 12h (BCCX: 16h);
; CALLBACK_TABLE_PTR_SEG holds CS (the ports use a writable alias selector).  Data offsets
; are named by EQUs below; the code still addresses them as numbers, so there are no fixups
; for them, as in TCC.EXE.
;
;   38F2  EMM_NAME 'EMMXXXX0'
;   38FB  DETECT_EMS: detect EMS (device, status, version 3.2+, frame,
;         free pages); returns the free page count
;   39A8  ALLOCATE_EMS_PAGES(handle, first, pages): handle 0 allocates; saves and
;         restores the page map; 0 = OK
;   3A08  FREE_EMS_HANDLE: free our EMS handle
;   3A32  DETECT_EXTENDED_MEMORY: detect extended memory (286+, not OS/2, machine model
;         byte; XMS 2.0+, else int 15h/88h with VDISK checks at 1M and the
;         int 19h vector); sets start and end, returns the bytes free
;   3BE2  CLAIM_EXTENDED_MEMORY(base, size): claim it (XMS allocate and lock, or a
;         VDISK header plus an int 19h hook)
;   3CBA  OVR_RELEASE_EXT_MEMORY: release extended memory
;   3D0E  MOVE_EXTENDED_MEMORY: move DI:SI bytes from DX:AX to CX:BX (linear) by
;         XMS function 0Bh or int 15h/87h; carry set on error
;   3DBB, 3DBC  EMPTY_FAR_STUB_1/2: empty retf stubs
;   3DBD  CALLBACK_TABLE_SEG (callback-table segment) and CALLBACK_TABLE_PTR_SEG (CS)
;   3DC1  RH_DISPATCH_NODE: calls far table[node->callback_index]
;   3DDC  REGISTER_FAR_CALLBACK: register a far callback, return its index (up to 64)
;   3EA7/3EBE  NODE_MODE_SHIM_SIZED/NODE_MODE_SHIM: into
;         CHANGE_HEAP_NODE_MODE(mode, mask, ptr[, size])
;   3ED6..3F31  mode stubs (3ED6 RESIZE_POOL_BLOCK: 1000h; 3EF2 FIX_HEAP_NODE_LOW: 8)
		locals

; ---- __OVRGROUP (BCC_SEG_46): names from bccx/OVRDATA.INC ----
OVR_VDISK_NAME		equ	0040h	; 'VDISK', the name VDISK's boot record and
					; device header carry (name inferred)
OVR_CALLBACK_CAPACITY	equ	0050h	; word: bytes the callback table can hold
OVR_CALLBACK_USED	equ	0052h	; word: bytes in use, 4 per far pointer
OVR_EMS_FRAME_SEG	equ	0080h	; word: the page frame segment (EMS function 41h)
OVR_EMS_HANDLE		equ	0082h	; word: our handle, -1 when there is none
OVR_EMS_FIRST_PAGE	equ	0084h	; word: the first logical page the heap uses
OVR_EMS_PAGE_COUNT	equ	0086h	; word: free pages (function 42h), then pages in use
OVR_EMS_FLAGS		equ	0088h	; byte: EMS_xxx below
OVR_EMS_VERSION		equ	0089h	; byte: the EMM version, BCD (function 46h)
EMS_PRESENT		equ	01h	; an EMM 3.2 or later was found
EMS_CLAIMED		equ	02h	; ALLOCATE_EMS_PAGES has run
OVR_EXT_MEMORY_START	equ	008Ah	; dword: first linear address the heap may use
OVR_EXT_MEMORY_END	equ	008Eh	; dword: the address past the last one
OVR_EXT_FLAGS		equ	0092h	; byte: EXT_xxx below
EXT_PRESENT		equ	01h	; DETECT_EXTENDED_MEMORY has run
EXT_CLAIMED		equ	02h	; CLAIM_EXTENDED_MEMORY has run
OVR_XMS_DRIVER		equ	0093h	; dword: the XMS driver's entry point, 0 if none
OVR_XMS_HANDLE		equ	0097h	; word: our XMS block, 0 if none
OVR_XMS_BASE		equ	0099h	; dword: the linear address of the locked block
; The block move's parameters: an XMS extended memory move structure, and for int 15h
; function 87h the start of its GDT, whose descriptors overlap the structure's tail.
XMS_MOVE_LENGTH		equ	009Dh	; dword: bytes to move
XMS_MOVE_SRC_HANDLE	equ	00A1h	; word: 0 means a real-mode seg:offset follows
XMS_MOVE_SRC_OFFSET	equ	00A3h	; dword
XMS_MOVE_DST_HANDLE	equ	00A7h	; word
XMS_MOVE_DST_OFFSET	equ	00A9h	; dword
GDT_SOURCE_BASE		equ	00AFh	; int 15h/87h: the source descriptor's base, low word
GDT_SOURCE_BASE_HI	equ	00B1h	; and its high byte
GDT_DEST_BASE		equ	00B7h	; the destination descriptor's base, low word
GDT_DEST_BASE_HI	equ	00B9h	; and its high byte

; ---- the fake VDISK header (BCC_SEG_50), names from bccx/OVRDATA.INC ----
VDISK_DEVICE_NAME	equ	0012h	; 'VDISK' in a VDISK device header (name inferred)
VDISK_MEMORY_END	equ	002Ch	; 3 bytes: the end of the memory claimed
VDISK_SAVED_INT19	equ	002Fh	; dword: the int 19h vector before ours
VDISK_FREE_START	equ	003Ah	; 3 bytes: the start of the free memory
VDISK_INT19_HANDLER	equ	003Fh	; our int 19h handler: on to VDISK_SAVED_INT19

; ---- a VDISK boot record, read from linear 1M onto the stack (inferred names) ----
VDISK_BOOT_BUFFER	equ	-20h	; [bp-20h]: its first 20h bytes
VDISK_BOOT_OEM_NAME	equ	-1Dh	; +3: 'VDISK' when VDISK is loaded
VDISK_BOOT_SECTOR_SIZE	equ	-15h	; +0Bh: bytes per sector
VDISK_BOOT_SECTORS	equ	-0Dh	; +13h: total sectors
DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
_DATA		ends
_BSS		segment word public 'BSS'
_BSS		ends
		extrn	CHANGE_HEAP_NODE_MODE:far
		extrn	POOL_INIT:far
		extrn	FREE_HANDLE_BLOCK:far
		extrn	BCC_SEG_50:far
		.186
CODE2		segment byte public 'CODE'
		assume	cs:CODE2
		extrn	__OVRGROUP:word
		extrn	HEAP_PROGRAM_DS:word
		extrn	HEAP_DEFAULT_OWNER_TAG:byte	; in DGROUP (DS:5AAE; 2.0: 06C0h)
		public	DETECT_EMS
		public	ALLOCATE_EMS_PAGES
		public	FREE_EMS_HANDLE
		public	DETECT_EXTENDED_MEMORY
		public	CLAIM_EXTENDED_MEMORY
		public	OVR_RELEASE_EXT_MEMORY
		public	MOVE_EXTENDED_MEMORY
		public	RH_DISPATCH_NODE
		public	REGISTER_FAR_CALLBACK
		public	RESIZE_POOL_BLOCK
		public	FIX_HEAP_NODE_LOW
		public	CALLBACK_TABLE_SEG
EMM_NAME	db	'EMMXXXX0',0		; 38F2: the EMM driver's device name

; ---------------------------------------------------------------------------
; 38FB DETECT_EMS: far, no arguments.  Looks for an EMM: the EMMXXXX0 device must
; open, be a character device that is ready for output, int 67h must be hooked,
; the EMM must report status 0 and version 3.2 or later.  Saves the page frame
; segment, then asks for the free pages.  Once EMS has been found it only asks
; for the free pages again; once it has been claimed it returns the claimed count.
; Returns the page count in AX, or 0 if there is no usable EMS.  (The 102h bytes
; of locals are not used.)
DETECT_EMS:
		push	bp		; 38FB
		mov	bp, sp		; 38FC
		sub	sp, 102h		; 38FE
		push	ds		; 3902
		mov	ds, word ptr cs:__OVRGROUP		; 3903
		push	si		; 3908
		push	di		; 3909
		test	byte ptr ds:[OVR_EMS_FLAGS], EMS_PRESENT		; 390A
		je	@@detect		; 390F
		test	byte ptr ds:[OVR_EMS_FLAGS], EMS_CLAIMED		; 3911
		jne	@@claimed		; 3916
		jmp	@@free_pages		; 3918
@@claimed:
		mov	ax, word ptr ds:[OVR_EMS_PAGE_COUNT]		; 391B
		jmp	@@done		; 391E
@@detect:
		push	ds		; 3921: open the EMM device
		push	cs		; 3922
		pop	ds		; 3923
		mov	dx, offset EMM_NAME		; 3924
		mov	ax, 3D00h		; 3927
		int	21h		; 392A
		pop	ds		; 392C
		mov	bx, ax		; 392D
		jb	@@no_ems_0		; 392F
		mov	ax, 4400h		; 3931: IOCTL: device information
		int	21h		; 3934
		jb	@@close		; 3936
		test	dx, 80h		; 3938: a device, not a file
		je	@@close		; 393C
		mov	ax, 4407h		; 393E: IOCTL: output status
		int	21h		; 3941
		jb	@@close		; 3943
		push	ax		; 3945
		mov	ah, 3Eh		; 3946
		int	21h		; 3948
		pop	ax		; 394A
		cmp	al, 0FFh		; 394B: ready
		je	@@device_ok		; 394D
@@close:
		mov	ah, 3Eh		; 394F
		int	21h		; 3951
@@no_ems_0:
		jmp	@@no_ems		; 3953
@@device_ok:
		mov	ax, 3567h		; 3956: int 67h must be set
		int	21h		; 3959
		mov	ax, es		; 395B
		or	ax, bx		; 395D
		je	@@no_ems_0		; 395F
		mov	ah, 40h		; 3961: EMS: get status
		int	67h		; 3963
		or	ah, ah		; 3965
		jne	@@no_ems_0		; 3967
		mov	byte ptr ds:[OVR_EMS_FLAGS], EMS_PRESENT		; 3969
		mov	ah, 46h		; 396E: EMS: get version
		int	67h		; 3970
		or	ah, ah		; 3972
		jne	@@no_ems_0		; 3974
		cmp	al, 32h		; 3976: 3.2 or later
		jb	@@no_ems_0		; 3978
		mov	byte ptr ds:[OVR_EMS_VERSION], al		; 397A
		mov	ah, 41h		; 397D: EMS: get page frame segment
		int	67h		; 397F
		or	ah, ah		; 3981
		jne	@@no_ems_0		; 3983
		mov	word ptr ds:[OVR_EMS_FRAME_SEG], bx		; 3985
@@free_pages:
		mov	ah, 42h		; 3989: EMS: get page counts
		int	67h		; 398B
		or	ah, ah		; 398D
		jne	@@no_ems		; 398F
		mov	word ptr ds:[OVR_EMS_PAGE_COUNT], bx		; 3991: unallocated pages
		mov	word ptr ds:[OVR_EMS_HANDLE], 0FFFFh		; 3995
		mov	ax, bx		; 399B
		jmp	short @@done		; 399D
@@no_ems:
		xor	ax, ax		; 399F (1.01: the flags are left as they are)
@@done:
		pop	di		; 39A1
		pop	si		; 39A2
		pop	ds		; 39A3
		mov	sp, bp		; 39A4
		pop	bp		; 39A6
		retf		; 39A7

; ---------------------------------------------------------------------------
; 39A8 ALLOCATE_EMS_PAGES(handle, first, pages): far pascal.  Claims EMS for the
; heap, once: pages from logical page first of handle, or of a new handle of that
; many pages when handle is 0.  Saves the page map (function 47h) and restores it
; (48h).  Returns 0 if done (or already claimed), the EMM's error code (in AH and
; AL), or -1 if there is no EMS or the calls failed.
ALLOCATE_EMS_PAGES:
		push	bp		; 39A8
		mov	bp, sp		; 39A9
		push	ds		; 39AB
		mov	ds, word ptr cs:__OVRGROUP		; 39AC
		test	byte ptr ds:[OVR_EMS_FLAGS], EMS_PRESENT		; 39B1
		jne	@@present		; 39B6
		jmp	@@fail		; 39B8
@@present:
		test	byte ptr ds:[OVR_EMS_FLAGS], EMS_CLAIMED		; 39BB
		je	@@claim		; 39C0
		xor	ax, ax		; 39C2
		jmp	@@done		; 39C4
@@claim:
		or	byte ptr ds:[OVR_EMS_FLAGS], EMS_CLAIMED		; 39C7
		mov	ax, word ptr [bp+8]		; 39CC: first
		mov	word ptr ds:[OVR_EMS_FIRST_PAGE], ax		; 39CF
		mov	bx, word ptr [bp+6]		; 39D2: pages
		mov	word ptr ds:[OVR_EMS_PAGE_COUNT], bx		; 39D5
		mov	dx, word ptr [bp+0Ah]		; 39D9: handle
		or	dx, dx		; 39DC
		jne	@@have_handle		; 39DE
		mov	ah, 43h		; 39E0: EMS: allocate BX pages
		int	67h		; 39E2
		or	ah, ah		; 39E4
		jne	@@fail		; 39E6
@@have_handle:
		mov	word ptr ds:[OVR_EMS_HANDLE], dx		; 39E8
		mov	ah, 47h		; 39EC: EMS: save page map
		int	67h		; 39EE
		or	ah, ah		; 39F0
		jne	@@fail		; 39F2
		mov	dx, word ptr ds:[OVR_EMS_HANDLE]		; 39F4
		mov	ah, 48h		; 39F8: EMS: restore page map
		int	67h		; 39FA
		mov	al, ah		; 39FC
		jmp	short @@done		; 39FE
@@fail:
		mov	ax, 0FFFFh		; 3A00
@@done:
		pop	ds		; 3A03
		pop	bp		; 3A04
		retf	6		; 3A05

; --------------------------------------------------------------------------- 3A08
; FREE_EMS_HANDLE: far, no arguments.  Frees the EMS handle if there is one and any flag is
; set, and forgets EMS.  (1.01: 2.0 frees only a handle that ALLOCATE_EMS_PAGES allocated
; itself.)
FREE_EMS_HANDLE:
		push	bp		; 3A08
		mov	bp, sp		; 3A09
		push	ds		; 3A0B
		mov	ds, word ptr cs:__OVRGROUP		; 3A0C
		cmp	byte ptr ds:[OVR_EMS_FLAGS], 0		; 3A11 (1.01: any flag)
		je	@@done		; 3A16
		mov	dx, word ptr ds:[OVR_EMS_HANDLE]		; 3A18
		or	dx, dx		; 3A1C
		js	@@done		; 3A1E
		mov	ah, 45h		; 3A20: EMS: deallocate pages
		int	67h		; 3A22
		mov	word ptr ds:[OVR_EMS_HANDLE], 0FFFFh		; 3A24
		mov	byte ptr ds:[OVR_EMS_FLAGS], 0		; 3A2A
@@done:
		pop	ds		; 3A2F
		pop	bp		; 3A30
		retf		; 3A31

; ---------------------------------------------------------------------------
; 3A32 DETECT_EXTENDED_MEMORY: far, no arguments.  Finds the extended memory the
; heap may use and returns its size in bytes in DX:AX (0 if none), setting
; OVR_EXT_MEMORY_START and OVR_EXT_MEMORY_END.  Needs a 286 or later, a DOS
; below 10 (not the OS/2 box) and an AT-class machine model byte.  With an XMS
; 2.0+ driver it allocates and locks the largest free block to learn where it
; lies, then unlocks and frees it again.  Else it takes the int 15h/88h size
; above 1M (from 110000h, past the HMA, if there is an older XMS driver) and
; moves the start up past any VDISK: one whose boot record is at 1M, and one
; whose device header the int 19h vector points at.  Once claimed it only
; returns the claimed size.  The ports have only a stub here: the local labels
; and comments of this routine are inferred from the code.
DETECT_EXTENDED_MEMORY:
		push	bp		; 3A32
		mov	bp, sp		; 3A33
		sub	sp, 22h		; 3A35: [bp-22h] DOS version, [bp-20h] boot record
		push	ds		; 3A38
		mov	ds, word ptr cs:__OVRGROUP		; 3A39
		push	si		; 3A3E
		push	di		; 3A3F
		test	byte ptr ds:[OVR_EXT_FLAGS], EXT_PRESENT		; 3A40
		je	@@first_time		; 3A45
		test	byte ptr ds:[OVR_EXT_FLAGS], EXT_CLAIMED		; 3A47
		je	@@detect		; 3A4C
		jmp	@@result		; 3A4E
@@first_time:
		mov	byte ptr ds:[OVR_EXT_FLAGS], EXT_PRESENT		; 3A51
@@detect:
		mov	word ptr ds:[OVR_EXT_MEMORY_START], 0		; 3A56: start = end = 1M
		mov	word ptr ds:[OVR_EXT_MEMORY_START+2], 10h		; 3A5C
		mov	word ptr ds:[OVR_EXT_MEMORY_END], 0		; 3A62
		mov	word ptr ds:[OVR_EXT_MEMORY_END+2], 10h		; 3A68
		push	sp		; 3A6E: an 8086 pushes SP after decrementing it,
		pop	ax		; 3A6F: a 286 or later the value before
		cmp	ax, sp		; 3A70
		jne	@@none_0		; 3A72
		mov	ah, 30h		; 3A74: DOS version
		int	21h		; 3A76
		cmp	al, 0Ah		; 3A78: 10 or more is OS/2
		jb	@@dos_ok		; 3A7A
@@none_0:
		jmp	@@none		; 3A7C
@@dos_ok:
		xchg	al, ah		; 3A7F: AH major, AL minor
		mov	word ptr [bp-22h], ax		; 3A81
		mov	ax, 0F000h		; 3A84: the BIOS machine model byte at F000:FFFE
		mov	es, ax		; 3A87
		mov	al, byte ptr es:[0FFFEh]		; 3A89
		cmp	al, 0FCh		; 3A8D: FDh..FFh: PCjr, XT, PC
		ja	@@none_0		; 3A8F
		cmp	al, 0FBh		; 3A91: a later XT
		je	@@none_0		; 3A93
		cmp	al, 0F9h		; 3A95: the Convertible
		je	@@none_0		; 3A97
		cmp	word ptr [bp-22h], 31h		; 3A99: true for any DOS: the major
		jae	@@try_xms		; 3A9D: version is in the high byte
@@int15_0:
		jmp	@@int15		; 3A9F
@@try_xms:
		mov	ax, 4300h		; 3AA2: XMS: driver installed?
		int	2Fh		; 3AA5
		cmp	al, 80h		; 3AA7
		jne	@@int15_0		; 3AA9
		mov	ax, 4310h		; 3AAB: XMS: driver entry point in ES:BX
		int	2Fh		; 3AAE
		mov	word ptr ds:[OVR_XMS_DRIVER], bx		; 3AB0
		mov	word ptr ds:[OVR_XMS_DRIVER+2], es		; 3AB4
		xor	ax, ax		; 3AB8: XMS: version, 2.0 or later
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3ABA
		cmp	ah, 2		; 3ABE
		jb	@@int15		; 3AC1
		mov	ah, 8		; 3AC3: XMS: largest free block, KB
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3AC5
		or	ax, ax		; 3AC9
		je	@@result_0		; 3ACB
		mov	si, ax		; 3ACD
		xchg	dx, ax		; 3ACF
		mov	ah, 9		; 3AD0: XMS: allocate DX KB
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3AD2
		or	ax, ax		; 3AD6
		je	@@result_0		; 3AD8
		mov	word ptr ds:[OVR_XMS_HANDLE], dx		; 3ADA
		mov	ah, 0Ch		; 3ADE: XMS: lock, DX:BX = address
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3AE0
		or	ax, ax		; 3AE4
		je	@@free_block		; 3AE6
		mov	word ptr ds:[OVR_EXT_MEMORY_START], bx		; 3AE8
		mov	word ptr ds:[OVR_EXT_MEMORY_START+2], dx		; 3AEC
		mov	ax, 400h		; 3AF0: end = start + SI KB
		mul	si		; 3AF3
		add	ax, word ptr ds:[OVR_EXT_MEMORY_START]		; 3AF5
		adc	dx, word ptr ds:[OVR_EXT_MEMORY_START+2]		; 3AF9
		mov	word ptr ds:[OVR_EXT_MEMORY_END], ax		; 3AFD
		mov	word ptr ds:[OVR_EXT_MEMORY_END+2], dx		; 3B00
@@free_block:
		mov	ah, 0Dh		; 3B04: XMS: unlock
		mov	dx, word ptr ds:[OVR_XMS_HANDLE]		; 3B06
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3B0A
		mov	ah, 0Ah		; 3B0E: XMS: free
		mov	dx, word ptr ds:[OVR_XMS_HANDLE]		; 3B10
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3B14
		mov	word ptr ds:[OVR_XMS_HANDLE], 0		; 3B18
@@result_0:
		jmp	@@result		; 3B1E
@@int15:
		mov	ah, 88h		; 3B21: int 15h: KB above 1M
		int	15h		; 3B23
		or	ax, ax		; 3B25
		jne	@@have_int15		; 3B27
@@none_1:
		jmp	@@none		; 3B29
@@have_int15:
		mov	dx, 400h		; 3B2C: end = 1M + AX KB
		mul	dx		; 3B2F
		add	dl, 10h		; 3B31
		mov	word ptr ds:[OVR_EXT_MEMORY_END], ax		; 3B34
		mov	word ptr ds:[OVR_EXT_MEMORY_END+2], dx		; 3B37
		mov	cx, word ptr ds:[OVR_XMS_DRIVER]		; 3B3B
		or	cx, word ptr ds:[OVR_XMS_DRIVER+2]		; 3B3F
		jcxz	@@read_boot_record		; 3B43
		mov	byte ptr ds:[OVR_EXT_MEMORY_START+2], 11h		; 3B45: an XMS driver: start
		mov	word ptr ds:[OVR_EXT_MEMORY_START], 0		; 3B4A: past the HMA, 110000h
@@read_boot_record:
		mov	ax, ss		; 3B50: CX:BX = linear ss:bp-20h
		mov	dx, 10h		; 3B52
		mul	dx		; 3B55
		nosmart
		lea	bx, [bp+VDISK_BOOT_BUFFER]		; 3B57
		smart
		xor	cx, cx		; 3B5A
		add	bx, ax		; 3B5C
		adc	cx, dx		; 3B5E
		mov	ax, 0		; 3B60: DX:AX = 100000h
		mov	dx, 10h		; 3B63
		mov	si, 20h		; 3B66: DI:SI = 20h bytes
		xor	di, di		; 3B69
		call	MOVE_EXTENDED_MEMORY		; 3B6B
		jb	@@none_1		; 3B6E
		nosmart
		lea	di, [bp+VDISK_BOOT_OEM_NAME]		; 3B70: a VDISK boot record at 1M?
		smart
		push	ss		; 3B73
		pop	es		; 3B74
		nosmart
		lea	si, ds:[OVR_VDISK_NAME]		; 3B75
		smart
		mov	cx, 5		; 3B79
		cld		; 3B7C
		repe cmpsb		; 3B7D
		jne	@@check_int19		; 3B7F
		mov	ax, word ptr [bp+VDISK_BOOT_SECTOR_SIZE]		; 3B81: start = 1M + its size
		mul	word ptr [bp+VDISK_BOOT_SECTORS]		; 3B84
		add	dl, 10h		; 3B87
		mov	word ptr ds:[OVR_EXT_MEMORY_START], ax		; 3B8A
		mov	byte ptr ds:[OVR_EXT_MEMORY_START+2], dl		; 3B8D
@@check_int19:
		xor	ax, ax		; 3B91: a VDISK device header where int 19h points?
		mov	es, ax		; 3B93
		mov	es, word ptr es:[19h*4+2]		; 3B95
		mov	di, VDISK_DEVICE_NAME		; 3B9A
		nosmart
		lea	si, ds:[OVR_VDISK_NAME]		; 3B9D
		smart
		mov	cx, 5		; 3BA1
		cld		; 3BA4
		repe cmpsb		; 3BA5
		jne	@@result		; 3BA7
		mov	ax, word ptr es:[VDISK_MEMORY_END]		; 3BA9: its end, 3 bytes
		mov	dl, byte ptr es:[VDISK_MEMORY_END+2]		; 3BAD
		cmp	dl, byte ptr ds:[OVR_EXT_MEMORY_START+2]		; 3BB2: above our start?
		jb	@@result		; 3BB6
		ja	@@raise_start		; 3BB8
		cmp	ax, word ptr ds:[OVR_EXT_MEMORY_START]		; 3BBA
		jbe	@@result		; 3BBE
@@raise_start:
		mov	word ptr ds:[OVR_EXT_MEMORY_START], ax		; 3BC0
		mov	byte ptr ds:[OVR_EXT_MEMORY_START+2], dl		; 3BC3
@@result:
		mov	ax, word ptr ds:[OVR_EXT_MEMORY_END]		; 3BC7: end - start
		mov	dx, word ptr ds:[OVR_EXT_MEMORY_END+2]		; 3BCA
		sub	ax, word ptr ds:[OVR_EXT_MEMORY_START]		; 3BCE
		sbb	dx, word ptr ds:[OVR_EXT_MEMORY_START+2]		; 3BD2
		jmp	short @@done		; 3BD6
@@none:
		xor	ax, ax		; 3BD8
		cwd		; 3BDA
@@done:
		pop	di		; 3BDB
		pop	si		; 3BDC
		pop	ds		; 3BDD
		mov	sp, bp		; 3BDE
		pop	bp		; 3BE0
		retf		; 3BE1

; ---------------------------------------------------------------------------
; 3BE2 CLAIM_EXTENDED_MEMORY(base, size): far pascal, longs.  With an XMS driver
; it allocates size bytes (rounded up to KB) and locks them; else it claims memory
; from base the VDISK way: hooks the int 19h vector to the fake VDISK header
; (BCC_SEG_50) and writes the claimed range into it, so later programs that look
; for VDISK leave it alone.  Sets OVR_EXT_MEMORY_START and END.  Returns 0 (also
; if already claimed), or -1 on failure or before DETECT_EXTENDED_MEMORY.
CLAIM_EXTENDED_MEMORY:
		push	bp		; 3BE2
		mov	bp, sp		; 3BE3
		push	ds		; 3BE5
		mov	ds, word ptr cs:__OVRGROUP		; 3BE6
		push	si		; 3BEB
		push	di		; 3BEC
		test	byte ptr ds:[OVR_EXT_FLAGS], EXT_PRESENT		; 3BED
		jne	@@present		; 3BF2
		jmp	@@fail		; 3BF4
@@present:
		test	byte ptr ds:[OVR_EXT_FLAGS], EXT_CLAIMED		; 3BF7
		je	@@claim		; 3BFC
		xor	ax, ax		; 3BFE
		jmp	@@done		; 3C00
@@claim:
		or	byte ptr ds:[OVR_EXT_FLAGS], EXT_CLAIMED		; 3C03
		mov	ax, word ptr [bp+0Ah]		; 3C08: DX:AX = base
		mov	dx, word ptr [bp+0Ch]		; 3C0B
		mov	si, word ptr [bp+6]		; 3C0E: DI:SI = size
		mov	di, word ptr [bp+8]		; 3C11
		mov	bx, word ptr ds:[OVR_XMS_DRIVER]		; 3C14
		or	bx, word ptr ds:[OVR_XMS_DRIVER+2]		; 3C18
		je	@@vdisk		; 3C1C
		mov	ax, si		; 3C1E: KB, rounded up
		mov	dx, di		; 3C20
		add	ax, 3FFh		; 3C22
		adc	dx, 0		; 3C25
		mov	bx, 400h		; 3C28
		div	bx		; 3C2B
		xchg	dx, ax		; 3C2D
		mov	ah, 9		; 3C2E: XMS: allocate DX KB
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3C30
		or	ax, ax		; 3C34
		je	@@fail_0		; 3C36
		mov	word ptr ds:[OVR_XMS_HANDLE], dx		; 3C38
		mov	ah, 0Ch		; 3C3C: XMS: lock, DX:BX = address
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3C3E
		or	ax, ax		; 3C42
		je	@@fail_0		; 3C44
		mov	word ptr ds:[OVR_EXT_MEMORY_START], bx		; 3C46
		mov	word ptr ds:[OVR_EXT_MEMORY_START+2], dx		; 3C4A
		mov	word ptr ds:[OVR_XMS_BASE], bx		; 3C4E
		mov	word ptr ds:[OVR_XMS_BASE+2], dx		; 3C52
		mov	ax, bx		; 3C56
		add	ax, si		; 3C58
		adc	dx, di		; 3C5A
		jmp	short @@set_end		; 3C5C
@@fail_0:
		jmp	@@fail		; 3C5E
@@vdisk:
		mov	word ptr ds:[OVR_EXT_MEMORY_START], ax		; 3C61
		mov	word ptr ds:[OVR_EXT_MEMORY_START+2], dx		; 3C64
		xor	bx, bx		; 3C68: ES = segment 0, the vectors
		mov	es, bx		; 3C6A
		push	ds		; 3C6C
		mov	bx,seg BCC_SEG_50		; 3C6D
		mov	ds, bx		; 3C70
		mov	bx, word ptr es:[19h*4]		; 3C72: save int 19h
		mov	word ptr ds:[VDISK_SAVED_INT19], bx		; 3C77
		mov	bx, word ptr es:[19h*4+2]		; 3C7B
		mov	word ptr ds:[VDISK_SAVED_INT19+2], bx		; 3C80
		mov	word ptr es:[19h*4], VDISK_INT19_HANDLER		; 3C84: point it at the
		mov	word ptr es:[19h*4+2],seg BCC_SEG_50		; 3C8B: VDISK header
		mov	word ptr ds:[VDISK_FREE_START], ax		; 3C92: the header's start of free memory
		mov	byte ptr ds:[VDISK_FREE_START+2], dl		; 3C95
		add	ax, si		; 3C99
		adc	dx, di		; 3C9B
		mov	word ptr ds:[VDISK_MEMORY_END], ax		; 3C9D: and its end
		mov	byte ptr ds:[VDISK_MEMORY_END+2], dl		; 3CA0
		pop	ds		; 3CA4
@@set_end:
		mov	word ptr ds:[OVR_EXT_MEMORY_END], ax		; 3CA5
		mov	word ptr ds:[OVR_EXT_MEMORY_END+2], dx		; 3CA8
		xor	ax, ax		; 3CAC
		jmp	short @@done		; 3CAE
@@fail:
		mov	ax, 0FFFFh		; 3CB0
@@done:
		pop	di		; 3CB3
		pop	si		; 3CB4
		pop	ds		; 3CB5
		pop	bp		; 3CB6
		retf	8		; 3CB7

; ---------------------------------------------------------------------------
; 3CBA OVR_RELEASE_EXT_MEMORY: far, no arguments.  Unlocks and frees the XMS
; block, or puts the int 19h vector back if it still points at the VDISK header.
OVR_RELEASE_EXT_MEMORY:
		push	bp		; 3CBA
		mov	bp, sp		; 3CBB
		push	ds		; 3CBD
		mov	ds, word ptr cs:__OVRGROUP		; 3CBE
		cmp	byte ptr ds:[OVR_EXT_FLAGS], 0		; 3CC3
		je	@@done		; 3CC8
		cmp	word ptr ds:[OVR_XMS_HANDLE], 0		; 3CCA
		je	@@vdisk		; 3CCF
		mov	ah, 0Dh		; 3CD1: XMS: unlock
		mov	dx, word ptr ds:[OVR_XMS_HANDLE]		; 3CD3
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3CD7
		mov	ah, 0Ah		; 3CDB: XMS: free
		mov	dx, word ptr ds:[OVR_XMS_HANDLE]		; 3CDD
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3CE1
		jmp	short @@done		; 3CE5
@@vdisk:
		xor	ax, ax		; 3CE7
		mov	es, ax		; 3CE9
		mov	ax, word ptr es:[19h*4+2]		; 3CEB
		cmp	ax,seg BCC_SEG_50		; 3CEF
		jne	@@done		; 3CF2
		push	ds		; 3CF4
		mov	ds, ax		; 3CF5
		mov	ax, word ptr ds:[VDISK_SAVED_INT19]		; 3CF7: the saved int 19h
		mov	word ptr es:[19h*4], ax		; 3CFA
		mov	ax, word ptr ds:[VDISK_SAVED_INT19+2]		; 3CFE
		mov	word ptr es:[19h*4+2], ax		; 3D01
		pop	ds		; 3D05
		mov	byte ptr ds:[OVR_EXT_FLAGS], 0		; 3D06
@@done:
		pop	ds		; 3D0B
		pop	bp		; 3D0C
		retf		; 3D0D

; ---------------------------------------------------------------------------
; 3D0E MOVE_EXTENDED_MEMORY: near, register arguments.  Block move: DI:SI bytes
; (rounded up to even) from linear DX:AX to linear CX:BX.  Uses XMS function 0Bh
; when there is an XMS block (addresses under 1M as segment:offset), else int 15h
; function 87h.  Returns AX = 0, or carry set and AX = -1 on error.
MOVE_EXTENDED_MEMORY:
		push	ds		; 3D0E
		push	es		; 3D0F
		add	si, 1		; 3D10
		adc	di, 0		; 3D13
		and	si, 0FFFEh		; 3D16
		cld		; 3D19
		mov	ds, word ptr cs:__OVRGROUP		; 3D1A
		cmp	word ptr ds:[OVR_XMS_HANDLE], 0		; 3D1F
		je	@@int15		; 3D24
		mov	word ptr ds:[XMS_MOVE_LENGTH], si		; 3D26
		mov	word ptr ds:[XMS_MOVE_LENGTH+2], di		; 3D2A
		cmp	dl, 10h		; 3D2E: source at 1M or above:
		jb	@@source_low		; 3D31
		mov	si, word ptr ds:[OVR_XMS_HANDLE]		; 3D33: an offset in our block
		mov	word ptr ds:[XMS_MOVE_SRC_HANDLE], si		; 3D37
		sub	ax, word ptr ds:[OVR_XMS_BASE]		; 3D3B
		sbb	dx, word ptr ds:[OVR_XMS_BASE+2]		; 3D3F
		jmp	@@source_set		; 3D43
@@source_low:
		mov	word ptr ds:[XMS_MOVE_SRC_HANDLE], 0		; 3D46: segment:offset,
		ror	dx, 4		; 3D4C: bits 16..19 become the segment's top
@@source_set:
		mov	word ptr ds:[XMS_MOVE_SRC_OFFSET], ax		; 3D4F
		mov	word ptr ds:[XMS_MOVE_SRC_OFFSET+2], dx		; 3D52
		cmp	cl, 10h		; 3D56: the same for the destination
		jb	@@dest_low		; 3D59
		mov	si, word ptr ds:[OVR_XMS_HANDLE]		; 3D5B
		mov	word ptr ds:[XMS_MOVE_DST_HANDLE], si		; 3D5F
		sub	bx, word ptr ds:[OVR_XMS_BASE]		; 3D63
		sbb	cx, word ptr ds:[OVR_XMS_BASE+2]		; 3D67
		jmp	@@dest_set		; 3D6B
@@dest_low:
		mov	word ptr ds:[XMS_MOVE_DST_HANDLE], 0		; 3D6E
		ror	cx, 4		; 3D74
@@dest_set:
		mov	word ptr ds:[XMS_MOVE_DST_OFFSET], bx		; 3D77
		mov	word ptr ds:[XMS_MOVE_DST_OFFSET+2], cx		; 3D7B
		mov	ah, 0Bh		; 3D7F: XMS: move
		nosmart
		lea	si, ds:[XMS_MOVE_LENGTH]		; 3D81
		smart
		call	dword ptr ds:[OVR_XMS_DRIVER]		; 3D85
		or	ax, ax		; 3D89
		jne	@@ok		; 3D8B
		stc		; 3D8D
		jmp	short @@error		; 3D8E
@@int15:
		shr	di, 1		; 3D90: words
		rcr	si, 1		; 3D92
		mov	word ptr ds:[GDT_SOURCE_BASE], ax		; 3D94
		mov	byte ptr ds:[GDT_SOURCE_BASE_HI], dl		; 3D97
		mov	word ptr ds:[GDT_DEST_BASE], bx		; 3D9B
		mov	byte ptr ds:[GDT_DEST_BASE_HI], cl		; 3D9F
		mov	cx, si		; 3DA3
		nosmart
		lea	si, ds:[XMS_MOVE_LENGTH]		; 3DA5: ES:SI = the GDT
		smart
		push	ds		; 3DA9
		pop	es		; 3DAA
		mov	ah, 87h		; 3DAB: int 15h: move extended memory
		int	15h		; 3DAD
		jae	@@ok		; 3DAF
@@error:
		sbb	ax, ax		; 3DB1
		stc		; 3DB3
		jmp	short @@done		; 3DB4
@@ok:
		xor	ax, ax		; 3DB6
@@done:
		pop	es		; 3DB8
		pop	ds		; 3DB9
		ret		; 3DBA

; 3DBB: two empty far routines (names from the ports).
EMPTY_FAR_STUB_1:
		retf		; 3DBB: empty far stub
EMPTY_FAR_STUB_2:
		retf		; 3DBC: empty far stub
CALLBACK_TABLE_SEG	dw	0		; 3DBD: segment of the callback table (REGISTER_FAR_CALLBACK),
					; set by POOL_INIT through the far pointer below
CALLBACK_TABLE_PTR_SEG	dw	0		; 3DBF: CS, stored at start-up (HEAPMAIN.C), so
					; cs:445D can be passed as a far pointer

; ---------------------------------------------------------------------------
; 3DC1 RH_DISPATCH_NODE(node, ...): near.  Takes its own return address off and
; puts it in place of the node argument, the word 8 bytes up, then calls far the
; callback that the node's byte at 12h numbers, leaving the other arguments for
; it.  The callback's own return then goes back to our caller.
RH_DISPATCH_NODE:
		pop	ax		; 3DC1
		mov	bx, sp		; 3DC2
		xchg	word ptr ss:[bx+8], ax		; 3DC4: AX = node
		mov	bx, ax		; 3DC8
		mov	bl, byte ptr [bx+12h]		; 3DCA: the node's callback number
		xor	bh, bh		; 3DCD
		shl	bx, 1		; 3DCF
		shl	bx, 1		; 3DD1
		mov	es, word ptr cs:CALLBACK_TABLE_SEG		; 3DD3
		call	dword ptr es:[bx]		; 3DD8
		ret		; 3DDB

; ---------------------------------------------------------------------------
; 3DDC REGISTER_FAR_CALLBACK(info): near pascal, info a far pointer.  Returns the
; callback's number in the table, adding it if it is not there: the table starts
; with 16 bytes (POOL_INIT on first use) and grows 16 bytes at a time
; (CHANGE_HEAP_NODE_MODE, resize) up to 256 bytes.  Entry 0 is never used: the
; first one added is 1.  Returns 0 if the table could not be made or is full.
REGISTER_FAR_CALLBACK:
		push	bp		; 3DDC
		mov	bp, sp		; 3DDD
		push	ds		; 3DDF
		mov	ds, word ptr cs:__OVRGROUP		; 3DE0
		mov	cx, word ptr cs:CALLBACK_TABLE_SEG		; 3DE5
		jcxz	@@new_table		; 3DEA
		mov	es, cx		; 3DEC
		mov	ax, word ptr [bp+4]		; 3DEE: DX:AX = info
		mov	dx, word ptr [bp+6]		; 3DF1
		mov	cx, word ptr ds:[OVR_CALLBACK_USED]		; 3DF4
		shr	cx, 1		; 3DF8
		shr	cx, 1		; 3DFA
		xor	bx, bx		; 3DFC
@@search:
		cmp	word ptr es:[bx+2], dx		; 3DFE
		jne	@@next		; 3E02
		cmp	word ptr es:[bx], ax		; 3E04
		je	@@found		; 3E07
@@next:
		add	bx, 4		; 3E09
		loop	@@search		; 3E0C
		mov	bx, word ptr ds:[OVR_CALLBACK_USED]		; 3E0E
		cmp	bx, word ptr ds:[OVR_CALLBACK_CAPACITY]		; 3E12
		jb	@@add		; 3E16
		cmp	bx, 100h		; 3E18
		jb	@@grow		; 3E1C
		xor	bx, bx		; 3E1E: full
		jmp	@@return		; 3E20
@@grow:
		mov	ax, 1000h		; 3E23: mode and mask: resize
		push	ax		; 3E26
		push	ax		; 3E27
		push	word ptr cs:CALLBACK_TABLE_PTR_SEG		; 3E28
		mov	ax, offset CALLBACK_TABLE_SEG		; 3E2D
		push	ax		; 3E30
		add	bx, 10h		; 3E31
		push	bx		; 3E34
		call	far ptr CHANGE_HEAP_NODE_MODE		; 3E35
		xor	bx, bx		; 3E3A
		or	ax, ax		; 3E3C
		jne	@@return		; 3E3E
@@add:
		mov	es, word ptr cs:CALLBACK_TABLE_SEG		; 3E40
		mov	bx, word ptr ds:[OVR_CALLBACK_USED]		; 3E45
		mov	ax, word ptr [bp+4]		; 3E49
		mov	word ptr es:[bx], ax		; 3E4C
		mov	ax, word ptr [bp+6]		; 3E4F
		mov	word ptr es:[bx+2], ax		; 3E52
		add	word ptr ds:[OVR_CALLBACK_USED], 4		; 3E56
@@found:
		shr	bx, 1		; 3E5B
		shr	bx, 1		; 3E5D
@@return:
		mov	ax, bx		; 3E5F
		pop	ds		; 3E61
		pop	bp		; 3E62
		ret	4		; 3E63
@@new_table:
		mov	es, word ptr cs:HEAP_PROGRAM_DS		; 3E66: with no default owner tag
		mov	al, byte ptr es:[DGROUP:HEAP_DEFAULT_OWNER_TAG]		; 3E6B
		push	ax		; 3E6F
		mov	byte ptr es:[DGROUP:HEAP_DEFAULT_OWNER_TAG], 0		; 3E70
		push	word ptr cs:CALLBACK_TABLE_PTR_SEG		; 3E76
		mov	ax, offset CALLBACK_TABLE_SEG		; 3E7B
		push	ax		; 3E7E
		mov	ax, 10h		; 3E7F
		push	ax		; 3E82
		call	far ptr POOL_INIT		; 3E83
		mov	es, word ptr cs:HEAP_PROGRAM_DS		; 3E88
		pop	bx		; 3E8D
		mov	byte ptr es:[DGROUP:HEAP_DEFAULT_OWNER_TAG], bl		; 3E8E
		xor	bx, bx		; 3E93
		or	ax, ax		; 3E95
		jne	@@return		; 3E97
		mov	word ptr ds:[OVR_CALLBACK_CAPACITY], 10h		; 3E99
		mov	word ptr ds:[OVR_CALLBACK_USED], 4		; 3E9F: skip entry 0
		jmp	@@add		; 3EA5

; ---------------------------------------------------------------------------
; 3EA7 NODE_MODE_SHIM_SIZED, 3EBE NODE_MODE_SHIM: jumped to by the mode stubs
; below with DX = mode and AX = mask.  The stub was called far with (handle, size)
; or (handle) on the stack, pascal; the shim rebuilds the frame as
; CHANGE_HEAP_NODE_MODE(mode, mask, handle, size), size 0 for the short form, and
; jumps there, so it returns straight to the stub's caller.
NODE_MODE_SHIM_SIZED:
		mov	bx, sp		; 3EA7
		xchg	word ptr ss:[bx+8], dx		; 3EA9: mode for the handle's segment
		xchg	word ptr ss:[bx+6], ax		; 3EAD: mask for its offset
		pop	bx		; 3EB1: the return address
		pop	es		; 3EB2
		pop	cx		; 3EB3: size
		push	dx		; 3EB4
		push	ax		; 3EB5
		push	cx		; 3EB6
		push	es		; 3EB7
		push	bx		; 3EB8
		jmp	far ptr CHANGE_HEAP_NODE_MODE		; 3EB9
NODE_MODE_SHIM:
		mov	bx, sp		; 3EBE
		xchg	word ptr ss:[bx+6], dx		; 3EC0
		xchg	word ptr ss:[bx+4], ax		; 3EC4
		pop	bx		; 3EC8
		pop	es		; 3EC9
		push	dx		; 3ECA
		push	ax		; 3ECB
		xor	cx, cx		; 3ECC: size 0
		push	cx		; 3ECE
		push	es		; 3ECF
		push	bx		; 3ED0
		jmp	far ptr CHANGE_HEAP_NODE_MODE		; 3ED1

; ---------------------------------------------------------------------------
; 3ED6..3F31: far entries, each CHANGE_HEAP_NODE_MODE with one mode and mask.
; Mode bits are set where they are in mask; the ones in mask but not in mode are
; cleared.  1000h resizes, 8 and 10h fix the block at the low or high end.  Only
; RESIZE_POOL_BLOCK and FIX_HEAP_NODE_LOW are public here; the other names are
; BCCX's (M00_05.ASM) and are local labels.
RESIZE_POOL_BLOCK:			; (handle, size): resize
		mov	dx, 1000h		; 3ED6
		mov	ax, dx		; 3ED9
		jmp	NODE_MODE_SHIM_SIZED		; 3EDB
HEAP_MODE_SET_BIT5:			; (handle)
		mov	dx, 20h		; 3EDD
		mov	ax, dx		; 3EE0
		jmp	NODE_MODE_SHIM		; 3EE2
HEAP_MODE_CLEAR_BIT5:			; (handle)
		xor	dx, dx		; 3EE4
		mov	ax, 20h		; 3EE6
		jmp	NODE_MODE_SHIM		; 3EE9
HEAP_MODE_SET_BIT13:			; (handle)
		mov	dx, 2000h		; 3EEB
		mov	ax, dx		; 3EEE
		jmp	NODE_MODE_SHIM		; 3EF0
FIX_HEAP_NODE_LOW:			; (handle)
		mov	dx, 8		; 3EF2
		mov	ax, dx		; 3EF5
		jmp	NODE_MODE_SHIM		; 3EF7
FIX_HEAP_NODE_HIGH:			; (handle)
		mov	dx, 10h		; 3EF9
		mov	ax, dx		; 3EFC
		jmp	NODE_MODE_SHIM		; 3EFE
UNFIX_HEAP_NODE:			; (handle): clear 8 and 10h
		xor	dx, dx		; 3F00
		mov	ax, 18h		; 3F02
		jmp	NODE_MODE_SHIM		; 3F05
RESIZE_FIXED_LOW:			; (handle, size)
		mov	dx, 808h		; 3F07
		mov	ax, dx		; 3F0A
		jmp	NODE_MODE_SHIM_SIZED		; 3F0C
RESIZE_FIXED_HIGH:			; (handle, size)
		mov	dx, 810h		; 3F0E
		mov	ax, dx		; 3F11
		jmp	NODE_MODE_SHIM_SIZED		; 3F13
HEAP_MODE_SET_BIT13_FIX_LOW:		; (handle)
		mov	dx, 2008h		; 3F15
		mov	ax, dx		; 3F18
		jmp	NODE_MODE_SHIM		; 3F1A
HEAP_MODE_SET_BIT6:			; (handle)
		mov	dx, 40h		; 3F1C
		mov	ax, dx		; 3F1F
		jmp	NODE_MODE_SHIM		; 3F21
HEAP_MODE_SET_BITS5_6:			; (handle)
		mov	dx, 60h		; 3F23
		mov	ax, dx		; 3F26
		jmp	NODE_MODE_SHIM		; 3F28
HEAP_MODE_CLEAR_BIT6:			; (handle)
		xor	dx, dx		; 3F2A
		mov	ax, 40h		; 3F2C
		jmp	NODE_MODE_SHIM		; 3F2F
FREE_HANDLE_BLOCK_JUMP:
		jmp	far ptr FREE_HANDLE_BLOCK		; 3F31

CODE2		ends
		end
