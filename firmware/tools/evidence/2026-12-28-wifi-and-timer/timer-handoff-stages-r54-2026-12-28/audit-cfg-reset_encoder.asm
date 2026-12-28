
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038078c <reset_encoder>:
4038078c:	004136        	entry	a1, 32
4038078f:	10c292        	addi	a9, a2, 16
40380792:	0a0c      	movi.n	a10, 0
40380794:	680c      	movi.n	a8, 6
40380796:	048876        	loop	a8, 4038079e <reset_encoder+0x12>
40380799:	09a9      	s32i.n	a10, a9, 0
4038079b:	04c992        	addi	a9, a9, 4
4038079e:	0322a2        	l32i	a10, a2, 12
403807a1:	0044e5        	call8	40380bf0 <rmt_encoder_reset>
403807a4:	202aa0        	or	a2, a10, a10
403807a7:	f01d      	retw.n
