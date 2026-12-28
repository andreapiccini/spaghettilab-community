
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380918 <stream_half>:
40380918:	004136        	entry	a1, 32
4038091b:	2298      	l32i.n	a9, a2, 8
4038091d:	39fc      	bnez.n	a9, 40380954 <stream_half+0x3c>
4038091f:	0312a2        	l16ui	a10, a2, 6
40380922:	0212c2        	l16ui	a12, a2, 4
40380925:	11bae0        	slli	a11, a10, 2
40380928:	000706        	j	40380948 <stream_half+0x30>
4038092b:	028800        	andb	b8, b8, b0
4038092e:	f4a090        	extui	a10, a9, 0, 16
40380931:	88ba      	add.n	a8, a8, a11
40380933:	0888      	l32i.n	a8, a8, 0
40380935:	0352a2        	s16i	a10, a2, 6
40380938:	988a      	add.n	a9, a8, a8
4038093a:	419190        	srli	a9, a9, 1
4038093d:	058f80        	extui	a8, a8, 31, 1
40380940:	2299      	s32i.n	a9, a2, 8
40380942:	3289      	s32i.n	a8, a2, 12
40380944:	bb4b      	addi.n	a11, a11, 4
40380946:	a9cc      	bnez.n	a9, 40380954 <stream_half+0x3c>
40380948:	9a1b      	addi.n	a9, a10, 1
4038094a:	de3ac7        	bltu	a10, a12, 4038092c <stream_half+0x14>
4038094d:	020c      	movi.n	a2, 0
4038094f:	000606        	j	4038096b <stream_half+0x53>
40380952:	a10000        	sll	a0, a0
40380955:	88d054        	ee.vld.h.64.ip	q1, a5, 0x280
40380958:	a9a032        	movi	a3, 169
4038095b:	63          	.byte	0x63
4038095c:	c099a0        	sub	a9, a9, a10
4038095f:	118810        	slli	a8, a8, 15
40380962:	2299      	s32i.n	a9, a2, 8
40380964:	2088a0        	or	a8, a8, a10
40380967:	0389      	s32i.n	a8, a3, 0
40380969:	120c      	movi.n	a2, 1
4038096b:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380948 <stream_half+0x30>:
40380948:	9a1b      	addi.n	a9, a10, 1
4038094a:	de3ac7        	bltu	a10, a12, 4038092c <stream_half+0x14>
4038094d:	020c      	movi.n	a2, 0
4038094f:	000606        	j	4038096b <stream_half+0x53>
40380952:	a10000        	sll	a0, a0
40380955:	88d054        	ee.vld.h.64.ip	q1, a5, 0x280
40380958:	a9a032        	movi	a3, 169
4038095b:	63          	.byte	0x63
4038095c:	c099a0        	sub	a9, a9, a10
4038095f:	118810        	slli	a8, a8, 15
40380962:	2299      	s32i.n	a9, a2, 8
40380964:	2088a0        	or	a8, a8, a10
40380967:	0389      	s32i.n	a8, a3, 0
40380969:	120c      	movi.n	a2, 1
4038096b:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038096b <stream_half+0x53>:
4038096b:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038092c <stream_half+0x14>:
4038092c:	0288      	l32i.n	a8, a2, 0
4038092e:	f4a090        	extui	a10, a9, 0, 16
40380931:	88ba      	add.n	a8, a8, a11
40380933:	0888      	l32i.n	a8, a8, 0
40380935:	0352a2        	s16i	a10, a2, 6
40380938:	988a      	add.n	a9, a8, a8
4038093a:	419190        	srli	a9, a9, 1
4038093d:	058f80        	extui	a8, a8, 31, 1
40380940:	2299      	s32i.n	a9, a2, 8
40380942:	3289      	s32i.n	a8, a2, 12
40380944:	bb4b      	addi.n	a11, a11, 4
40380946:	a9cc      	bnez.n	a9, 40380954 <stream_half+0x3c>
40380948:	9a1b      	addi.n	a9, a10, 1
4038094a:	de3ac7        	bltu	a10, a12, 4038092c <stream_half+0x14>
4038094d:	020c      	movi.n	a2, 0
4038094f:	000606        	j	4038096b <stream_half+0x53>
40380952:	a10000        	sll	a0, a0
40380955:	88d054        	ee.vld.h.64.ip	q1, a5, 0x280
40380958:	a9a032        	movi	a3, 169
4038095b:	63          	.byte	0x63
4038095c:	c099a0        	sub	a9, a9, a10
4038095f:	118810        	slli	a8, a8, 15
40380962:	2299      	s32i.n	a9, a2, 8
40380964:	2088a0        	or	a8, a8, a10
40380967:	0389      	s32i.n	a8, a3, 0
40380969:	120c      	movi.n	a2, 1
4038096b:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380954 <stream_half+0x3c>:
40380954:	d054a1        	l32r	a10, 40374aa4 <_iram_text_start+0x6a0> (7fff <_rtc_slow_length+0x6fdf>)
40380957:	3288      	l32i.n	a8, a2, 12
40380959:	63a9a0        	minu	a10, a9, a10
4038095c:	c099a0        	sub	a9, a9, a10
4038095f:	118810        	slli	a8, a8, 15
40380962:	2299      	s32i.n	a9, a2, 8
40380964:	2088a0        	or	a8, a8, a10
40380967:	0389      	s32i.n	a8, a3, 0
40380969:	120c      	movi.n	a2, 1
4038096b:	f01d      	retw.n
