
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038082c <pulse_stream_encode>:
4038082c:	008136        	entry	a1, 64
4038082f:	102192        	l32i	a9, a1, 64
40380832:	0a0c      	movi.n	a10, 0
40380834:	0049a2        	s8i	a10, a9, 0
40380837:	078d      	mov.n	a8, a7
40380839:	150292        	l8ui	a9, a2, 21
4038083c:	4179      	s32i.n	a7, a1, 16
4038083e:	0048a2        	s8i	a10, a8, 0
40380841:	027d      	mov.n	a7, a2
40380843:	f44040        	extui	a4, a4, 0, 16
40380846:	f9cc      	bnez.n	a9, 40380859 <pulse_stream_encode+0x2d>
40380848:	1299      	s32i.n	a9, a2, 4
4038084a:	2299      	s32i.n	a9, a2, 8
4038084c:	3299      	s32i.n	a9, a2, 12
4038084e:	190c      	movi.n	a9, 1
40380850:	006232        	s32i	a3, a2, 0
40380853:	025242        	s16i	a4, a2, 4
40380856:	154292        	s8i	a9, a2, 21
40380859:	140792        	l8ui	a9, a7, 20
4038085c:	020c      	movi.n	a2, 0
4038085e:	39fc      	bnez.n	a9, 40380895 <pulse_stream_encode+0x69>
40380860:	00a092        	movi	a9, 0
40380863:	04c1b2        	addi	a11, a1, 4
40380866:	20a770        	or	a10, a7, a7
40380869:	0199      	s32i.n	a9, a1, 0
4038086b:	000965        	call8	40380900 <stream_half>
4038086e:	8acc      	bnez.n	a10, 4038087a <pulse_stream_encode+0x4e>
40380870:	4198      	l32i.n	a9, a1, 16
40380872:	180c      	movi.n	a8, 1
40380874:	004982        	s8i	a8, a9, 0
40380877:	002046        	j	403808fc <pulse_stream_encode+0xd0>
4038087a:	20b110        	or	a11, a1, a1
4038087d:	20a770        	or	a10, a7, a7
40380880:	0007e5        	call8	40380900 <stream_half>
40380883:	002192        	l32i	a9, a1, 0
40380886:	11a8      	l32i.n	a10, a1, 4
40380888:	119900        	slli	a9, a9, 16
4038088b:	2099a0        	or	a9, a9, a10
4038088e:	4799      	s32i.n	a9, a7, 16
40380890:	190c      	movi.n	a9, 1
40380892:	144792        	s8i	a9, a7, 20
40380895:	10c7b2        	addi	a11, a7, 16
40380898:	06ad      	mov.n	a10, a6
4038089a:	0005e0        	callx8	a5
4038089d:	13ea07        	bbsi	a10, 0, 403808b4 <pulse_stream_encode+0x88>
403808a0:	140792        	l8ui	a9, a7, 20
403808a3:	2b0c      	movi.n	a11, 2
403808a5:	10aab0        	and	a10, a10, a11
403808a8:	20a9a0        	or	a10, a9, a10
403808ab:	74a0a0        	extui	a10, a10, 0, 8
403808ae:	faea16        	beqz	a10, 40380860 <pulse_stream_encode+0x34>
403808b1:	000306        	j	403808c1 <pulse_stream_encode+0x95>
403808b4:	090c      	movi.n	a9, 0
403808b6:	144792        	s8i	a9, a7, 20
403808b9:	221b      	addi.n	a2, a2, 1
403808bb:	a16a17        	bbci	a10, 1, 40380860 <pulse_stream_encode+0x34>
403808be:	000086        	j	403808c4 <pulse_stream_encode+0x98>
403808c1:	02f956        	bnez	a9, 403808f4 <pulse_stream_encode+0xc8>
403808c4:	00a092        	movi	a9, 0
403808c7:	b14b      	addi.n	a11, a1, 4
403808c9:	07ad      	mov.n	a10, a7
403808cb:	0199      	s32i.n	a9, a1, 0
403808cd:	000325        	call8	40380900 <stream_half>
403808d0:	9a9c      	beqz.n	a10, 403808ed <pulse_stream_encode+0xc1>
403808d2:	01bd      	mov.n	a11, a1
403808d4:	07ad      	mov.n	a10, a7
403808d6:	0002a5        	call8	40380900 <stream_half>
403808d9:	0198      	l32i.n	a9, a1, 0
403808db:	11a8      	l32i.n	a10, a1, 4
403808dd:	119900        	slli	a9, a9, 16
403808e0:	2099a0        	or	a9, a9, a10
403808e3:	4799      	s32i.n	a9, a7, 16
403808e5:	190c      	movi.n	a9, 1
403808e7:	144792        	s8i	a9, a7, 20
403808ea:	000186        	j	403808f4 <pulse_stream_encode+0xc8>
403808ed:	4198      	l32i.n	a9, a1, 16
403808ef:	180c      	movi.n	a8, 1
403808f1:	004982        	s8i	a8, a9, 0
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808fc <pulse_stream_encode+0xd0>:
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038087a <pulse_stream_encode+0x4e>:
4038087a:	20b110        	or	a11, a1, a1
4038087d:	20a770        	or	a10, a7, a7
40380880:	0007e5        	call8	40380900 <stream_half>
40380883:	002192        	l32i	a9, a1, 0
40380886:	11a8      	l32i.n	a10, a1, 4
40380888:	119900        	slli	a9, a9, 16
4038088b:	2099a0        	or	a9, a9, a10
4038088e:	4799      	s32i.n	a9, a7, 16
40380890:	190c      	movi.n	a9, 1
40380892:	144792        	s8i	a9, a7, 20
40380895:	10c7b2        	addi	a11, a7, 16
40380898:	06ad      	mov.n	a10, a6
4038089a:	0005e0        	callx8	a5
4038089d:	13ea07        	bbsi	a10, 0, 403808b4 <pulse_stream_encode+0x88>
403808a0:	140792        	l8ui	a9, a7, 20
403808a3:	2b0c      	movi.n	a11, 2
403808a5:	10aab0        	and	a10, a10, a11
403808a8:	20a9a0        	or	a10, a9, a10
403808ab:	74a0a0        	extui	a10, a10, 0, 8
403808ae:	faea16        	beqz	a10, 40380860 <pulse_stream_encode+0x34>
403808b1:	000306        	j	403808c1 <pulse_stream_encode+0x95>
403808b4:	090c      	movi.n	a9, 0
403808b6:	144792        	s8i	a9, a7, 20
403808b9:	221b      	addi.n	a2, a2, 1
403808bb:	a16a17        	bbci	a10, 1, 40380860 <pulse_stream_encode+0x34>
403808be:	000086        	j	403808c4 <pulse_stream_encode+0x98>
403808c1:	02f956        	bnez	a9, 403808f4 <pulse_stream_encode+0xc8>
403808c4:	00a092        	movi	a9, 0
403808c7:	b14b      	addi.n	a11, a1, 4
403808c9:	07ad      	mov.n	a10, a7
403808cb:	0199      	s32i.n	a9, a1, 0
403808cd:	000325        	call8	40380900 <stream_half>
403808d0:	9a9c      	beqz.n	a10, 403808ed <pulse_stream_encode+0xc1>
403808d2:	01bd      	mov.n	a11, a1
403808d4:	07ad      	mov.n	a10, a7
403808d6:	0002a5        	call8	40380900 <stream_half>
403808d9:	0198      	l32i.n	a9, a1, 0
403808db:	11a8      	l32i.n	a10, a1, 4
403808dd:	119900        	slli	a9, a9, 16
403808e0:	2099a0        	or	a9, a9, a10
403808e3:	4799      	s32i.n	a9, a7, 16
403808e5:	190c      	movi.n	a9, 1
403808e7:	144792        	s8i	a9, a7, 20
403808ea:	000186        	j	403808f4 <pulse_stream_encode+0xc8>
403808ed:	4198      	l32i.n	a9, a1, 16
403808ef:	180c      	movi.n	a8, 1
403808f1:	004982        	s8i	a8, a9, 0
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808c1 <pulse_stream_encode+0x95>:
403808c1:	02f956        	bnez	a9, 403808f4 <pulse_stream_encode+0xc8>
403808c4:	00a092        	movi	a9, 0
403808c7:	b14b      	addi.n	a11, a1, 4
403808c9:	07ad      	mov.n	a10, a7
403808cb:	0199      	s32i.n	a9, a1, 0
403808cd:	000325        	call8	40380900 <stream_half>
403808d0:	9a9c      	beqz.n	a10, 403808ed <pulse_stream_encode+0xc1>
403808d2:	01bd      	mov.n	a11, a1
403808d4:	07ad      	mov.n	a10, a7
403808d6:	0002a5        	call8	40380900 <stream_half>
403808d9:	0198      	l32i.n	a9, a1, 0
403808db:	11a8      	l32i.n	a10, a1, 4
403808dd:	119900        	slli	a9, a9, 16
403808e0:	2099a0        	or	a9, a9, a10
403808e3:	4799      	s32i.n	a9, a7, 16
403808e5:	190c      	movi.n	a9, 1
403808e7:	144792        	s8i	a9, a7, 20
403808ea:	000186        	j	403808f4 <pulse_stream_encode+0xc8>
403808ed:	4198      	l32i.n	a9, a1, 16
403808ef:	180c      	movi.n	a8, 1
403808f1:	004982        	s8i	a8, a9, 0
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808f4 <pulse_stream_encode+0xc8>:
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808ed <pulse_stream_encode+0xc1>:
403808ed:	4198      	l32i.n	a9, a1, 16
403808ef:	180c      	movi.n	a8, 1
403808f1:	004982        	s8i	a8, a9, 0
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808b4 <pulse_stream_encode+0x88>:
403808b4:	090c      	movi.n	a9, 0
403808b6:	144792        	s8i	a9, a7, 20
403808b9:	221b      	addi.n	a2, a2, 1
403808bb:	a16a17        	bbci	a10, 1, 40380860 <pulse_stream_encode+0x34>
403808be:	000086        	j	403808c4 <pulse_stream_encode+0x98>
403808c1:	02f956        	bnez	a9, 403808f4 <pulse_stream_encode+0xc8>
403808c4:	00a092        	movi	a9, 0
403808c7:	b14b      	addi.n	a11, a1, 4
403808c9:	07ad      	mov.n	a10, a7
403808cb:	0199      	s32i.n	a9, a1, 0
403808cd:	000325        	call8	40380900 <stream_half>
403808d0:	9a9c      	beqz.n	a10, 403808ed <pulse_stream_encode+0xc1>
403808d2:	01bd      	mov.n	a11, a1
403808d4:	07ad      	mov.n	a10, a7
403808d6:	0002a5        	call8	40380900 <stream_half>
403808d9:	0198      	l32i.n	a9, a1, 0
403808db:	11a8      	l32i.n	a10, a1, 4
403808dd:	119900        	slli	a9, a9, 16
403808e0:	2099a0        	or	a9, a9, a10
403808e3:	4799      	s32i.n	a9, a7, 16
403808e5:	190c      	movi.n	a9, 1
403808e7:	144792        	s8i	a9, a7, 20
403808ea:	000186        	j	403808f4 <pulse_stream_encode+0xc8>
403808ed:	4198      	l32i.n	a9, a1, 16
403808ef:	180c      	movi.n	a8, 1
403808f1:	004982        	s8i	a8, a9, 0
403808f4:	102192        	l32i	a9, a1, 64
403808f7:	180c      	movi.n	a8, 1
403808f9:	004982        	s8i	a8, a9, 0
403808fc:	f01d      	retw.n
