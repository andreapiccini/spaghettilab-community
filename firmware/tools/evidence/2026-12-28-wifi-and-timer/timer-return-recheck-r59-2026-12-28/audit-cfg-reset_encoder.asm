
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038076c <reset_encoder>:
4038076c:	004136        	entry	a1, 32
4038076f:	10c292        	addi	a9, a2, 16
40380772:	0a0c      	movi.n	a10, 0
40380774:	680c      	movi.n	a8, 6
40380776:	048876        	loop	a8, 4038077e <reset_encoder+0x12>
40380779:	09a9      	s32i.n	a10, a9, 0
4038077b:	04c992        	addi	a9, a9, 4
4038077e:	0322a2        	l32i	a10, a2, 12
40380781:	0044e5        	call8	40380bd0 <rmt_encoder_reset>
40380784:	202aa0        	or	a2, a10, a10
40380787:	f01d      	retw.n
