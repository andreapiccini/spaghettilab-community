
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808cc <stream_half>:
403808cc:	004136        	entry	a1, 32
403808cf:	2298      	l32i.n	a9, a2, 8
403808d1:	39fc      	bnez.n	a9, 40380908 <stream_half+0x3c>
403808d3:	0312a2        	l16ui	a10, a2, 6
403808d6:	0212c2        	l16ui	a12, a2, 4
403808d9:	11bae0        	slli	a11, a10, 2
403808dc:	000706        	j	403808fc <stream_half+0x30>
403808df:	028800        	andb	b8, b8, b0
403808e2:	f4a090        	extui	a10, a9, 0, 16
403808e5:	88ba      	add.n	a8, a8, a11
403808e7:	0888      	l32i.n	a8, a8, 0
403808e9:	0352a2        	s16i	a10, a2, 6
403808ec:	988a      	add.n	a9, a8, a8
403808ee:	419190        	srli	a9, a9, 1
403808f1:	058f80        	extui	a8, a8, 31, 1
403808f4:	2299      	s32i.n	a9, a2, 8
403808f6:	3289      	s32i.n	a8, a2, 12
403808f8:	bb4b      	addi.n	a11, a11, 4
403808fa:	a9cc      	bnez.n	a9, 40380908 <stream_half+0x3c>
403808fc:	9a1b      	addi.n	a9, a10, 1
403808fe:	de3ac7        	bltu	a10, a12, 403808e0 <stream_half+0x14>
40380901:	020c      	movi.n	a2, 0
40380903:	000606        	j	4038091f <stream_half+0x53>
40380906:	a10000        	sll	a0, a0
40380909:	88d065        	call8	40309610 <rom_rx_gain_force+0x3031e4>
4038090c:	a9a032        	movi	a3, 169
4038090f:	63          	.byte	0x63
40380910:	c099a0        	sub	a9, a9, a10
40380913:	118810        	slli	a8, a8, 15
40380916:	2299      	s32i.n	a9, a2, 8
40380918:	2088a0        	or	a8, a8, a10
4038091b:	0389      	s32i.n	a8, a3, 0
4038091d:	120c      	movi.n	a2, 1
4038091f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808fc <stream_half+0x30>:
403808fc:	9a1b      	addi.n	a9, a10, 1
403808fe:	de3ac7        	bltu	a10, a12, 403808e0 <stream_half+0x14>
40380901:	020c      	movi.n	a2, 0
40380903:	000606        	j	4038091f <stream_half+0x53>
40380906:	a10000        	sll	a0, a0
40380909:	88d065        	call8	40309610 <rom_rx_gain_force+0x3031e4>
4038090c:	a9a032        	movi	a3, 169
4038090f:	63          	.byte	0x63
40380910:	c099a0        	sub	a9, a9, a10
40380913:	118810        	slli	a8, a8, 15
40380916:	2299      	s32i.n	a9, a2, 8
40380918:	2088a0        	or	a8, a8, a10
4038091b:	0389      	s32i.n	a8, a3, 0
4038091d:	120c      	movi.n	a2, 1
4038091f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038091f <stream_half+0x53>:
4038091f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e0 <stream_half+0x14>:
403808e0:	0288      	l32i.n	a8, a2, 0
403808e2:	f4a090        	extui	a10, a9, 0, 16
403808e5:	88ba      	add.n	a8, a8, a11
403808e7:	0888      	l32i.n	a8, a8, 0
403808e9:	0352a2        	s16i	a10, a2, 6
403808ec:	988a      	add.n	a9, a8, a8
403808ee:	419190        	srli	a9, a9, 1
403808f1:	058f80        	extui	a8, a8, 31, 1
403808f4:	2299      	s32i.n	a9, a2, 8
403808f6:	3289      	s32i.n	a8, a2, 12
403808f8:	bb4b      	addi.n	a11, a11, 4
403808fa:	a9cc      	bnez.n	a9, 40380908 <stream_half+0x3c>
403808fc:	9a1b      	addi.n	a9, a10, 1
403808fe:	de3ac7        	bltu	a10, a12, 403808e0 <stream_half+0x14>
40380901:	020c      	movi.n	a2, 0
40380903:	000606        	j	4038091f <stream_half+0x53>
40380906:	a10000        	sll	a0, a0
40380909:	88d065        	call8	40309610 <rom_rx_gain_force+0x3031e4>
4038090c:	a9a032        	movi	a3, 169
4038090f:	63          	.byte	0x63
40380910:	c099a0        	sub	a9, a9, a10
40380913:	118810        	slli	a8, a8, 15
40380916:	2299      	s32i.n	a9, a2, 8
40380918:	2088a0        	or	a8, a8, a10
4038091b:	0389      	s32i.n	a8, a3, 0
4038091d:	120c      	movi.n	a2, 1
4038091f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380908 <stream_half+0x3c>:
40380908:	d065a1        	l32r	a10, 40374a9c <_iram_text_start+0x698> (7fff <_rtc_slow_length+0x6fdf>)
4038090b:	3288      	l32i.n	a8, a2, 12
4038090d:	63a9a0        	minu	a10, a9, a10
40380910:	c099a0        	sub	a9, a9, a10
40380913:	118810        	slli	a8, a8, 15
40380916:	2299      	s32i.n	a9, a2, 8
40380918:	2088a0        	or	a8, a8, a10
4038091b:	0389      	s32i.n	a8, a3, 0
4038091d:	120c      	movi.n	a2, 1
4038091f:	f01d      	retw.n
