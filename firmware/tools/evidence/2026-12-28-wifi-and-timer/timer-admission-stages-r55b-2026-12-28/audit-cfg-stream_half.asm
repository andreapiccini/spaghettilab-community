
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808d4 <stream_half>:
403808d4:	004136        	entry	a1, 32
403808d7:	2298      	l32i.n	a9, a2, 8
403808d9:	39fc      	bnez.n	a9, 40380910 <stream_half+0x3c>
403808db:	0312a2        	l16ui	a10, a2, 6
403808de:	0212c2        	l16ui	a12, a2, 4
403808e1:	11bae0        	slli	a11, a10, 2
403808e4:	000706        	j	40380904 <stream_half+0x30>
403808e7:	028800        	andb	b8, b8, b0
403808ea:	f4a090        	extui	a10, a9, 0, 16
403808ed:	88ba      	add.n	a8, a8, a11
403808ef:	0888      	l32i.n	a8, a8, 0
403808f1:	0352a2        	s16i	a10, a2, 6
403808f4:	988a      	add.n	a9, a8, a8
403808f6:	419190        	srli	a9, a9, 1
403808f9:	058f80        	extui	a8, a8, 31, 1
403808fc:	2299      	s32i.n	a9, a2, 8
403808fe:	3289      	s32i.n	a8, a2, 12
40380900:	bb4b      	addi.n	a11, a11, 4
40380902:	a9cc      	bnez.n	a9, 40380910 <stream_half+0x3c>
40380904:	9a1b      	addi.n	a9, a10, 1
40380906:	de3ac7        	bltu	a10, a12, 403808e8 <stream_half+0x14>
40380909:	020c      	movi.n	a2, 0
4038090b:	000606        	j	40380927 <stream_half+0x53>
4038090e:	a10000        	sll	a0, a0
40380911:	63          	.byte	0x63
40380912:	3288d0        	orbc	b8, b8, b13
40380915:	63a9a0        	minu	a10, a9, a10
40380918:	c099a0        	sub	a9, a9, a10
4038091b:	118810        	slli	a8, a8, 15
4038091e:	2299      	s32i.n	a9, a2, 8
40380920:	2088a0        	or	a8, a8, a10
40380923:	0389      	s32i.n	a8, a3, 0
40380925:	120c      	movi.n	a2, 1
40380927:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380904 <stream_half+0x30>:
40380904:	9a1b      	addi.n	a9, a10, 1
40380906:	de3ac7        	bltu	a10, a12, 403808e8 <stream_half+0x14>
40380909:	020c      	movi.n	a2, 0
4038090b:	000606        	j	40380927 <stream_half+0x53>
4038090e:	a10000        	sll	a0, a0
40380911:	63          	.byte	0x63
40380912:	3288d0        	orbc	b8, b8, b13
40380915:	63a9a0        	minu	a10, a9, a10
40380918:	c099a0        	sub	a9, a9, a10
4038091b:	118810        	slli	a8, a8, 15
4038091e:	2299      	s32i.n	a9, a2, 8
40380920:	2088a0        	or	a8, a8, a10
40380923:	0389      	s32i.n	a8, a3, 0
40380925:	120c      	movi.n	a2, 1
40380927:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380927 <stream_half+0x53>:
40380927:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e8 <stream_half+0x14>:
403808e8:	0288      	l32i.n	a8, a2, 0
403808ea:	f4a090        	extui	a10, a9, 0, 16
403808ed:	88ba      	add.n	a8, a8, a11
403808ef:	0888      	l32i.n	a8, a8, 0
403808f1:	0352a2        	s16i	a10, a2, 6
403808f4:	988a      	add.n	a9, a8, a8
403808f6:	419190        	srli	a9, a9, 1
403808f9:	058f80        	extui	a8, a8, 31, 1
403808fc:	2299      	s32i.n	a9, a2, 8
403808fe:	3289      	s32i.n	a8, a2, 12
40380900:	bb4b      	addi.n	a11, a11, 4
40380902:	a9cc      	bnez.n	a9, 40380910 <stream_half+0x3c>
40380904:	9a1b      	addi.n	a9, a10, 1
40380906:	de3ac7        	bltu	a10, a12, 403808e8 <stream_half+0x14>
40380909:	020c      	movi.n	a2, 0
4038090b:	000606        	j	40380927 <stream_half+0x53>
4038090e:	a10000        	sll	a0, a0
40380911:	63          	.byte	0x63
40380912:	3288d0        	orbc	b8, b8, b13
40380915:	63a9a0        	minu	a10, a9, a10
40380918:	c099a0        	sub	a9, a9, a10
4038091b:	118810        	slli	a8, a8, 15
4038091e:	2299      	s32i.n	a9, a2, 8
40380920:	2088a0        	or	a8, a8, a10
40380923:	0389      	s32i.n	a8, a3, 0
40380925:	120c      	movi.n	a2, 1
40380927:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380910 <stream_half+0x3c>:
40380910:	d063a1        	l32r	a10, 40374a9c <_iram_text_start+0x698> (7fff <_rtc_slow_length+0x6fdf>)
40380913:	3288      	l32i.n	a8, a2, 12
40380915:	63a9a0        	minu	a10, a9, a10
40380918:	c099a0        	sub	a9, a9, a10
4038091b:	118810        	slli	a8, a8, 15
4038091e:	2299      	s32i.n	a9, a2, 8
40380920:	2088a0        	or	a8, a8, a10
40380923:	0389      	s32i.n	a8, a3, 0
40380925:	120c      	movi.n	a2, 1
40380927:	f01d      	retw.n
