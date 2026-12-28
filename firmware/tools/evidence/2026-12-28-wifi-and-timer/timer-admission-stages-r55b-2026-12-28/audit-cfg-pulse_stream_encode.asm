
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380800 <pulse_stream_encode>:
40380800:	008136        	entry	a1, 64
40380803:	102192        	l32i	a9, a1, 64
40380806:	0a0c      	movi.n	a10, 0
40380808:	0049a2        	s8i	a10, a9, 0
4038080b:	078d      	mov.n	a8, a7
4038080d:	150292        	l8ui	a9, a2, 21
40380810:	4179      	s32i.n	a7, a1, 16
40380812:	0048a2        	s8i	a10, a8, 0
40380815:	027d      	mov.n	a7, a2
40380817:	f44040        	extui	a4, a4, 0, 16
4038081a:	f9cc      	bnez.n	a9, 4038082d <pulse_stream_encode+0x2d>
4038081c:	1299      	s32i.n	a9, a2, 4
4038081e:	2299      	s32i.n	a9, a2, 8
40380820:	3299      	s32i.n	a9, a2, 12
40380822:	190c      	movi.n	a9, 1
40380824:	006232        	s32i	a3, a2, 0
40380827:	025242        	s16i	a4, a2, 4
4038082a:	154292        	s8i	a9, a2, 21
4038082d:	140792        	l8ui	a9, a7, 20
40380830:	020c      	movi.n	a2, 0
40380832:	39fc      	bnez.n	a9, 40380869 <pulse_stream_encode+0x69>
40380834:	00a092        	movi	a9, 0
40380837:	04c1b2        	addi	a11, a1, 4
4038083a:	20a770        	or	a10, a7, a7
4038083d:	0199      	s32i.n	a9, a1, 0
4038083f:	000965        	call8	403808d4 <stream_half>
40380842:	8acc      	bnez.n	a10, 4038084e <pulse_stream_encode+0x4e>
40380844:	4198      	l32i.n	a9, a1, 16
40380846:	180c      	movi.n	a8, 1
40380848:	004982        	s8i	a8, a9, 0
4038084b:	002046        	j	403808d0 <pulse_stream_encode+0xd0>
4038084e:	20b110        	or	a11, a1, a1
40380851:	20a770        	or	a10, a7, a7
40380854:	0007e5        	call8	403808d4 <stream_half>
40380857:	002192        	l32i	a9, a1, 0
4038085a:	11a8      	l32i.n	a10, a1, 4
4038085c:	119900        	slli	a9, a9, 16
4038085f:	2099a0        	or	a9, a9, a10
40380862:	4799      	s32i.n	a9, a7, 16
40380864:	190c      	movi.n	a9, 1
40380866:	144792        	s8i	a9, a7, 20
40380869:	10c7b2        	addi	a11, a7, 16
4038086c:	06ad      	mov.n	a10, a6
4038086e:	0005e0        	callx8	a5
40380871:	13ea07        	bbsi	a10, 0, 40380888 <pulse_stream_encode+0x88>
40380874:	140792        	l8ui	a9, a7, 20
40380877:	2b0c      	movi.n	a11, 2
40380879:	10aab0        	and	a10, a10, a11
4038087c:	20a9a0        	or	a10, a9, a10
4038087f:	74a0a0        	extui	a10, a10, 0, 8
40380882:	faea16        	beqz	a10, 40380834 <pulse_stream_encode+0x34>
40380885:	000306        	j	40380895 <pulse_stream_encode+0x95>
40380888:	090c      	movi.n	a9, 0
4038088a:	144792        	s8i	a9, a7, 20
4038088d:	221b      	addi.n	a2, a2, 1
4038088f:	a16a17        	bbci	a10, 1, 40380834 <pulse_stream_encode+0x34>
40380892:	000086        	j	40380898 <pulse_stream_encode+0x98>
40380895:	02f956        	bnez	a9, 403808c8 <pulse_stream_encode+0xc8>
40380898:	00a092        	movi	a9, 0
4038089b:	b14b      	addi.n	a11, a1, 4
4038089d:	07ad      	mov.n	a10, a7
4038089f:	0199      	s32i.n	a9, a1, 0
403808a1:	000325        	call8	403808d4 <stream_half>
403808a4:	9a9c      	beqz.n	a10, 403808c1 <pulse_stream_encode+0xc1>
403808a6:	01bd      	mov.n	a11, a1
403808a8:	07ad      	mov.n	a10, a7
403808aa:	0002a5        	call8	403808d4 <stream_half>
403808ad:	0198      	l32i.n	a9, a1, 0
403808af:	11a8      	l32i.n	a10, a1, 4
403808b1:	119900        	slli	a9, a9, 16
403808b4:	2099a0        	or	a9, a9, a10
403808b7:	4799      	s32i.n	a9, a7, 16
403808b9:	190c      	movi.n	a9, 1
403808bb:	144792        	s8i	a9, a7, 20
403808be:	000186        	j	403808c8 <pulse_stream_encode+0xc8>
403808c1:	4198      	l32i.n	a9, a1, 16
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808d0 <pulse_stream_encode+0xd0>:
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038084e <pulse_stream_encode+0x4e>:
4038084e:	20b110        	or	a11, a1, a1
40380851:	20a770        	or	a10, a7, a7
40380854:	0007e5        	call8	403808d4 <stream_half>
40380857:	002192        	l32i	a9, a1, 0
4038085a:	11a8      	l32i.n	a10, a1, 4
4038085c:	119900        	slli	a9, a9, 16
4038085f:	2099a0        	or	a9, a9, a10
40380862:	4799      	s32i.n	a9, a7, 16
40380864:	190c      	movi.n	a9, 1
40380866:	144792        	s8i	a9, a7, 20
40380869:	10c7b2        	addi	a11, a7, 16
4038086c:	06ad      	mov.n	a10, a6
4038086e:	0005e0        	callx8	a5
40380871:	13ea07        	bbsi	a10, 0, 40380888 <pulse_stream_encode+0x88>
40380874:	140792        	l8ui	a9, a7, 20
40380877:	2b0c      	movi.n	a11, 2
40380879:	10aab0        	and	a10, a10, a11
4038087c:	20a9a0        	or	a10, a9, a10
4038087f:	74a0a0        	extui	a10, a10, 0, 8
40380882:	faea16        	beqz	a10, 40380834 <pulse_stream_encode+0x34>
40380885:	000306        	j	40380895 <pulse_stream_encode+0x95>
40380888:	090c      	movi.n	a9, 0
4038088a:	144792        	s8i	a9, a7, 20
4038088d:	221b      	addi.n	a2, a2, 1
4038088f:	a16a17        	bbci	a10, 1, 40380834 <pulse_stream_encode+0x34>
40380892:	000086        	j	40380898 <pulse_stream_encode+0x98>
40380895:	02f956        	bnez	a9, 403808c8 <pulse_stream_encode+0xc8>
40380898:	00a092        	movi	a9, 0
4038089b:	b14b      	addi.n	a11, a1, 4
4038089d:	07ad      	mov.n	a10, a7
4038089f:	0199      	s32i.n	a9, a1, 0
403808a1:	000325        	call8	403808d4 <stream_half>
403808a4:	9a9c      	beqz.n	a10, 403808c1 <pulse_stream_encode+0xc1>
403808a6:	01bd      	mov.n	a11, a1
403808a8:	07ad      	mov.n	a10, a7
403808aa:	0002a5        	call8	403808d4 <stream_half>
403808ad:	0198      	l32i.n	a9, a1, 0
403808af:	11a8      	l32i.n	a10, a1, 4
403808b1:	119900        	slli	a9, a9, 16
403808b4:	2099a0        	or	a9, a9, a10
403808b7:	4799      	s32i.n	a9, a7, 16
403808b9:	190c      	movi.n	a9, 1
403808bb:	144792        	s8i	a9, a7, 20
403808be:	000186        	j	403808c8 <pulse_stream_encode+0xc8>
403808c1:	4198      	l32i.n	a9, a1, 16
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380895 <pulse_stream_encode+0x95>:
40380895:	02f956        	bnez	a9, 403808c8 <pulse_stream_encode+0xc8>
40380898:	00a092        	movi	a9, 0
4038089b:	b14b      	addi.n	a11, a1, 4
4038089d:	07ad      	mov.n	a10, a7
4038089f:	0199      	s32i.n	a9, a1, 0
403808a1:	000325        	call8	403808d4 <stream_half>
403808a4:	9a9c      	beqz.n	a10, 403808c1 <pulse_stream_encode+0xc1>
403808a6:	01bd      	mov.n	a11, a1
403808a8:	07ad      	mov.n	a10, a7
403808aa:	0002a5        	call8	403808d4 <stream_half>
403808ad:	0198      	l32i.n	a9, a1, 0
403808af:	11a8      	l32i.n	a10, a1, 4
403808b1:	119900        	slli	a9, a9, 16
403808b4:	2099a0        	or	a9, a9, a10
403808b7:	4799      	s32i.n	a9, a7, 16
403808b9:	190c      	movi.n	a9, 1
403808bb:	144792        	s8i	a9, a7, 20
403808be:	000186        	j	403808c8 <pulse_stream_encode+0xc8>
403808c1:	4198      	l32i.n	a9, a1, 16
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808c8 <pulse_stream_encode+0xc8>:
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808c1 <pulse_stream_encode+0xc1>:
403808c1:	4198      	l32i.n	a9, a1, 16
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380888 <pulse_stream_encode+0x88>:
40380888:	090c      	movi.n	a9, 0
4038088a:	144792        	s8i	a9, a7, 20
4038088d:	221b      	addi.n	a2, a2, 1
4038088f:	a16a17        	bbci	a10, 1, 40380834 <pulse_stream_encode+0x34>
40380892:	000086        	j	40380898 <pulse_stream_encode+0x98>
40380895:	02f956        	bnez	a9, 403808c8 <pulse_stream_encode+0xc8>
40380898:	00a092        	movi	a9, 0
4038089b:	b14b      	addi.n	a11, a1, 4
4038089d:	07ad      	mov.n	a10, a7
4038089f:	0199      	s32i.n	a9, a1, 0
403808a1:	000325        	call8	403808d4 <stream_half>
403808a4:	9a9c      	beqz.n	a10, 403808c1 <pulse_stream_encode+0xc1>
403808a6:	01bd      	mov.n	a11, a1
403808a8:	07ad      	mov.n	a10, a7
403808aa:	0002a5        	call8	403808d4 <stream_half>
403808ad:	0198      	l32i.n	a9, a1, 0
403808af:	11a8      	l32i.n	a10, a1, 4
403808b1:	119900        	slli	a9, a9, 16
403808b4:	2099a0        	or	a9, a9, a10
403808b7:	4799      	s32i.n	a9, a7, 16
403808b9:	190c      	movi.n	a9, 1
403808bb:	144792        	s8i	a9, a7, 20
403808be:	000186        	j	403808c8 <pulse_stream_encode+0xc8>
403808c1:	4198      	l32i.n	a9, a1, 16
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	102192        	l32i	a9, a1, 64
403808cb:	180c      	movi.n	a8, 1
403808cd:	004982        	s8i	a8, a9, 0
403808d0:	f01d      	retw.n
