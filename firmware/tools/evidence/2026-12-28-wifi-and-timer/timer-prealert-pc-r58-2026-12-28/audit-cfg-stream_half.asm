
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380900 <stream_half>:
40380900:	004136        	entry	a1, 32
40380903:	2298      	l32i.n	a9, a2, 8
40380905:	39fc      	bnez.n	a9, 4038093c <stream_half+0x3c>
40380907:	0312a2        	l16ui	a10, a2, 6
4038090a:	0212c2        	l16ui	a12, a2, 4
4038090d:	11bae0        	slli	a11, a10, 2
40380910:	000706        	j	40380930 <stream_half+0x30>
40380913:	028800        	andb	b8, b8, b0
40380916:	f4a090        	extui	a10, a9, 0, 16
40380919:	88ba      	add.n	a8, a8, a11
4038091b:	0888      	l32i.n	a8, a8, 0
4038091d:	0352a2        	s16i	a10, a2, 6
40380920:	988a      	add.n	a9, a8, a8
40380922:	419190        	srli	a9, a9, 1
40380925:	058f80        	extui	a8, a8, 31, 1
40380928:	2299      	s32i.n	a9, a2, 8
4038092a:	3289      	s32i.n	a8, a2, 12
4038092c:	bb4b      	addi.n	a11, a11, 4
4038092e:	a9cc      	bnez.n	a9, 4038093c <stream_half+0x3c>
40380930:	9a1b      	addi.n	a9, a10, 1
40380932:	de3ac7        	bltu	a10, a12, 40380914 <stream_half+0x14>
40380935:	020c      	movi.n	a2, 0
40380937:	000606        	j	40380953 <stream_half+0x53>
4038093a:	a10000        	sll	a0, a0
4038093d:	d05a      	add.n	a13, a0, a5
4038093f:	3288      	l32i.n	a8, a2, 12
40380941:	63a9a0        	minu	a10, a9, a10
40380944:	c099a0        	sub	a9, a9, a10
40380947:	118810        	slli	a8, a8, 15
4038094a:	2299      	s32i.n	a9, a2, 8
4038094c:	2088a0        	or	a8, a8, a10
4038094f:	0389      	s32i.n	a8, a3, 0
40380951:	120c      	movi.n	a2, 1
40380953:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380930 <stream_half+0x30>:
40380930:	9a1b      	addi.n	a9, a10, 1
40380932:	de3ac7        	bltu	a10, a12, 40380914 <stream_half+0x14>
40380935:	020c      	movi.n	a2, 0
40380937:	000606        	j	40380953 <stream_half+0x53>
4038093a:	a10000        	sll	a0, a0
4038093d:	d05a      	add.n	a13, a0, a5
4038093f:	3288      	l32i.n	a8, a2, 12
40380941:	63a9a0        	minu	a10, a9, a10
40380944:	c099a0        	sub	a9, a9, a10
40380947:	118810        	slli	a8, a8, 15
4038094a:	2299      	s32i.n	a9, a2, 8
4038094c:	2088a0        	or	a8, a8, a10
4038094f:	0389      	s32i.n	a8, a3, 0
40380951:	120c      	movi.n	a2, 1
40380953:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380953 <stream_half+0x53>:
40380953:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380914 <stream_half+0x14>:
40380914:	0288      	l32i.n	a8, a2, 0
40380916:	f4a090        	extui	a10, a9, 0, 16
40380919:	88ba      	add.n	a8, a8, a11
4038091b:	0888      	l32i.n	a8, a8, 0
4038091d:	0352a2        	s16i	a10, a2, 6
40380920:	988a      	add.n	a9, a8, a8
40380922:	419190        	srli	a9, a9, 1
40380925:	058f80        	extui	a8, a8, 31, 1
40380928:	2299      	s32i.n	a9, a2, 8
4038092a:	3289      	s32i.n	a8, a2, 12
4038092c:	bb4b      	addi.n	a11, a11, 4
4038092e:	a9cc      	bnez.n	a9, 4038093c <stream_half+0x3c>
40380930:	9a1b      	addi.n	a9, a10, 1
40380932:	de3ac7        	bltu	a10, a12, 40380914 <stream_half+0x14>
40380935:	020c      	movi.n	a2, 0
40380937:	000606        	j	40380953 <stream_half+0x53>
4038093a:	a10000        	sll	a0, a0
4038093d:	d05a      	add.n	a13, a0, a5
4038093f:	3288      	l32i.n	a8, a2, 12
40380941:	63a9a0        	minu	a10, a9, a10
40380944:	c099a0        	sub	a9, a9, a10
40380947:	118810        	slli	a8, a8, 15
4038094a:	2299      	s32i.n	a9, a2, 8
4038094c:	2088a0        	or	a8, a8, a10
4038094f:	0389      	s32i.n	a8, a3, 0
40380951:	120c      	movi.n	a2, 1
40380953:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038093c <stream_half+0x3c>:
4038093c:	d05aa1        	l32r	a10, 40374aa4 <_iram_text_start+0x6a0> (7fff <_rtc_slow_length+0x6fdf>)
4038093f:	3288      	l32i.n	a8, a2, 12
40380941:	63a9a0        	minu	a10, a9, a10
40380944:	c099a0        	sub	a9, a9, a10
40380947:	118810        	slli	a8, a8, 15
4038094a:	2299      	s32i.n	a9, a2, 8
4038094c:	2088a0        	or	a8, a8, a10
4038094f:	0389      	s32i.n	a8, a3, 0
40380951:	120c      	movi.n	a2, 1
40380953:	f01d      	retw.n
