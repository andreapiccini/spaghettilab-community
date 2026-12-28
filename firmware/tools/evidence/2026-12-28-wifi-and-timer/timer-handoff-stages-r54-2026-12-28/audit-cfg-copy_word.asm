
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806e4 <copy_word>:
403806e4:	006136        	entry	a1, 48
403806e7:	02a8      	l32i.n	a10, a2, 0
403806e9:	12b8      	l32i.n	a11, a2, 4
403806eb:	0a88      	l32i.n	a8, a10, 0
403806ed:	090c      	movi.n	a9, 0
403806ef:	0199      	s32i.n	a9, a1, 0
403806f1:	03cd      	mov.n	a12, a3
403806f3:	01ed      	mov.n	a14, a1
403806f5:	4d0c      	movi.n	a13, 4
403806f7:	0008e0        	callx8	a8
403806fa:	0198      	l32i.n	a9, a1, 0
403806fc:	280c      	movi.n	a8, 2
403806fe:	042090        	extui	a2, a9, 0, 1
40380701:	109980        	and	a9, a9, a8
40380704:	208280        	or	a8, a2, a8
40380707:	932890        	movnez	a2, a8, a9
4038070a:	f01d      	retw.n
