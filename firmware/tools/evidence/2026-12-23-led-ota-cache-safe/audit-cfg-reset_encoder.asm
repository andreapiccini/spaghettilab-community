
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403805b0 <reset_encoder>:
403805b0:	004136        	entry	a1, 32
403805b3:	10c292        	addi	a9, a2, 16
403805b6:	0a0c      	movi.n	a10, 0
403805b8:	680c      	movi.n	a8, 6
403805ba:	048876        	loop	a8, 403805c2 <reset_encoder+0x12>
403805bd:	09a9      	s32i.n	a10, a9, 0
403805bf:	04c992        	addi	a9, a9, 4
403805c2:	0322a2        	l32i	a10, a2, 12
403805c5:	003e25        	call8	403809a8 <rmt_encoder_reset>
403805c8:	202aa0        	or	a2, a10, a10
403805cb:	f01d      	retw.n
