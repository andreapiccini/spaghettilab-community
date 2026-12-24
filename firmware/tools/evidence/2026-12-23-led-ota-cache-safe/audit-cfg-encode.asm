
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038052c <encode>:
4038052c:	008136        	entry	a1, 64
4038052f:	032282        	l32i	a8, a2, 12
40380532:	18c192        	addi	a9, a1, 24
40380535:	d14cd1        	l32r	a13, 40374a68 <_iram_text_start+0x664> (4038050c <copy_word>)
40380538:	20b440        	or	a11, a4, a4
4038053b:	006192        	s32i	a9, a1, 0
4038053e:	f4c250        	extui	a12, a5, 2, 16
40380541:	19c1f2        	addi	a15, a1, 25
40380544:	10c1e2        	addi	a14, a1, 16
40380547:	10c2a2        	addi	a10, a2, 16
4038054a:	4189      	s32i.n	a8, a1, 16
4038054c:	5139      	s32i.n	a3, a1, 20
4038054e:	000825        	call8	403805d0 <pulse_stream_encode>
40380551:	1801c2        	l8ui	a12, a1, 24
40380554:	1901b2        	l8ui	a11, a1, 25
40380557:	090c      	movi.n	a9, 0
40380559:	180c      	movi.n	a8, 1
4038055b:	8389c0        	moveqz	a8, a9, a12
4038055e:	1c0c      	movi.n	a12, 1
40380560:	939cb0        	movnez	a9, a12, a11
40380563:	888a      	add.n	a8, a8, a8
40380565:	208890        	or	a8, a8, a9
40380568:	0689      	s32i.n	a8, a6, 0
4038056a:	0a2d      	mov.n	a2, a10
4038056c:	f01d      	retw.n
