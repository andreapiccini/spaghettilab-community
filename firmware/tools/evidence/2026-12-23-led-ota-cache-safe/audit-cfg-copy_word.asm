
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038050c <copy_word>:
4038050c:	006136        	entry	a1, 48
4038050f:	02a8      	l32i.n	a10, a2, 0
40380511:	12b8      	l32i.n	a11, a2, 4
40380513:	0a88      	l32i.n	a8, a10, 0
40380515:	090c      	movi.n	a9, 0
40380517:	03cd      	mov.n	a12, a3
40380519:	0199      	s32i.n	a9, a1, 0
4038051b:	01ed      	mov.n	a14, a1
4038051d:	4d0c      	movi.n	a13, 4
4038051f:	0008e0        	callx8	a8
40380522:	0128      	l32i.n	a2, a1, 0
40380524:	142020        	extui	a2, a2, 0, 2
40380527:	f01d      	retw.n
