
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380710 <copy_word>:
40380710:	006136        	entry	a1, 48
40380713:	02a8      	l32i.n	a10, a2, 0
40380715:	12b8      	l32i.n	a11, a2, 4
40380717:	0a88      	l32i.n	a8, a10, 0
40380719:	090c      	movi.n	a9, 0
4038071b:	0199      	s32i.n	a9, a1, 0
4038071d:	03cd      	mov.n	a12, a3
4038071f:	01ed      	mov.n	a14, a1
40380721:	4d0c      	movi.n	a13, 4
40380723:	0008e0        	callx8	a8
40380726:	0198      	l32i.n	a9, a1, 0
40380728:	280c      	movi.n	a8, 2
4038072a:	042090        	extui	a2, a9, 0, 1
4038072d:	109980        	and	a9, a9, a8
40380730:	208280        	or	a8, a2, a8
40380733:	932890        	movnez	a2, a8, a9
40380736:	f01d      	retw.n
