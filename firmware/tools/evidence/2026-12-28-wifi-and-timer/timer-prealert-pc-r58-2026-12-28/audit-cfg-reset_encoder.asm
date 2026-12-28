
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403807a0 <reset_encoder>:
403807a0:	004136        	entry	a1, 32
403807a3:	10c292        	addi	a9, a2, 16
403807a6:	0a0c      	movi.n	a10, 0
403807a8:	680c      	movi.n	a8, 6
403807aa:	048876        	loop	a8, 403807b2 <reset_encoder+0x12>
403807ad:	09a9      	s32i.n	a10, a9, 0
403807af:	04c992        	addi	a9, a9, 4
403807b2:	0322a2        	l32i	a10, a2, 12
403807b5:	0044e5        	call8	40380c04 <rmt_encoder_reset>
403807b8:	202aa0        	or	a2, a10, a10
403807bb:	f01d      	retw.n
