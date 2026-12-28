
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806f4 <encode>:
403806f4:	008136        	entry	a1, 64
403806f7:	032282        	l32i	a8, a2, 12
403806fa:	18c192        	addi	a9, a1, 24
403806fd:	d0e0d1        	l32r	a13, 40374a80 <_iram_text_start+0x67c> (403806cc <copy_word>)
40380700:	20b440        	or	a11, a4, a4
40380703:	006192        	s32i	a9, a1, 0
40380706:	19c1f2        	addi	a15, a1, 25
40380709:	10c1e2        	addi	a14, a1, 16
4038070c:	f4c250        	extui	a12, a5, 2, 16
4038070f:	10c2a2        	addi	a10, a2, 16
40380712:	4189      	s32i.n	a8, a1, 16
40380714:	5139      	s32i.n	a3, a1, 20
40380716:	000ea5        	call8	40380800 <pulse_stream_encode>
40380719:	190192        	l8ui	a9, a1, 25
4038071c:	180c      	movi.n	a8, 1
4038071e:	838990        	moveqz	a8, a9, a9
40380721:	1801b2        	l8ui	a11, a1, 24
40380724:	290c      	movi.n	a9, 2
40380726:	209890        	or	a9, a8, a9
40380729:	9389b0        	movnez	a8, a9, a11
4038072c:	0689      	s32i.n	a8, a6, 0
4038072e:	0a2d      	mov.n	a2, a10
40380730:	f01d      	retw.n
