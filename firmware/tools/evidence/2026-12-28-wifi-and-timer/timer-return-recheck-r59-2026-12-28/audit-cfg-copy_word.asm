
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806c4 <copy_word>:
403806c4:	006136        	entry	a1, 48
403806c7:	02a8      	l32i.n	a10, a2, 0
403806c9:	12b8      	l32i.n	a11, a2, 4
403806cb:	0a88      	l32i.n	a8, a10, 0
403806cd:	090c      	movi.n	a9, 0
403806cf:	0199      	s32i.n	a9, a1, 0
403806d1:	03cd      	mov.n	a12, a3
403806d3:	01ed      	mov.n	a14, a1
403806d5:	4d0c      	movi.n	a13, 4
403806d7:	0008e0        	callx8	a8
403806da:	0198      	l32i.n	a9, a1, 0
403806dc:	280c      	movi.n	a8, 2
403806de:	042090        	extui	a2, a9, 0, 1
403806e1:	109980        	and	a9, a9, a8
403806e4:	208280        	or	a8, a2, a8
403806e7:	932890        	movnez	a2, a8, a9
403806ea:	f01d      	retw.n
