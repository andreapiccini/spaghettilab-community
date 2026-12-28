
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808ec <stream_half>:
403808ec:	004136        	entry	a1, 32
403808ef:	2298      	l32i.n	a9, a2, 8
403808f1:	39fc      	bnez.n	a9, 40380928 <stream_half+0x3c>
403808f3:	0312a2        	l16ui	a10, a2, 6
403808f6:	0212c2        	l16ui	a12, a2, 4
403808f9:	11bae0        	slli	a11, a10, 2
403808fc:	000706        	j	4038091c <stream_half+0x30>
403808ff:	028800        	andb	b8, b8, b0
40380902:	f4a090        	extui	a10, a9, 0, 16
40380905:	88ba      	add.n	a8, a8, a11
40380907:	0888      	l32i.n	a8, a8, 0
40380909:	0352a2        	s16i	a10, a2, 6
4038090c:	988a      	add.n	a9, a8, a8
4038090e:	419190        	srli	a9, a9, 1
40380911:	058f80        	extui	a8, a8, 31, 1
40380914:	2299      	s32i.n	a9, a2, 8
40380916:	3289      	s32i.n	a8, a2, 12
40380918:	bb4b      	addi.n	a11, a11, 4
4038091a:	a9cc      	bnez.n	a9, 40380928 <stream_half+0x3c>
4038091c:	9a1b      	addi.n	a9, a10, 1
4038091e:	de3ac7        	bltu	a10, a12, 40380900 <stream_half+0x14>
40380921:	020c      	movi.n	a2, 0
40380923:	000606        	j	4038093f <stream_half+0x53>
40380926:	a10000        	sll	a0, a0
40380929:	3288d05e 	ee.vmulas.s8.qacc.ld.ip.qup	q5, a5, 0, q3, q3, q0, q0
4038092d:	63a9a0        	minu	a10, a9, a10
40380930:	c099a0        	sub	a9, a9, a10
40380933:	118810        	slli	a8, a8, 15
40380936:	2299      	s32i.n	a9, a2, 8
40380938:	2088a0        	or	a8, a8, a10
4038093b:	0389      	s32i.n	a8, a3, 0
4038093d:	120c      	movi.n	a2, 1
4038093f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038091c <stream_half+0x30>:
4038091c:	9a1b      	addi.n	a9, a10, 1
4038091e:	de3ac7        	bltu	a10, a12, 40380900 <stream_half+0x14>
40380921:	020c      	movi.n	a2, 0
40380923:	000606        	j	4038093f <stream_half+0x53>
40380926:	a10000        	sll	a0, a0
40380929:	3288d05e 	ee.vmulas.s8.qacc.ld.ip.qup	q5, a5, 0, q3, q3, q0, q0
4038092d:	63a9a0        	minu	a10, a9, a10
40380930:	c099a0        	sub	a9, a9, a10
40380933:	118810        	slli	a8, a8, 15
40380936:	2299      	s32i.n	a9, a2, 8
40380938:	2088a0        	or	a8, a8, a10
4038093b:	0389      	s32i.n	a8, a3, 0
4038093d:	120c      	movi.n	a2, 1
4038093f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038093f <stream_half+0x53>:
4038093f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380900 <stream_half+0x14>:
40380900:	0288      	l32i.n	a8, a2, 0
40380902:	f4a090        	extui	a10, a9, 0, 16
40380905:	88ba      	add.n	a8, a8, a11
40380907:	0888      	l32i.n	a8, a8, 0
40380909:	0352a2        	s16i	a10, a2, 6
4038090c:	988a      	add.n	a9, a8, a8
4038090e:	419190        	srli	a9, a9, 1
40380911:	058f80        	extui	a8, a8, 31, 1
40380914:	2299      	s32i.n	a9, a2, 8
40380916:	3289      	s32i.n	a8, a2, 12
40380918:	bb4b      	addi.n	a11, a11, 4
4038091a:	a9cc      	bnez.n	a9, 40380928 <stream_half+0x3c>
4038091c:	9a1b      	addi.n	a9, a10, 1
4038091e:	de3ac7        	bltu	a10, a12, 40380900 <stream_half+0x14>
40380921:	020c      	movi.n	a2, 0
40380923:	000606        	j	4038093f <stream_half+0x53>
40380926:	a10000        	sll	a0, a0
40380929:	3288d05e 	ee.vmulas.s8.qacc.ld.ip.qup	q5, a5, 0, q3, q3, q0, q0
4038092d:	63a9a0        	minu	a10, a9, a10
40380930:	c099a0        	sub	a9, a9, a10
40380933:	118810        	slli	a8, a8, 15
40380936:	2299      	s32i.n	a9, a2, 8
40380938:	2088a0        	or	a8, a8, a10
4038093b:	0389      	s32i.n	a8, a3, 0
4038093d:	120c      	movi.n	a2, 1
4038093f:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380928 <stream_half+0x3c>:
40380928:	d05ea1        	l32r	a10, 40374aa0 <_iram_text_start+0x69c> (7fff <_rtc_slow_length+0x6fdf>)
4038092b:	3288      	l32i.n	a8, a2, 12
4038092d:	63a9a0        	minu	a10, a9, a10
40380930:	c099a0        	sub	a9, a9, a10
40380933:	118810        	slli	a8, a8, 15
40380936:	2299      	s32i.n	a9, a2, 8
40380938:	2088a0        	or	a8, a8, a10
4038093b:	0389      	s32i.n	a8, a3, 0
4038093d:	120c      	movi.n	a2, 1
4038093f:	f01d      	retw.n
