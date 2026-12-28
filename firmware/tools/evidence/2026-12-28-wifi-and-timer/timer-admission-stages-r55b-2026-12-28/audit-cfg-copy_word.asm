
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806cc <copy_word>:
403806cc:	006136        	entry	a1, 48
403806cf:	02a8      	l32i.n	a10, a2, 0
403806d1:	12b8      	l32i.n	a11, a2, 4
403806d3:	0a88      	l32i.n	a8, a10, 0
403806d5:	090c      	movi.n	a9, 0
403806d7:	0199      	s32i.n	a9, a1, 0
403806d9:	03cd      	mov.n	a12, a3
403806db:	01ed      	mov.n	a14, a1
403806dd:	4d0c      	movi.n	a13, 4
403806df:	0008e0        	callx8	a8
403806e2:	0198      	l32i.n	a9, a1, 0
403806e4:	280c      	movi.n	a8, 2
403806e6:	042090        	extui	a2, a9, 0, 1
403806e9:	109980        	and	a9, a9, a8
403806ec:	208280        	or	a8, a2, a8
403806ef:	932890        	movnez	a2, a8, a9
403806f2:	f01d      	retw.n
