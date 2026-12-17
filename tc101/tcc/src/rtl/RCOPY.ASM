; /* target: seg000_RCOPY */
; /* opts: /ml */
;
; seg000:03BE, 0x16 bytes, Borland run-time library (hand-written assembly). F_SCOPY@
; (Borland's struct copy helper): copies CX bytes from the far pointer at [bp+6] to the far
; pointer at [bp+0Ah]; ret 8.

; 1.01: the public is F_SCOPY@, the name TCC 1.01 objects call and symbols.tsv
; uses (bc20 calls it BCC_RUNTIME_COPY and aliases F_SCOPY@ to it in exhume.toml).

DGROUP		group	_DATA,_BSS
_DATA		segment word public 'DATA'
_DATA		ends
_BSS		segment word public 'BSS'
_BSS		ends
CODE0	segment byte public 'CODE'
		assume	cs:CODE0,ds:DGROUP
		public	F_SCOPY@
F_SCOPY@	proc	far
		push	BP
		mov	BP,SP
		push	DS
		push	DI
		push	SI
		lds	SI,[BP+6]
		les	DI,[BP+0Ah]
		cld
		rep	movsb
		pop	SI
		pop	DI
		pop	DS
		pop	BP
		retf	8
F_SCOPY@	endp
CODE0	ends
		end
