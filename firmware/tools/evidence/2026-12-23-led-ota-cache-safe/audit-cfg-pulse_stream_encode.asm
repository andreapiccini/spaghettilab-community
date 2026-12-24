
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403805d0 <pulse_stream_encode>:
403805d0:	008136        	entry	a1, 64
403805d3:	102192        	l32i	a9, a1, 64
403805d6:	0a0c      	movi.n	a10, 0
403805d8:	0049a2        	s8i	a10, a9, 0
403805db:	078d      	mov.n	a8, a7
403805dd:	150292        	l8ui	a9, a2, 21
403805e0:	4179      	s32i.n	a7, a1, 16
403805e2:	0048a2        	s8i	a10, a8, 0
403805e5:	027d      	mov.n	a7, a2
403805e7:	f44040        	extui	a4, a4, 0, 16
403805ea:	f9cc      	bnez.n	a9, 403805fd <pulse_stream_encode+0x2d>
403805ec:	1299      	s32i.n	a9, a2, 4
403805ee:	2299      	s32i.n	a9, a2, 8
403805f0:	3299      	s32i.n	a9, a2, 12
403805f2:	190c      	movi.n	a9, 1
403805f4:	006232        	s32i	a3, a2, 0
403805f7:	025242        	s16i	a4, a2, 4
403805fa:	154292        	s8i	a9, a2, 21
403805fd:	140792        	l8ui	a9, a7, 20
40380600:	020c      	movi.n	a2, 0
40380602:	39fc      	bnez.n	a9, 40380639 <pulse_stream_encode+0x69>
40380604:	00a092        	movi	a9, 0
40380607:	04c1b2        	addi	a11, a1, 4
4038060a:	20a770        	or	a10, a7, a7
4038060d:	0199      	s32i.n	a9, a1, 0
4038060f:	000965        	call8	403806a4 <stream_half>
40380612:	8acc      	bnez.n	a10, 4038061e <pulse_stream_encode+0x4e>
40380614:	4198      	l32i.n	a9, a1, 16
40380616:	180c      	movi.n	a8, 1
40380618:	004982        	s8i	a8, a9, 0
4038061b:	002046        	j	403806a0 <pulse_stream_encode+0xd0>
4038061e:	20b110        	or	a11, a1, a1
40380621:	20a770        	or	a10, a7, a7
40380624:	0007e5        	call8	403806a4 <stream_half>
40380627:	002192        	l32i	a9, a1, 0
4038062a:	11a8      	l32i.n	a10, a1, 4
4038062c:	119900        	slli	a9, a9, 16
4038062f:	2099a0        	or	a9, a9, a10
40380632:	4799      	s32i.n	a9, a7, 16
40380634:	190c      	movi.n	a9, 1
40380636:	144792        	s8i	a9, a7, 20
40380639:	10c7b2        	addi	a11, a7, 16
4038063c:	06ad      	mov.n	a10, a6
4038063e:	0005e0        	callx8	a5
40380641:	13ea07        	bbsi	a10, 0, 40380658 <pulse_stream_encode+0x88>
40380644:	140792        	l8ui	a9, a7, 20
40380647:	2b0c      	movi.n	a11, 2
40380649:	10aab0        	and	a10, a10, a11
4038064c:	20a9a0        	or	a10, a9, a10
4038064f:	74a0a0        	extui	a10, a10, 0, 8
40380652:	faea16        	beqz	a10, 40380604 <pulse_stream_encode+0x34>
40380655:	000306        	j	40380665 <pulse_stream_encode+0x95>
40380658:	090c      	movi.n	a9, 0
4038065a:	144792        	s8i	a9, a7, 20
4038065d:	221b      	addi.n	a2, a2, 1
4038065f:	a16a17        	bbci	a10, 1, 40380604 <pulse_stream_encode+0x34>
40380662:	000086        	j	40380668 <pulse_stream_encode+0x98>
40380665:	02f956        	bnez	a9, 40380698 <pulse_stream_encode+0xc8>
40380668:	00a092        	movi	a9, 0
4038066b:	b14b      	addi.n	a11, a1, 4
4038066d:	07ad      	mov.n	a10, a7
4038066f:	0199      	s32i.n	a9, a1, 0
40380671:	000325        	call8	403806a4 <stream_half>
40380674:	9a9c      	beqz.n	a10, 40380691 <pulse_stream_encode+0xc1>
40380676:	01bd      	mov.n	a11, a1
40380678:	07ad      	mov.n	a10, a7
4038067a:	0002a5        	call8	403806a4 <stream_half>
4038067d:	0198      	l32i.n	a9, a1, 0
4038067f:	11a8      	l32i.n	a10, a1, 4
40380681:	119900        	slli	a9, a9, 16
40380684:	2099a0        	or	a9, a9, a10
40380687:	4799      	s32i.n	a9, a7, 16
40380689:	190c      	movi.n	a9, 1
4038068b:	144792        	s8i	a9, a7, 20
4038068e:	000186        	j	40380698 <pulse_stream_encode+0xc8>
40380691:	4198      	l32i.n	a9, a1, 16
40380693:	180c      	movi.n	a8, 1
40380695:	004982        	s8i	a8, a9, 0
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806a0 <pulse_stream_encode+0xd0>:
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038061e <pulse_stream_encode+0x4e>:
4038061e:	20b110        	or	a11, a1, a1
40380621:	20a770        	or	a10, a7, a7
40380624:	0007e5        	call8	403806a4 <stream_half>
40380627:	002192        	l32i	a9, a1, 0
4038062a:	11a8      	l32i.n	a10, a1, 4
4038062c:	119900        	slli	a9, a9, 16
4038062f:	2099a0        	or	a9, a9, a10
40380632:	4799      	s32i.n	a9, a7, 16
40380634:	190c      	movi.n	a9, 1
40380636:	144792        	s8i	a9, a7, 20
40380639:	10c7b2        	addi	a11, a7, 16
4038063c:	06ad      	mov.n	a10, a6
4038063e:	0005e0        	callx8	a5
40380641:	13ea07        	bbsi	a10, 0, 40380658 <pulse_stream_encode+0x88>
40380644:	140792        	l8ui	a9, a7, 20
40380647:	2b0c      	movi.n	a11, 2
40380649:	10aab0        	and	a10, a10, a11
4038064c:	20a9a0        	or	a10, a9, a10
4038064f:	74a0a0        	extui	a10, a10, 0, 8
40380652:	faea16        	beqz	a10, 40380604 <pulse_stream_encode+0x34>
40380655:	000306        	j	40380665 <pulse_stream_encode+0x95>
40380658:	090c      	movi.n	a9, 0
4038065a:	144792        	s8i	a9, a7, 20
4038065d:	221b      	addi.n	a2, a2, 1
4038065f:	a16a17        	bbci	a10, 1, 40380604 <pulse_stream_encode+0x34>
40380662:	000086        	j	40380668 <pulse_stream_encode+0x98>
40380665:	02f956        	bnez	a9, 40380698 <pulse_stream_encode+0xc8>
40380668:	00a092        	movi	a9, 0
4038066b:	b14b      	addi.n	a11, a1, 4
4038066d:	07ad      	mov.n	a10, a7
4038066f:	0199      	s32i.n	a9, a1, 0
40380671:	000325        	call8	403806a4 <stream_half>
40380674:	9a9c      	beqz.n	a10, 40380691 <pulse_stream_encode+0xc1>
40380676:	01bd      	mov.n	a11, a1
40380678:	07ad      	mov.n	a10, a7
4038067a:	0002a5        	call8	403806a4 <stream_half>
4038067d:	0198      	l32i.n	a9, a1, 0
4038067f:	11a8      	l32i.n	a10, a1, 4
40380681:	119900        	slli	a9, a9, 16
40380684:	2099a0        	or	a9, a9, a10
40380687:	4799      	s32i.n	a9, a7, 16
40380689:	190c      	movi.n	a9, 1
4038068b:	144792        	s8i	a9, a7, 20
4038068e:	000186        	j	40380698 <pulse_stream_encode+0xc8>
40380691:	4198      	l32i.n	a9, a1, 16
40380693:	180c      	movi.n	a8, 1
40380695:	004982        	s8i	a8, a9, 0
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380665 <pulse_stream_encode+0x95>:
40380665:	02f956        	bnez	a9, 40380698 <pulse_stream_encode+0xc8>
40380668:	00a092        	movi	a9, 0
4038066b:	b14b      	addi.n	a11, a1, 4
4038066d:	07ad      	mov.n	a10, a7
4038066f:	0199      	s32i.n	a9, a1, 0
40380671:	000325        	call8	403806a4 <stream_half>
40380674:	9a9c      	beqz.n	a10, 40380691 <pulse_stream_encode+0xc1>
40380676:	01bd      	mov.n	a11, a1
40380678:	07ad      	mov.n	a10, a7
4038067a:	0002a5        	call8	403806a4 <stream_half>
4038067d:	0198      	l32i.n	a9, a1, 0
4038067f:	11a8      	l32i.n	a10, a1, 4
40380681:	119900        	slli	a9, a9, 16
40380684:	2099a0        	or	a9, a9, a10
40380687:	4799      	s32i.n	a9, a7, 16
40380689:	190c      	movi.n	a9, 1
4038068b:	144792        	s8i	a9, a7, 20
4038068e:	000186        	j	40380698 <pulse_stream_encode+0xc8>
40380691:	4198      	l32i.n	a9, a1, 16
40380693:	180c      	movi.n	a8, 1
40380695:	004982        	s8i	a8, a9, 0
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380698 <pulse_stream_encode+0xc8>:
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380691 <pulse_stream_encode+0xc1>:
40380691:	4198      	l32i.n	a9, a1, 16
40380693:	180c      	movi.n	a8, 1
40380695:	004982        	s8i	a8, a9, 0
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n


