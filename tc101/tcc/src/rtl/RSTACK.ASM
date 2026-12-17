; /* target: seg000_RSTACK */
; /* opts: /ml */
;
; seg000:037E, 0x21 bytes, Borland run-time library (hand-written assembly). F_SPUSH@
; (Borland's struct push helper): makes room for CX bytes on the caller's stack below the
; return address and copies them there from DX:AX, for passing a structure by value.

; 1.01: the public is F_SPUSH@, the name TCC 1.01 objects call and symbols.tsv
; uses (bc20 calls it BCC_RUNTIME_BUILD and aliases F_SPUSH@ to it in exhume.toml).

DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
_DATA		ends
_BSS		segment word public 'BSS'
_BSS		ends
CODE0	segment byte public 'CODE'
		assume	cs:CODE0,ds:DGROUP
		public	F_SPUSH@
F_SPUSH@	proc	far
		pop	BX
		pop	ES
		sub	SP,CX
		push	ES
		push	BX
		push	DI
		push	DS
		mov	DI,SP
		add	DI,8
		mov	BX,SS
		mov	ES,BX
		mov	DS,DX
		xchg	AX,SI
		cld
		shr	CX,1
		rep	movsw
		adc	CX,CX
		rep	movsb
		xchg	AX,SI
		pop	DS
		pop	DI
		retf
F_SPUSH@	endp
CODE0	ends
		end
