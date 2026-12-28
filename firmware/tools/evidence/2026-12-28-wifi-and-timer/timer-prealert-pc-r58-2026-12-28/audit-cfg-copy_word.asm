
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806f8 <copy_word>:
403806f8:	006136        	entry	a1, 48
403806fb:	02a8      	l32i.n	a10, a2, 0
403806fd:	12b8      	l32i.n	a11, a2, 4
403806ff:	0a88      	l32i.n	a8, a10, 0
40380701:	090c      	movi.n	a9, 0
40380703:	0199      	s32i.n	a9, a1, 0
40380705:	03cd      	mov.n	a12, a3
40380707:	01ed      	mov.n	a14, a1
40380709:	4d0c      	movi.n	a13, 4
4038070b:	0008e0        	callx8	a8
4038070e:	0198      	l32i.n	a9, a1, 0
40380710:	280c      	movi.n	a8, 2
40380712:	042090        	extui	a2, a9, 0, 1
40380715:	109980        	and	a9, a9, a8
40380718:	208280        	or	a8, a2, a8
4038071b:	932890        	movnez	a2, a8, a9
4038071e:	f01d      	retw.n
