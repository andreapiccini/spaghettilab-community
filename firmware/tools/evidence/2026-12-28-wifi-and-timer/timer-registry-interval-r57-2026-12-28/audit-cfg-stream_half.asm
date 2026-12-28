
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808f4 <stream_half>:
403808f4:	004136        	entry	a1, 32
403808f7:	2298      	l32i.n	a9, a2, 8
403808f9:	39fc      	bnez.n	a9, 40380930 <stream_half+0x3c>
403808fb:	0312a2        	l16ui	a10, a2, 6
403808fe:	0212c2        	l16ui	a12, a2, 4
40380901:	11bae0        	slli	a11, a10, 2
40380904:	000706        	j	40380924 <stream_half+0x30>
40380907:	028800        	andb	b8, b8, b0
4038090a:	f4a090        	extui	a10, a9, 0, 16
4038090d:	88ba      	add.n	a8, a8, a11
4038090f:	0888      	l32i.n	a8, a8, 0
40380911:	0352a2        	s16i	a10, a2, 6
40380914:	988a      	add.n	a9, a8, a8
40380916:	419190        	srli	a9, a9, 1
40380919:	058f80        	extui	a8, a8, 31, 1
4038091c:	2299      	s32i.n	a9, a2, 8
4038091e:	3289      	s32i.n	a8, a2, 12
40380920:	bb4b      	addi.n	a11, a11, 4
40380922:	a9cc      	bnez.n	a9, 40380930 <stream_half+0x3c>
40380924:	9a1b      	addi.n	a9, a10, 1
40380926:	de3ac7        	bltu	a10, a12, 40380908 <stream_half+0x14>
40380929:	020c      	movi.n	a2, 0
4038092b:	000606        	j	40380947 <stream_half+0x53>
4038092e:	a10000        	sll	a0, a0
40380931:	5d          	.byte	0x5d
40380932:	3288d0        	orbc	b8, b8, b13
40380935:	63a9a0        	minu	a10, a9, a10
40380938:	c099a0        	sub	a9, a9, a10
4038093b:	118810        	slli	a8, a8, 15
4038093e:	2299      	s32i.n	a9, a2, 8
40380940:	2088a0        	or	a8, a8, a10
40380943:	0389      	s32i.n	a8, a3, 0
40380945:	120c      	movi.n	a2, 1
40380947:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380924 <stream_half+0x30>:
40380924:	9a1b      	addi.n	a9, a10, 1
40380926:	de3ac7        	bltu	a10, a12, 40380908 <stream_half+0x14>
40380929:	020c      	movi.n	a2, 0
4038092b:	000606        	j	40380947 <stream_half+0x53>
4038092e:	a10000        	sll	a0, a0
40380931:	5d          	.byte	0x5d
40380932:	3288d0        	orbc	b8, b8, b13
40380935:	63a9a0        	minu	a10, a9, a10
40380938:	c099a0        	sub	a9, a9, a10
4038093b:	118810        	slli	a8, a8, 15
4038093e:	2299      	s32i.n	a9, a2, 8
40380940:	2088a0        	or	a8, a8, a10
40380943:	0389      	s32i.n	a8, a3, 0
40380945:	120c      	movi.n	a2, 1
40380947:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380947 <stream_half+0x53>:
40380947:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380908 <stream_half+0x14>:
40380908:	0288      	l32i.n	a8, a2, 0
4038090a:	f4a090        	extui	a10, a9, 0, 16
4038090d:	88ba      	add.n	a8, a8, a11
4038090f:	0888      	l32i.n	a8, a8, 0
40380911:	0352a2        	s16i	a10, a2, 6
40380914:	988a      	add.n	a9, a8, a8
40380916:	419190        	srli	a9, a9, 1
40380919:	058f80        	extui	a8, a8, 31, 1
4038091c:	2299      	s32i.n	a9, a2, 8
4038091e:	3289      	s32i.n	a8, a2, 12
40380920:	bb4b      	addi.n	a11, a11, 4
40380922:	a9cc      	bnez.n	a9, 40380930 <stream_half+0x3c>
40380924:	9a1b      	addi.n	a9, a10, 1
40380926:	de3ac7        	bltu	a10, a12, 40380908 <stream_half+0x14>
40380929:	020c      	movi.n	a2, 0
4038092b:	000606        	j	40380947 <stream_half+0x53>
4038092e:	a10000        	sll	a0, a0
40380931:	5d          	.byte	0x5d
40380932:	3288d0        	orbc	b8, b8, b13
40380935:	63a9a0        	minu	a10, a9, a10
40380938:	c099a0        	sub	a9, a9, a10
4038093b:	118810        	slli	a8, a8, 15
4038093e:	2299      	s32i.n	a9, a2, 8
40380940:	2088a0        	or	a8, a8, a10
40380943:	0389      	s32i.n	a8, a3, 0
40380945:	120c      	movi.n	a2, 1
40380947:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380930 <stream_half+0x3c>:
40380930:	d05da1        	l32r	a10, 40374aa4 <_iram_text_start+0x6a0> (7fff <_rtc_slow_length+0x6fdf>)
40380933:	3288      	l32i.n	a8, a2, 12
40380935:	63a9a0        	minu	a10, a9, a10
40380938:	c099a0        	sub	a9, a9, a10
4038093b:	118810        	slli	a8, a8, 15
4038093e:	2299      	s32i.n	a9, a2, 8
40380940:	2088a0        	or	a8, a8, a10
40380943:	0389      	s32i.n	a8, a3, 0
40380945:	120c      	movi.n	a2, 1
40380947:	f01d      	retw.n
