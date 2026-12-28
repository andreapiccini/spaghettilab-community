
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380774 <reset_encoder>:
40380774:	004136        	entry	a1, 32
40380777:	10c292        	addi	a9, a2, 16
4038077a:	0a0c      	movi.n	a10, 0
4038077c:	680c      	movi.n	a8, 6
4038077e:	048876        	loop	a8, 40380786 <reset_encoder+0x12>
40380781:	09a9      	s32i.n	a10, a9, 0
40380783:	04c992        	addi	a9, a9, 4
40380786:	0322a2        	l32i	a10, a2, 12
40380789:	0044e5        	call8	40380bd8 <rmt_encoder_reset>
4038078c:	202aa0        	or	a2, a10, a10
4038078f:	f01d      	retw.n
