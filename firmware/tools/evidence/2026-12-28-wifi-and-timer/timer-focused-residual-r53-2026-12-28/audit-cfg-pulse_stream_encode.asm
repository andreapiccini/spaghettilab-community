
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380844 <pulse_stream_encode>:
40380844:	008136        	entry	a1, 64
40380847:	102192        	l32i	a9, a1, 64
4038084a:	0a0c      	movi.n	a10, 0
4038084c:	0049a2        	s8i	a10, a9, 0
4038084f:	078d      	mov.n	a8, a7
40380851:	150292        	l8ui	a9, a2, 21
40380854:	4179      	s32i.n	a7, a1, 16
40380856:	0048a2        	s8i	a10, a8, 0
40380859:	027d      	mov.n	a7, a2
4038085b:	f44040        	extui	a4, a4, 0, 16
4038085e:	f9cc      	bnez.n	a9, 40380871 <pulse_stream_encode+0x2d>
40380860:	1299      	s32i.n	a9, a2, 4
40380862:	2299      	s32i.n	a9, a2, 8
40380864:	3299      	s32i.n	a9, a2, 12
40380866:	190c      	movi.n	a9, 1
40380868:	006232        	s32i	a3, a2, 0
4038086b:	025242        	s16i	a4, a2, 4
4038086e:	154292        	s8i	a9, a2, 21
40380871:	140792        	l8ui	a9, a7, 20
40380874:	020c      	movi.n	a2, 0
40380876:	39fc      	bnez.n	a9, 403808ad <pulse_stream_encode+0x69>
40380878:	00a092        	movi	a9, 0
4038087b:	04c1b2        	addi	a11, a1, 4
4038087e:	20a770        	or	a10, a7, a7
40380881:	0199      	s32i.n	a9, a1, 0
40380883:	000965        	call8	40380918 <stream_half>
40380886:	8acc      	bnez.n	a10, 40380892 <pulse_stream_encode+0x4e>
40380888:	4198      	l32i.n	a9, a1, 16
4038088a:	180c      	movi.n	a8, 1
4038088c:	004982        	s8i	a8, a9, 0
4038088f:	002046        	j	40380914 <pulse_stream_encode+0xd0>
40380892:	20b110        	or	a11, a1, a1
40380895:	20a770        	or	a10, a7, a7
40380898:	0007e5        	call8	40380918 <stream_half>
4038089b:	002192        	l32i	a9, a1, 0
4038089e:	11a8      	l32i.n	a10, a1, 4
403808a0:	119900        	slli	a9, a9, 16
403808a3:	2099a0        	or	a9, a9, a10
403808a6:	4799      	s32i.n	a9, a7, 16
403808a8:	190c      	movi.n	a9, 1
403808aa:	144792        	s8i	a9, a7, 20
403808ad:	10c7b2        	addi	a11, a7, 16
403808b0:	06ad      	mov.n	a10, a6
403808b2:	0005e0        	callx8	a5
403808b5:	13ea07        	bbsi	a10, 0, 403808cc <pulse_stream_encode+0x88>
403808b8:	140792        	l8ui	a9, a7, 20
403808bb:	2b0c      	movi.n	a11, 2
403808bd:	10aab0        	and	a10, a10, a11
403808c0:	20a9a0        	or	a10, a9, a10
403808c3:	74a0a0        	extui	a10, a10, 0, 8
403808c6:	faea16        	beqz	a10, 40380878 <pulse_stream_encode+0x34>
403808c9:	000306        	j	403808d9 <pulse_stream_encode+0x95>
403808cc:	090c      	movi.n	a9, 0
403808ce:	144792        	s8i	a9, a7, 20
403808d1:	221b      	addi.n	a2, a2, 1
403808d3:	a16a17        	bbci	a10, 1, 40380878 <pulse_stream_encode+0x34>
403808d6:	000086        	j	403808dc <pulse_stream_encode+0x98>
403808d9:	02f956        	bnez	a9, 4038090c <pulse_stream_encode+0xc8>
403808dc:	00a092        	movi	a9, 0
403808df:	b14b      	addi.n	a11, a1, 4
403808e1:	07ad      	mov.n	a10, a7
403808e3:	0199      	s32i.n	a9, a1, 0
403808e5:	000325        	call8	40380918 <stream_half>
403808e8:	9a9c      	beqz.n	a10, 40380905 <pulse_stream_encode+0xc1>
403808ea:	01bd      	mov.n	a11, a1
403808ec:	07ad      	mov.n	a10, a7
403808ee:	0002a5        	call8	40380918 <stream_half>
403808f1:	0198      	l32i.n	a9, a1, 0
403808f3:	11a8      	l32i.n	a10, a1, 4
403808f5:	119900        	slli	a9, a9, 16
403808f8:	2099a0        	or	a9, a9, a10
403808fb:	4799      	s32i.n	a9, a7, 16
403808fd:	190c      	movi.n	a9, 1
403808ff:	144792        	s8i	a9, a7, 20
40380902:	000186        	j	4038090c <pulse_stream_encode+0xc8>
40380905:	4198      	l32i.n	a9, a1, 16
40380907:	180c      	movi.n	a8, 1
40380909:	004982        	s8i	a8, a9, 0
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380914 <pulse_stream_encode+0xd0>:
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380892 <pulse_stream_encode+0x4e>:
40380892:	20b110        	or	a11, a1, a1
40380895:	20a770        	or	a10, a7, a7
40380898:	0007e5        	call8	40380918 <stream_half>
4038089b:	002192        	l32i	a9, a1, 0
4038089e:	11a8      	l32i.n	a10, a1, 4
403808a0:	119900        	slli	a9, a9, 16
403808a3:	2099a0        	or	a9, a9, a10
403808a6:	4799      	s32i.n	a9, a7, 16
403808a8:	190c      	movi.n	a9, 1
403808aa:	144792        	s8i	a9, a7, 20
403808ad:	10c7b2        	addi	a11, a7, 16
403808b0:	06ad      	mov.n	a10, a6
403808b2:	0005e0        	callx8	a5
403808b5:	13ea07        	bbsi	a10, 0, 403808cc <pulse_stream_encode+0x88>
403808b8:	140792        	l8ui	a9, a7, 20
403808bb:	2b0c      	movi.n	a11, 2
403808bd:	10aab0        	and	a10, a10, a11
403808c0:	20a9a0        	or	a10, a9, a10
403808c3:	74a0a0        	extui	a10, a10, 0, 8
403808c6:	faea16        	beqz	a10, 40380878 <pulse_stream_encode+0x34>
403808c9:	000306        	j	403808d9 <pulse_stream_encode+0x95>
403808cc:	090c      	movi.n	a9, 0
403808ce:	144792        	s8i	a9, a7, 20
403808d1:	221b      	addi.n	a2, a2, 1
403808d3:	a16a17        	bbci	a10, 1, 40380878 <pulse_stream_encode+0x34>
403808d6:	000086        	j	403808dc <pulse_stream_encode+0x98>
403808d9:	02f956        	bnez	a9, 4038090c <pulse_stream_encode+0xc8>
403808dc:	00a092        	movi	a9, 0
403808df:	b14b      	addi.n	a11, a1, 4
403808e1:	07ad      	mov.n	a10, a7
403808e3:	0199      	s32i.n	a9, a1, 0
403808e5:	000325        	call8	40380918 <stream_half>
403808e8:	9a9c      	beqz.n	a10, 40380905 <pulse_stream_encode+0xc1>
403808ea:	01bd      	mov.n	a11, a1
403808ec:	07ad      	mov.n	a10, a7
403808ee:	0002a5        	call8	40380918 <stream_half>
403808f1:	0198      	l32i.n	a9, a1, 0
403808f3:	11a8      	l32i.n	a10, a1, 4
403808f5:	119900        	slli	a9, a9, 16
403808f8:	2099a0        	or	a9, a9, a10
403808fb:	4799      	s32i.n	a9, a7, 16
403808fd:	190c      	movi.n	a9, 1
403808ff:	144792        	s8i	a9, a7, 20
40380902:	000186        	j	4038090c <pulse_stream_encode+0xc8>
40380905:	4198      	l32i.n	a9, a1, 16
40380907:	180c      	movi.n	a8, 1
40380909:	004982        	s8i	a8, a9, 0
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808d9 <pulse_stream_encode+0x95>:
403808d9:	02f956        	bnez	a9, 4038090c <pulse_stream_encode+0xc8>
403808dc:	00a092        	movi	a9, 0
403808df:	b14b      	addi.n	a11, a1, 4
403808e1:	07ad      	mov.n	a10, a7
403808e3:	0199      	s32i.n	a9, a1, 0
403808e5:	000325        	call8	40380918 <stream_half>
403808e8:	9a9c      	beqz.n	a10, 40380905 <pulse_stream_encode+0xc1>
403808ea:	01bd      	mov.n	a11, a1
403808ec:	07ad      	mov.n	a10, a7
403808ee:	0002a5        	call8	40380918 <stream_half>
403808f1:	0198      	l32i.n	a9, a1, 0
403808f3:	11a8      	l32i.n	a10, a1, 4
403808f5:	119900        	slli	a9, a9, 16
403808f8:	2099a0        	or	a9, a9, a10
403808fb:	4799      	s32i.n	a9, a7, 16
403808fd:	190c      	movi.n	a9, 1
403808ff:	144792        	s8i	a9, a7, 20
40380902:	000186        	j	4038090c <pulse_stream_encode+0xc8>
40380905:	4198      	l32i.n	a9, a1, 16
40380907:	180c      	movi.n	a8, 1
40380909:	004982        	s8i	a8, a9, 0
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038090c <pulse_stream_encode+0xc8>:
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380905 <pulse_stream_encode+0xc1>:
40380905:	4198      	l32i.n	a9, a1, 16
40380907:	180c      	movi.n	a8, 1
40380909:	004982        	s8i	a8, a9, 0
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808cc <pulse_stream_encode+0x88>:
403808cc:	090c      	movi.n	a9, 0
403808ce:	144792        	s8i	a9, a7, 20
403808d1:	221b      	addi.n	a2, a2, 1
403808d3:	a16a17        	bbci	a10, 1, 40380878 <pulse_stream_encode+0x34>
403808d6:	000086        	j	403808dc <pulse_stream_encode+0x98>
403808d9:	02f956        	bnez	a9, 4038090c <pulse_stream_encode+0xc8>
403808dc:	00a092        	movi	a9, 0
403808df:	b14b      	addi.n	a11, a1, 4
403808e1:	07ad      	mov.n	a10, a7
403808e3:	0199      	s32i.n	a9, a1, 0
403808e5:	000325        	call8	40380918 <stream_half>
403808e8:	9a9c      	beqz.n	a10, 40380905 <pulse_stream_encode+0xc1>
403808ea:	01bd      	mov.n	a11, a1
403808ec:	07ad      	mov.n	a10, a7
403808ee:	0002a5        	call8	40380918 <stream_half>
403808f1:	0198      	l32i.n	a9, a1, 0
403808f3:	11a8      	l32i.n	a10, a1, 4
403808f5:	119900        	slli	a9, a9, 16
403808f8:	2099a0        	or	a9, a9, a10
403808fb:	4799      	s32i.n	a9, a7, 16
403808fd:	190c      	movi.n	a9, 1
403808ff:	144792        	s8i	a9, a7, 20
40380902:	000186        	j	4038090c <pulse_stream_encode+0xc8>
40380905:	4198      	l32i.n	a9, a1, 16
40380907:	180c      	movi.n	a8, 1
40380909:	004982        	s8i	a8, a9, 0
4038090c:	102192        	l32i	a9, a1, 64
4038090f:	180c      	movi.n	a8, 1
40380911:	004982        	s8i	a8, a9, 0
40380914:	f01d      	retw.n
