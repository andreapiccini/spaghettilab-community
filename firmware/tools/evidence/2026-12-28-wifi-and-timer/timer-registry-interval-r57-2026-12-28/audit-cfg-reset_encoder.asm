
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380794 <reset_encoder>:
40380794:	004136        	entry	a1, 32
40380797:	10c292        	addi	a9, a2, 16
4038079a:	0a0c      	movi.n	a10, 0
4038079c:	680c      	movi.n	a8, 6
4038079e:	048876        	loop	a8, 403807a6 <reset_encoder+0x12>
403807a1:	09a9      	s32i.n	a10, a9, 0
403807a3:	04c992        	addi	a9, a9, 4
403807a6:	0322a2        	l32i	a10, a2, 12
403807a9:	0044e5        	call8	40380bf8 <rmt_encoder_reset>
403807ac:	202aa0        	or	a2, a10, a10
403807af:	f01d      	retw.n
