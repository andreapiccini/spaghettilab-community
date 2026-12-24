
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806a4 <stream_half>:
403806a4:	004136        	entry	a1, 32
403806a7:	2298      	l32i.n	a9, a2, 8
403806a9:	39fc      	bnez.n	a9, 403806e0 <stream_half+0x3c>
403806ab:	0312a2        	l16ui	a10, a2, 6
403806ae:	0212c2        	l16ui	a12, a2, 4
403806b1:	11bae0        	slli	a11, a10, 2
403806b4:	000706        	j	403806d4 <stream_half+0x30>
403806b7:	028800        	andb	b8, b8, b0
403806ba:	f4a090        	extui	a10, a9, 0, 16
403806bd:	88ba      	add.n	a8, a8, a11
403806bf:	0888      	l32i.n	a8, a8, 0
403806c1:	0352a2        	s16i	a10, a2, 6
403806c4:	988a      	add.n	a9, a8, a8
403806c6:	419190        	srli	a9, a9, 1
403806c9:	058f80        	extui	a8, a8, 31, 1
403806cc:	2299      	s32i.n	a9, a2, 8
403806ce:	3289      	s32i.n	a8, a2, 12
403806d0:	bb4b      	addi.n	a11, a11, 4
403806d2:	a9cc      	bnez.n	a9, 403806e0 <stream_half+0x3c>
403806d4:	9a1b      	addi.n	a9, a10, 1
403806d6:	de3ac7        	bltu	a10, a12, 403806b8 <stream_half+0x14>
403806d9:	020c      	movi.n	a2, 0
403806db:	000606        	j	403806f7 <stream_half+0x53>
403806de:	a10000        	sll	a0, a0
403806e1:	88d0e5        	call8	403093f0 <rom_rx_gain_force+0x302fc4>
403806e4:	a9a032        	movi	a3, 169
403806e7:	63          	.byte	0x63
403806e8:	c099a0        	sub	a9, a9, a10
403806eb:	118810        	slli	a8, a8, 15
403806ee:	2299      	s32i.n	a9, a2, 8
403806f0:	2088a0        	or	a8, a8, a10
403806f3:	0389      	s32i.n	a8, a3, 0
403806f5:	120c      	movi.n	a2, 1
403806f7:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806d4 <stream_half+0x30>:
403806d4:	9a1b      	addi.n	a9, a10, 1
403806d6:	de3ac7        	bltu	a10, a12, 403806b8 <stream_half+0x14>
403806d9:	020c      	movi.n	a2, 0
403806db:	000606        	j	403806f7 <stream_half+0x53>
403806de:	a10000        	sll	a0, a0
403806e1:	88d0e5        	call8	403093f0 <rom_rx_gain_force+0x302fc4>
403806e4:	a9a032        	movi	a3, 169
403806e7:	63          	.byte	0x63
403806e8:	c099a0        	sub	a9, a9, a10
403806eb:	118810        	slli	a8, a8, 15
403806ee:	2299      	s32i.n	a9, a2, 8
403806f0:	2088a0        	or	a8, a8, a10
403806f3:	0389      	s32i.n	a8, a3, 0
403806f5:	120c      	movi.n	a2, 1
403806f7:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806f7 <stream_half+0x53>:
403806f7:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806b8 <stream_half+0x14>:
403806b8:	0288      	l32i.n	a8, a2, 0
403806ba:	f4a090        	extui	a10, a9, 0, 16
403806bd:	88ba      	add.n	a8, a8, a11
403806bf:	0888      	l32i.n	a8, a8, 0
403806c1:	0352a2        	s16i	a10, a2, 6
403806c4:	988a      	add.n	a9, a8, a8
403806c6:	419190        	srli	a9, a9, 1
403806c9:	058f80        	extui	a8, a8, 31, 1
403806cc:	2299      	s32i.n	a9, a2, 8
403806ce:	3289      	s32i.n	a8, a2, 12
403806d0:	bb4b      	addi.n	a11, a11, 4
403806d2:	a9cc      	bnez.n	a9, 403806e0 <stream_half+0x3c>
403806d4:	9a1b      	addi.n	a9, a10, 1
403806d6:	de3ac7        	bltu	a10, a12, 403806b8 <stream_half+0x14>
403806d9:	020c      	movi.n	a2, 0
403806db:	000606        	j	403806f7 <stream_half+0x53>
403806de:	a10000        	sll	a0, a0
403806e1:	88d0e5        	call8	403093f0 <rom_rx_gain_force+0x302fc4>
403806e4:	a9a032        	movi	a3, 169
403806e7:	63          	.byte	0x63
403806e8:	c099a0        	sub	a9, a9, a10
403806eb:	118810        	slli	a8, a8, 15
403806ee:	2299      	s32i.n	a9, a2, 8
403806f0:	2088a0        	or	a8, a8, a10
403806f3:	0389      	s32i.n	a8, a3, 0
403806f5:	120c      	movi.n	a2, 1
403806f7:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806e0 <stream_half+0x3c>:
403806e0:	d0e5a1        	l32r	a10, 40374a74 <_iram_text_start+0x670> (7fff <_rtc_slow_length+0x6fdf>)
403806e3:	3288      	l32i.n	a8, a2, 12
403806e5:	63a9a0        	minu	a10, a9, a10
403806e8:	c099a0        	sub	a9, a9, a10
403806eb:	118810        	slli	a8, a8, 15
403806ee:	2299      	s32i.n	a9, a2, 8
403806f0:	2088a0        	or	a8, a8, a10
403806f3:	0389      	s32i.n	a8, a3, 0
403806f5:	120c      	movi.n	a2, 1
403806f7:	f01d      	retw.n
