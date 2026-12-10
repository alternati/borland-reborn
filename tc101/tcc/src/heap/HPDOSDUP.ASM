; /* target: seg002_RHDOSDUP */
; /* opts: /ml */
;
; 1.01: TCC.EXE's seg002 498C..499E (file 5E1C), the last bytes of the segment, after
; HPDOSCLS.C.  2.0 has the same routine at the head of OVRMGR.ASM (CODE_2:4682, where
; the overlay manager follows HPDOSCLS); 1.01 links the overlay manager before the DOS
; wrappers (OVRMGR at 3F3B) and keeps this routine here, so it is a module of its own,
; written as HPDOSIO.ASM's wrappers are.  Code unchanged from 2.0.
;
; RH_DOS_DUP(handle): near pascal.  DOS function 45h, duplicate a handle.  Returns the
; new handle, or -1 with carry set.  HEAPMAIN.C's swap code calls it.

CODE2		segment byte public 'CODE'
		assume	cs:CODE2

		public	RH_DOS_DUP

RH_DOS_DUP	proc	near
		push	bp
		mov	bp,sp
		mov	bx,[bp+4]		; handle
		mov	ah,45h
		int	21h
		jae	duplicated
		sbb	ax,ax			; -1
duplicated:
		pop	bp
		ret	2
RH_DOS_DUP	endp

CODE2		ends

DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
_DATA		ends
_BSS		segment word public 'BSS'
_BSS		ends
		end