/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380658 <pulse_stream_encode+0x88>:
40380658:	090c      	movi.n	a9, 0
4038065a:	144792        	s8i	a9, a7, 20
4038065d:	221b      	addi.n	a2, a2, 1
4038065f:	a16a17        	bbci	a10, 1, 40380604 <pulse_stream_encode+0x34>
40380662:	000086        	j	40380668 <pulse_stream_encode+0x98>
40380665:	02f956        	bnez	a9, 40380698 <pulse_stream_encode+0xc8>
40380668:	00a092        	movi	a9, 0
4038066b:	b14b      	addi.n	a11, a1, 4
4038066d:	07ad      	mov.n	a10, a7
4038066f:	0199      	s32i.n	a9, a1, 0
40380671:	000325        	call8	403806a4 <stream_half>
40380674:	9a9c      	beqz.n	a10, 40380691 <pulse_stream_encode+0xc1>
40380676:	01bd      	mov.n	a11, a1
40380678:	07ad      	mov.n	a10, a7
4038067a:	0002a5        	call8	403806a4 <stream_half>
4038067d:	0198      	l32i.n	a9, a1, 0
4038067f:	11a8      	l32i.n	a10, a1, 4
40380681:	119900        	slli	a9, a9, 16
40380684:	2099a0        	or	a9, a9, a10
40380687:	4799      	s32i.n	a9, a7, 16
40380689:	190c      	movi.n	a9, 1
4038068b:	144792        	s8i	a9, a7, 20
4038068e:	000186        	j	40380698 <pulse_stream_encode+0xc8>
40380691:	4198      	l32i.n	a9, a1, 16
40380693:	180c      	movi.n	a8, 1
40380695:	004982        	s8i	a8, a9, 0
40380698:	102192        	l32i	a9, a1, 64
4038069b:	180c      	movi.n	a8, 1
4038069d:	004982        	s8i	a8, a9, 0
403806a0:	f01d      	retw.n
