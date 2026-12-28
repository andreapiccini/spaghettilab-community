
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403807b8 <reset_encoder>:
403807b8:	004136        	entry	a1, 32
403807bb:	10c292        	addi	a9, a2, 16
403807be:	0a0c      	movi.n	a10, 0
403807c0:	680c      	movi.n	a8, 6
403807c2:	048876        	loop	a8, 403807ca <reset_encoder+0x12>
403807c5:	09a9      	s32i.n	a10, a9, 0
403807c7:	04c992        	addi	a9, a9, 4
403807ca:	0322a2        	l32i	a10, a2, 12
403807cd:	0044e5        	call8	40380c1c <rmt_encoder_reset>
403807d0:	202aa0        	or	a2, a10, a10
403807d3:	f01d      	retw.n
