
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380818 <pulse_stream_encode>:
40380818:	008136        	entry	a1, 64
4038081b:	102192        	l32i	a9, a1, 64
4038081e:	0a0c      	movi.n	a10, 0
40380820:	0049a2        	s8i	a10, a9, 0
40380823:	078d      	mov.n	a8, a7
40380825:	150292        	l8ui	a9, a2, 21
40380828:	4179      	s32i.n	a7, a1, 16
4038082a:	0048a2        	s8i	a10, a8, 0
4038082d:	027d      	mov.n	a7, a2
4038082f:	f44040        	extui	a4, a4, 0, 16
40380832:	f9cc      	bnez.n	a9, 40380845 <pulse_stream_encode+0x2d>
40380834:	1299      	s32i.n	a9, a2, 4
40380836:	2299      	s32i.n	a9, a2, 8
40380838:	3299      	s32i.n	a9, a2, 12
4038083a:	190c      	movi.n	a9, 1
4038083c:	006232        	s32i	a3, a2, 0
4038083f:	025242        	s16i	a4, a2, 4
40380842:	154292        	s8i	a9, a2, 21
40380845:	140792        	l8ui	a9, a7, 20
40380848:	020c      	movi.n	a2, 0
4038084a:	39fc      	bnez.n	a9, 40380881 <pulse_stream_encode+0x69>
4038084c:	00a092        	movi	a9, 0
4038084f:	04c1b2        	addi	a11, a1, 4
40380852:	20a770        	or	a10, a7, a7
40380855:	0199      	s32i.n	a9, a1, 0
40380857:	000965        	call8	403808ec <stream_half>
4038085a:	8acc      	bnez.n	a10, 40380866 <pulse_stream_encode+0x4e>
4038085c:	4198      	l32i.n	a9, a1, 16
4038085e:	180c      	movi.n	a8, 1
40380860:	004982        	s8i	a8, a9, 0
40380863:	002046        	j	403808e8 <pulse_stream_encode+0xd0>
40380866:	20b110        	or	a11, a1, a1
40380869:	20a770        	or	a10, a7, a7
4038086c:	0007e5        	call8	403808ec <stream_half>
4038086f:	002192        	l32i	a9, a1, 0
40380872:	11a8      	l32i.n	a10, a1, 4
40380874:	119900        	slli	a9, a9, 16
40380877:	2099a0        	or	a9, a9, a10
4038087a:	4799      	s32i.n	a9, a7, 16
4038087c:	190c      	movi.n	a9, 1
4038087e:	144792        	s8i	a9, a7, 20
40380881:	10c7b2        	addi	a11, a7, 16
40380884:	06ad      	mov.n	a10, a6
40380886:	0005e0        	callx8	a5
40380889:	13ea07        	bbsi	a10, 0, 403808a0 <pulse_stream_encode+0x88>
4038088c:	140792        	l8ui	a9, a7, 20
4038088f:	2b0c      	movi.n	a11, 2
40380891:	10aab0        	and	a10, a10, a11
40380894:	20a9a0        	or	a10, a9, a10
40380897:	74a0a0        	extui	a10, a10, 0, 8
4038089a:	faea16        	beqz	a10, 4038084c <pulse_stream_encode+0x34>
4038089d:	000306        	j	403808ad <pulse_stream_encode+0x95>
403808a0:	090c      	movi.n	a9, 0
403808a2:	144792        	s8i	a9, a7, 20
403808a5:	221b      	addi.n	a2, a2, 1
403808a7:	a16a17        	bbci	a10, 1, 4038084c <pulse_stream_encode+0x34>
403808aa:	000086        	j	403808b0 <pulse_stream_encode+0x98>
403808ad:	02f956        	bnez	a9, 403808e0 <pulse_stream_encode+0xc8>
403808b0:	00a092        	movi	a9, 0
403808b3:	b14b      	addi.n	a11, a1, 4
403808b5:	07ad      	mov.n	a10, a7
403808b7:	0199      	s32i.n	a9, a1, 0
403808b9:	000325        	call8	403808ec <stream_half>
403808bc:	9a9c      	beqz.n	a10, 403808d9 <pulse_stream_encode+0xc1>
403808be:	01bd      	mov.n	a11, a1
403808c0:	07ad      	mov.n	a10, a7
403808c2:	0002a5        	call8	403808ec <stream_half>
403808c5:	0198      	l32i.n	a9, a1, 0
403808c7:	11a8      	l32i.n	a10, a1, 4
403808c9:	119900        	slli	a9, a9, 16
403808cc:	2099a0        	or	a9, a9, a10
403808cf:	4799      	s32i.n	a9, a7, 16
403808d1:	190c      	movi.n	a9, 1
403808d3:	144792        	s8i	a9, a7, 20
403808d6:	000186        	j	403808e0 <pulse_stream_encode+0xc8>
403808d9:	4198      	l32i.n	a9, a1, 16
403808db:	180c      	movi.n	a8, 1
403808dd:	004982        	s8i	a8, a9, 0
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e8 <pulse_stream_encode+0xd0>:
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380866 <pulse_stream_encode+0x4e>:
40380866:	20b110        	or	a11, a1, a1
40380869:	20a770        	or	a10, a7, a7
4038086c:	0007e5        	call8	403808ec <stream_half>
4038086f:	002192        	l32i	a9, a1, 0
40380872:	11a8      	l32i.n	a10, a1, 4
40380874:	119900        	slli	a9, a9, 16
40380877:	2099a0        	or	a9, a9, a10
4038087a:	4799      	s32i.n	a9, a7, 16
4038087c:	190c      	movi.n	a9, 1
4038087e:	144792        	s8i	a9, a7, 20
40380881:	10c7b2        	addi	a11, a7, 16
40380884:	06ad      	mov.n	a10, a6
40380886:	0005e0        	callx8	a5
40380889:	13ea07        	bbsi	a10, 0, 403808a0 <pulse_stream_encode+0x88>
4038088c:	140792        	l8ui	a9, a7, 20
4038088f:	2b0c      	movi.n	a11, 2
40380891:	10aab0        	and	a10, a10, a11
40380894:	20a9a0        	or	a10, a9, a10
40380897:	74a0a0        	extui	a10, a10, 0, 8
4038089a:	faea16        	beqz	a10, 4038084c <pulse_stream_encode+0x34>
4038089d:	000306        	j	403808ad <pulse_stream_encode+0x95>
403808a0:	090c      	movi.n	a9, 0
403808a2:	144792        	s8i	a9, a7, 20
403808a5:	221b      	addi.n	a2, a2, 1
403808a7:	a16a17        	bbci	a10, 1, 4038084c <pulse_stream_encode+0x34>
403808aa:	000086        	j	403808b0 <pulse_stream_encode+0x98>
403808ad:	02f956        	bnez	a9, 403808e0 <pulse_stream_encode+0xc8>
403808b0:	00a092        	movi	a9, 0
403808b3:	b14b      	addi.n	a11, a1, 4
403808b5:	07ad      	mov.n	a10, a7
403808b7:	0199      	s32i.n	a9, a1, 0
403808b9:	000325        	call8	403808ec <stream_half>
403808bc:	9a9c      	beqz.n	a10, 403808d9 <pulse_stream_encode+0xc1>
403808be:	01bd      	mov.n	a11, a1
403808c0:	07ad      	mov.n	a10, a7
403808c2:	0002a5        	call8	403808ec <stream_half>
403808c5:	0198      	l32i.n	a9, a1, 0
403808c7:	11a8      	l32i.n	a10, a1, 4
403808c9:	119900        	slli	a9, a9, 16
403808cc:	2099a0        	or	a9, a9, a10
403808cf:	4799      	s32i.n	a9, a7, 16
403808d1:	190c      	movi.n	a9, 1
403808d3:	144792        	s8i	a9, a7, 20
403808d6:	000186        	j	403808e0 <pulse_stream_encode+0xc8>
403808d9:	4198      	l32i.n	a9, a1, 16
403808db:	180c      	movi.n	a8, 1
403808dd:	004982        	s8i	a8, a9, 0
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808ad <pulse_stream_encode+0x95>:
403808ad:	02f956        	bnez	a9, 403808e0 <pulse_stream_encode+0xc8>
403808b0:	00a092        	movi	a9, 0
403808b3:	b14b      	addi.n	a11, a1, 4
403808b5:	07ad      	mov.n	a10, a7
403808b7:	0199      	s32i.n	a9, a1, 0
403808b9:	000325        	call8	403808ec <stream_half>
403808bc:	9a9c      	beqz.n	a10, 403808d9 <pulse_stream_encode+0xc1>
403808be:	01bd      	mov.n	a11, a1
403808c0:	07ad      	mov.n	a10, a7
403808c2:	0002a5        	call8	403808ec <stream_half>
403808c5:	0198      	l32i.n	a9, a1, 0
403808c7:	11a8      	l32i.n	a10, a1, 4
403808c9:	119900        	slli	a9, a9, 16
403808cc:	2099a0        	or	a9, a9, a10
403808cf:	4799      	s32i.n	a9, a7, 16
403808d1:	190c      	movi.n	a9, 1
403808d3:	144792        	s8i	a9, a7, 20
403808d6:	000186        	j	403808e0 <pulse_stream_encode+0xc8>
403808d9:	4198      	l32i.n	a9, a1, 16
403808db:	180c      	movi.n	a8, 1
403808dd:	004982        	s8i	a8, a9, 0
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808e0 <pulse_stream_encode+0xc8>:
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808d9 <pulse_stream_encode+0xc1>:
403808d9:	4198      	l32i.n	a9, a1, 16
403808db:	180c      	movi.n	a8, 1
403808dd:	004982        	s8i	a8, a9, 0
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808a0 <pulse_stream_encode+0x88>:
403808a0:	090c      	movi.n	a9, 0
403808a2:	144792        	s8i	a9, a7, 20
403808a5:	221b      	addi.n	a2, a2, 1
403808a7:	a16a17        	bbci	a10, 1, 4038084c <pulse_stream_encode+0x34>
403808aa:	000086        	j	403808b0 <pulse_stream_encode+0x98>
403808ad:	02f956        	bnez	a9, 403808e0 <pulse_stream_encode+0xc8>
403808b0:	00a092        	movi	a9, 0
403808b3:	b14b      	addi.n	a11, a1, 4
403808b5:	07ad      	mov.n	a10, a7
403808b7:	0199      	s32i.n	a9, a1, 0
403808b9:	000325        	call8	403808ec <stream_half>
403808bc:	9a9c      	beqz.n	a10, 403808d9 <pulse_stream_encode+0xc1>
403808be:	01bd      	mov.n	a11, a1
403808c0:	07ad      	mov.n	a10, a7
403808c2:	0002a5        	call8	403808ec <stream_half>
403808c5:	0198      	l32i.n	a9, a1, 0
403808c7:	11a8      	l32i.n	a10, a1, 4
403808c9:	119900        	slli	a9, a9, 16
403808cc:	2099a0        	or	a9, a9, a10
403808cf:	4799      	s32i.n	a9, a7, 16
403808d1:	190c      	movi.n	a9, 1
403808d3:	144792        	s8i	a9, a7, 20
403808d6:	000186        	j	403808e0 <pulse_stream_encode+0xc8>
403808d9:	4198      	l32i.n	a9, a1, 16
403808db:	180c      	movi.n	a8, 1
403808dd:	004982        	s8i	a8, a9, 0
403808e0:	102192        	l32i	a9, a1, 64
403808e3:	180c      	movi.n	a8, 1
403808e5:	004982        	s8i	a8, a9, 0
403808e8:	f01d      	retw.n
