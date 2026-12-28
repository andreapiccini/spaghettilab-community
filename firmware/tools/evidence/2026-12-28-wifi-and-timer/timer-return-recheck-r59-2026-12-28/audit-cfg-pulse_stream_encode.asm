
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403807f8 <pulse_stream_encode>:
403807f8:	008136        	entry	a1, 64
403807fb:	102192        	l32i	a9, a1, 64
403807fe:	0a0c      	movi.n	a10, 0
40380800:	0049a2        	s8i	a10, a9, 0
40380803:	078d      	mov.n	a8, a7
40380805:	150292        	l8ui	a9, a2, 21
40380808:	4179      	s32i.n	a7, a1, 16
4038080a:	0048a2        	s8i	a10, a8, 0
4038080d:	027d      	mov.n	a7, a2
4038080f:	f44040        	extui	a4, a4, 0, 16
40380812:	f9cc      	bnez.n	a9, 40380825 <pulse_stream_encode+0x2d>
40380814:	1299      	s32i.n	a9, a2, 4
40380816:	2299      	s32i.n	a9, a2, 8
40380818:	3299      	s32i.n	a9, a2, 12
4038081a:	190c      	movi.n	a9, 1
4038081c:	006232        	s32i	a3, a2, 0
4038081f:	025242        	s16i	a4, a2, 4
40380822:	154292        	s8i	a9, a2, 21
40380825:	140792        	l8ui	a9, a7, 20
40380828:	020c      	movi.n	a2, 0
4038082a:	39fc      	bnez.n	a9, 40380861 <pulse_stream_encode+0x69>
4038082c:	00a092        	movi	a9, 0
4038082f:	04c1b2        	addi	a11, a1, 4
40380832:	20a770        	or	a10, a7, a7
40380835:	0199      	s32i.n	a9, a1, 0
40380837:	000965        	call8	403808cc <stream_half>
4038083a:	8acc      	bnez.n	a10, 40380846 <pulse_stream_encode+0x4e>
4038083c:	4198      	l32i.n	a9, a1, 16
4038083e:	180c      	movi.n	a8, 1
40380840:	004982        	s8i	a8, a9, 0
40380843:	002046        	j	403808c8 <pulse_stream_encode+0xd0>
40380846:	20b110        	or	a11, a1, a1
40380849:	20a770        	or	a10, a7, a7
4038084c:	0007e5        	call8	403808cc <stream_half>
4038084f:	002192        	l32i	a9, a1, 0
40380852:	11a8      	l32i.n	a10, a1, 4
40380854:	119900        	slli	a9, a9, 16
40380857:	2099a0        	or	a9, a9, a10
4038085a:	4799      	s32i.n	a9, a7, 16
4038085c:	190c      	movi.n	a9, 1
4038085e:	144792        	s8i	a9, a7, 20
40380861:	10c7b2        	addi	a11, a7, 16
40380864:	06ad      	mov.n	a10, a6
40380866:	0005e0        	callx8	a5
40380869:	13ea07        	bbsi	a10, 0, 40380880 <pulse_stream_encode+0x88>
4038086c:	140792        	l8ui	a9, a7, 20
4038086f:	2b0c      	movi.n	a11, 2
40380871:	10aab0        	and	a10, a10, a11
40380874:	20a9a0        	or	a10, a9, a10
40380877:	74a0a0        	extui	a10, a10, 0, 8
4038087a:	faea16        	beqz	a10, 4038082c <pulse_stream_encode+0x34>
4038087d:	000306        	j	4038088d <pulse_stream_encode+0x95>
40380880:	090c      	movi.n	a9, 0
40380882:	144792        	s8i	a9, a7, 20
40380885:	221b      	addi.n	a2, a2, 1
40380887:	a16a17        	bbci	a10, 1, 4038082c <pulse_stream_encode+0x34>
4038088a:	000086        	j	40380890 <pulse_stream_encode+0x98>
4038088d:	02f956        	bnez	a9, 403808c0 <pulse_stream_encode+0xc8>
40380890:	00a092        	movi	a9, 0
40380893:	b14b      	addi.n	a11, a1, 4
40380895:	07ad      	mov.n	a10, a7
40380897:	0199      	s32i.n	a9, a1, 0
40380899:	000325        	call8	403808cc <stream_half>
4038089c:	9a9c      	beqz.n	a10, 403808b9 <pulse_stream_encode+0xc1>
4038089e:	01bd      	mov.n	a11, a1
403808a0:	07ad      	mov.n	a10, a7
403808a2:	0002a5        	call8	403808cc <stream_half>
403808a5:	0198      	l32i.n	a9, a1, 0
403808a7:	11a8      	l32i.n	a10, a1, 4
403808a9:	119900        	slli	a9, a9, 16
403808ac:	2099a0        	or	a9, a9, a10
403808af:	4799      	s32i.n	a9, a7, 16
403808b1:	190c      	movi.n	a9, 1
403808b3:	144792        	s8i	a9, a7, 20
403808b6:	000186        	j	403808c0 <pulse_stream_encode+0xc8>
403808b9:	4198      	l32i.n	a9, a1, 16
403808bb:	180c      	movi.n	a8, 1
403808bd:	004982        	s8i	a8, a9, 0
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808c8 <pulse_stream_encode+0xd0>:
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380846 <pulse_stream_encode+0x4e>:
40380846:	20b110        	or	a11, a1, a1
40380849:	20a770        	or	a10, a7, a7
4038084c:	0007e5        	call8	403808cc <stream_half>
4038084f:	002192        	l32i	a9, a1, 0
40380852:	11a8      	l32i.n	a10, a1, 4
40380854:	119900        	slli	a9, a9, 16
40380857:	2099a0        	or	a9, a9, a10
4038085a:	4799      	s32i.n	a9, a7, 16
4038085c:	190c      	movi.n	a9, 1
4038085e:	144792        	s8i	a9, a7, 20
40380861:	10c7b2        	addi	a11, a7, 16
40380864:	06ad      	mov.n	a10, a6
40380866:	0005e0        	callx8	a5
40380869:	13ea07        	bbsi	a10, 0, 40380880 <pulse_stream_encode+0x88>
4038086c:	140792        	l8ui	a9, a7, 20
4038086f:	2b0c      	movi.n	a11, 2
40380871:	10aab0        	and	a10, a10, a11
40380874:	20a9a0        	or	a10, a9, a10
40380877:	74a0a0        	extui	a10, a10, 0, 8
4038087a:	faea16        	beqz	a10, 4038082c <pulse_stream_encode+0x34>
4038087d:	000306        	j	4038088d <pulse_stream_encode+0x95>
40380880:	090c      	movi.n	a9, 0
40380882:	144792        	s8i	a9, a7, 20
40380885:	221b      	addi.n	a2, a2, 1
40380887:	a16a17        	bbci	a10, 1, 4038082c <pulse_stream_encode+0x34>
4038088a:	000086        	j	40380890 <pulse_stream_encode+0x98>
4038088d:	02f956        	bnez	a9, 403808c0 <pulse_stream_encode+0xc8>
40380890:	00a092        	movi	a9, 0
40380893:	b14b      	addi.n	a11, a1, 4
40380895:	07ad      	mov.n	a10, a7
40380897:	0199      	s32i.n	a9, a1, 0
40380899:	000325        	call8	403808cc <stream_half>
4038089c:	9a9c      	beqz.n	a10, 403808b9 <pulse_stream_encode+0xc1>
4038089e:	01bd      	mov.n	a11, a1
403808a0:	07ad      	mov.n	a10, a7
403808a2:	0002a5        	call8	403808cc <stream_half>
403808a5:	0198      	l32i.n	a9, a1, 0
403808a7:	11a8      	l32i.n	a10, a1, 4
403808a9:	119900        	slli	a9, a9, 16
403808ac:	2099a0        	or	a9, a9, a10
403808af:	4799      	s32i.n	a9, a7, 16
403808b1:	190c      	movi.n	a9, 1
403808b3:	144792        	s8i	a9, a7, 20
403808b6:	000186        	j	403808c0 <pulse_stream_encode+0xc8>
403808b9:	4198      	l32i.n	a9, a1, 16
403808bb:	180c      	movi.n	a8, 1
403808bd:	004982        	s8i	a8, a9, 0
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038088d <pulse_stream_encode+0x95>:
4038088d:	02f956        	bnez	a9, 403808c0 <pulse_stream_encode+0xc8>
40380890:	00a092        	movi	a9, 0
40380893:	b14b      	addi.n	a11, a1, 4
40380895:	07ad      	mov.n	a10, a7
40380897:	0199      	s32i.n	a9, a1, 0
40380899:	000325        	call8	403808cc <stream_half>
4038089c:	9a9c      	beqz.n	a10, 403808b9 <pulse_stream_encode+0xc1>
4038089e:	01bd      	mov.n	a11, a1
403808a0:	07ad      	mov.n	a10, a7
403808a2:	0002a5        	call8	403808cc <stream_half>
403808a5:	0198      	l32i.n	a9, a1, 0
403808a7:	11a8      	l32i.n	a10, a1, 4
403808a9:	119900        	slli	a9, a9, 16
403808ac:	2099a0        	or	a9, a9, a10
403808af:	4799      	s32i.n	a9, a7, 16
403808b1:	190c      	movi.n	a9, 1
403808b3:	144792        	s8i	a9, a7, 20
403808b6:	000186        	j	403808c0 <pulse_stream_encode+0xc8>
403808b9:	4198      	l32i.n	a9, a1, 16
403808bb:	180c      	movi.n	a8, 1
403808bd:	004982        	s8i	a8, a9, 0
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808c0 <pulse_stream_encode+0xc8>:
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403808b9 <pulse_stream_encode+0xc1>:
403808b9:	4198      	l32i.n	a9, a1, 16
403808bb:	180c      	movi.n	a8, 1
403808bd:	004982        	s8i	a8, a9, 0
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380880 <pulse_stream_encode+0x88>:
40380880:	090c      	movi.n	a9, 0
40380882:	144792        	s8i	a9, a7, 20
40380885:	221b      	addi.n	a2, a2, 1
40380887:	a16a17        	bbci	a10, 1, 4038082c <pulse_stream_encode+0x34>
4038088a:	000086        	j	40380890 <pulse_stream_encode+0x98>
4038088d:	02f956        	bnez	a9, 403808c0 <pulse_stream_encode+0xc8>
40380890:	00a092        	movi	a9, 0
40380893:	b14b      	addi.n	a11, a1, 4
40380895:	07ad      	mov.n	a10, a7
40380897:	0199      	s32i.n	a9, a1, 0
40380899:	000325        	call8	403808cc <stream_half>
4038089c:	9a9c      	beqz.n	a10, 403808b9 <pulse_stream_encode+0xc1>
4038089e:	01bd      	mov.n	a11, a1
403808a0:	07ad      	mov.n	a10, a7
403808a2:	0002a5        	call8	403808cc <stream_half>
403808a5:	0198      	l32i.n	a9, a1, 0
403808a7:	11a8      	l32i.n	a10, a1, 4
403808a9:	119900        	slli	a9, a9, 16
403808ac:	2099a0        	or	a9, a9, a10
403808af:	4799      	s32i.n	a9, a7, 16
403808b1:	190c      	movi.n	a9, 1
403808b3:	144792        	s8i	a9, a7, 20
403808b6:	000186        	j	403808c0 <pulse_stream_encode+0xc8>
403808b9:	4198      	l32i.n	a9, a1, 16
403808bb:	180c      	movi.n	a8, 1
403808bd:	004982        	s8i	a8, a9, 0
403808c0:	102192        	l32i	a9, a1, 64
403808c3:	180c      	movi.n	a8, 1
403808c5:	004982        	s8i	a8, a9, 0
403808c8:	f01d      	retw.n
