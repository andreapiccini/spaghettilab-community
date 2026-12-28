
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380820 <pulse_stream_encode>:
40380820:	008136        	entry	a1, 64
40380823:	102192        	l32i	a9, a1, 64
40380826:	0a0c      	movi.n	a10, 0
40380828:	0049a2        	s8i	a10, a9, 0
4038082b:	078d      	mov.n	a8, a7
4038082d:	150292        	l8ui	a9, a2, 21
40380830:	4179      	s32i.n	a7, a1, 16
40380832:	0048a2        	s8i	a10, a8, 0
40380835:	027d      	mov.n	a7, a2
40380837:	f44040        	extui	a4, a4, 0, 16
4038083a:	f9cc      	bnez.n	a9, 4038084d <pulse_stream_encode+0x2d>
4038083c:	1299      	s32i.n	a9, a2, 4
4038083e:	2299      	s32i.n	a9, a2, 8
40380840:	3299      	s32i.n	a9, a2, 12
40380842:	190c      	movi.n	a9, 1
40380844:	006232        	s32i	a3, a2, 0
40380847:	025242        	s16i	a4, a2, 4
4038084a:	154292        	s8i	a9, a2, 21
4038084d:	140792        	l8ui	a9, a7, 20
40380850:	020c      	movi.n	a2, 0
40380852:	39fc      	bnez.n	a9, 40380889 <pulse_stream_encode+0x69>
40380854:	00a092        	movi	a9, 0
40380857:	04c1b2        	addi	a11, a1, 4
4038085a:	20a770        	or	a10, a7, a7
4038085d:	0199      	s32i.n	a9, a1, 0
4038085f:	000965        	call8	403808f4 <stream_half>
40380862:	8acc      	bnez.n	a10, 4038086e <pulse_stream_encode+0x4e>
40380864:	4198      	l32i.n	a9, a1, 16
40380866:	180c      	movi.n	a8, 1
40380868:	004982        	s8i	a8, a9, 0
4038086b:	002046        	j	403808f0 <pulse_stream_encode+0xd0>
4038086e:	20b110        	or	a11, a1, a1
40380871:	20a770        	or	a10, a7, a7
40380874:	0007e5        	call8	403808f4 <stream_half>
40380877:	002192        	l32i	a9, a1, 0
4038087a:	11a8      	l32i.n	a10, a1, 4
4038087c:	119900        	slli	a9, a9, 16
4038087f:	2099a0        	or	a9, a9, a10
40380882:	4799      	s32i.n	a9, a7, 16
40380884:	190c      	movi.n	a9, 1
40380886:	144792        	s8i	a9, a7, 20
40380889:	10c7b2        	addi	a11, a7, 16
4038088c:	06ad      	mov.n	a10, a6
4038088e:	0005e0        	callx8	a5
40380891:	13ea07        	bbsi	a10, 0, 403808a8 <pulse_stream_encode+0x88>
40380894:	140792        	l8ui	a9, a7, 20
40380897:	2b0c      	movi.n	a11, 2
40380899:	10aab0        	and	a10, a10, a11
4038089c:	20a9a0        	or	a10, a9, a10
4038089f:	74a0a0        	extui	a10, a10, 0, 8
403808a2:	faea16        	beqz	a10, 40380854 <pulse_stream_encode+0x34>
403808a5:	000306        	j	403808b5 <pulse_stream_encode+0x95>
403808a8:	090c      	movi.n	a9, 0
403808aa:	144792        	s8i	a9, a7, 20
403808ad:	221b      	addi.n	a2, a2, 1
403808af:	a16a17        	bbci	a10, 1, 40380854 <pulse_stream_encode+0x34>
403808b2:	000086        	j	403808b8 <pulse_stream_encode+0x98>
403808b5:	02f956        	bnez	a9, 403808e8 <pulse_stream_encode+0xc8>
403808b8:	00a092        	movi	a9, 0
403808bb:	b14b      	addi.n	a11, a1, 4
403808bd:	07ad      	mov.n	a10, a7
403808bf:	0199      	s32i.n	a9, a1, 0
403808c1:	000325        	call8	403808f4 <stream_half>
403808c4:	9a9c      	beqz.n	a10, 403808e1 <pulse_stream_encode+0xc1>
403808c6:	01bd      	mov.n	a11, a1
403808c8:	07ad      	mov.n	a10, a7
403808ca:	0002a5        	call8	403808f4 <stream_half>
403808cd:	0198      	l32i.n	a9, a1, 0
403808cf:	11a8      	l32i.n	a10, a1, 4
403808d1:	119900        	slli	a9, a9, 16
403808d4:	2099a0        	or	a9, a9, a10
403808d7:	4799      	s32i.n	a9, a7, 16
403808d9:	190c      	movi.n	a9, 1
403808db:	144792        	s8i	a9, a7, 20
403808de:	000186        	j	403808e8 <pulse_stream_encode+0xc8>
403808e1:	4198      	l32i.n	a9, a1, 16
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808f0 <pulse_stream_encode+0xd0>:
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038086e <pulse_stream_encode+0x4e>:
4038086e:	20b110        	or	a11, a1, a1
40380871:	20a770        	or	a10, a7, a7
40380874:	0007e5        	call8	403808f4 <stream_half>
40380877:	002192        	l32i	a9, a1, 0
4038087a:	11a8      	l32i.n	a10, a1, 4
4038087c:	119900        	slli	a9, a9, 16
4038087f:	2099a0        	or	a9, a9, a10
40380882:	4799      	s32i.n	a9, a7, 16
40380884:	190c      	movi.n	a9, 1
40380886:	144792        	s8i	a9, a7, 20
40380889:	10c7b2        	addi	a11, a7, 16
4038088c:	06ad      	mov.n	a10, a6
4038088e:	0005e0        	callx8	a5
40380891:	13ea07        	bbsi	a10, 0, 403808a8 <pulse_stream_encode+0x88>
40380894:	140792        	l8ui	a9, a7, 20
40380897:	2b0c      	movi.n	a11, 2
40380899:	10aab0        	and	a10, a10, a11
4038089c:	20a9a0        	or	a10, a9, a10
4038089f:	74a0a0        	extui	a10, a10, 0, 8
403808a2:	faea16        	beqz	a10, 40380854 <pulse_stream_encode+0x34>
403808a5:	000306        	j	403808b5 <pulse_stream_encode+0x95>
403808a8:	090c      	movi.n	a9, 0
403808aa:	144792        	s8i	a9, a7, 20
403808ad:	221b      	addi.n	a2, a2, 1
403808af:	a16a17        	bbci	a10, 1, 40380854 <pulse_stream_encode+0x34>
403808b2:	000086        	j	403808b8 <pulse_stream_encode+0x98>
403808b5:	02f956        	bnez	a9, 403808e8 <pulse_stream_encode+0xc8>
403808b8:	00a092        	movi	a9, 0
403808bb:	b14b      	addi.n	a11, a1, 4
403808bd:	07ad      	mov.n	a10, a7
403808bf:	0199      	s32i.n	a9, a1, 0
403808c1:	000325        	call8	403808f4 <stream_half>
403808c4:	9a9c      	beqz.n	a10, 403808e1 <pulse_stream_encode+0xc1>
403808c6:	01bd      	mov.n	a11, a1
403808c8:	07ad      	mov.n	a10, a7
403808ca:	0002a5        	call8	403808f4 <stream_half>
403808cd:	0198      	l32i.n	a9, a1, 0
403808cf:	11a8      	l32i.n	a10, a1, 4
403808d1:	119900        	slli	a9, a9, 16
403808d4:	2099a0        	or	a9, a9, a10
403808d7:	4799      	s32i.n	a9, a7, 16
403808d9:	190c      	movi.n	a9, 1
403808db:	144792        	s8i	a9, a7, 20
403808de:	000186        	j	403808e8 <pulse_stream_encode+0xc8>
403808e1:	4198      	l32i.n	a9, a1, 16
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808b5 <pulse_stream_encode+0x95>:
403808b5:	02f956        	bnez	a9, 403808e8 <pulse_stream_encode+0xc8>
403808b8:	00a092        	movi	a9, 0
403808bb:	b14b      	addi.n	a11, a1, 4
403808bd:	07ad      	mov.n	a10, a7
403808bf:	0199      	s32i.n	a9, a1, 0
403808c1:	000325        	call8	403808f4 <stream_half>
403808c4:	9a9c      	beqz.n	a10, 403808e1 <pulse_stream_encode+0xc1>
403808c6:	01bd      	mov.n	a11, a1
403808c8:	07ad      	mov.n	a10, a7
403808ca:	0002a5        	call8	403808f4 <stream_half>
403808cd:	0198      	l32i.n	a9, a1, 0
403808cf:	11a8      	l32i.n	a10, a1, 4
403808d1:	119900        	slli	a9, a9, 16
403808d4:	2099a0        	or	a9, a9, a10
403808d7:	4799      	s32i.n	a9, a7, 16
403808d9:	190c      	movi.n	a9, 1
403808db:	144792        	s8i	a9, a7, 20
403808de:	000186        	j	403808e8 <pulse_stream_encode+0xc8>
403808e1:	4198      	l32i.n	a9, a1, 16
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e8 <pulse_stream_encode+0xc8>:
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e1 <pulse_stream_encode+0xc1>:
403808e1:	4198      	l32i.n	a9, a1, 16
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808a8 <pulse_stream_encode+0x88>:
403808a8:	090c      	movi.n	a9, 0
403808aa:	144792        	s8i	a9, a7, 20
403808ad:	221b      	addi.n	a2, a2, 1
403808af:	a16a17        	bbci	a10, 1, 40380854 <pulse_stream_encode+0x34>
403808b2:	000086        	j	403808b8 <pulse_stream_encode+0x98>
403808b5:	02f956        	bnez	a9, 403808e8 <pulse_stream_encode+0xc8>
403808b8:	00a092        	movi	a9, 0
403808bb:	b14b      	addi.n	a11, a1, 4
403808bd:	07ad      	mov.n	a10, a7
403808bf:	0199      	s32i.n	a9, a1, 0
403808c1:	000325        	call8	403808f4 <stream_half>
403808c4:	9a9c      	beqz.n	a10, 403808e1 <pulse_stream_encode+0xc1>
403808c6:	01bd      	mov.n	a11, a1
403808c8:	07ad      	mov.n	a10, a7
403808ca:	0002a5        	call8	403808f4 <stream_half>
403808cd:	0198      	l32i.n	a9, a1, 0
403808cf:	11a8      	l32i.n	a10, a1, 4
403808d1:	119900        	slli	a9, a9, 16
403808d4:	2099a0        	or	a9, a9, a10
403808d7:	4799      	s32i.n	a9, a7, 16
403808d9:	190c      	movi.n	a9, 1
403808db:	144792        	s8i	a9, a7, 20
403808de:	000186        	j	403808e8 <pulse_stream_encode+0xc8>
403808e1:	4198      	l32i.n	a9, a1, 16
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	102192        	l32i	a9, a1, 64
403808eb:	180c      	movi.n	a8, 1
403808ed:	004982        	s8i	a8, a9, 0
403808f0:	f01d      	retw.n
