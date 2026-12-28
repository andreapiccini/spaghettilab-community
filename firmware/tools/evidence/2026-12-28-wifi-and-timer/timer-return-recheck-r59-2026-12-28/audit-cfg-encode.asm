
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403806ec <encode>:
403806ec:	008136        	entry	a1, 64
403806ef:	032282        	l32i	a8, a2, 12
403806f2:	18c192        	addi	a9, a1, 24
403806f5:	d0e2d1        	l32r	a13, 40374a80 <_iram_text_start+0x67c> (403806c4 <copy_word>)
403806f8:	20b440        	or	a11, a4, a4
403806fb:	006192        	s32i	a9, a1, 0
403806fe:	19c1f2        	addi	a15, a1, 25
40380701:	10c1e2        	addi	a14, a1, 16
40380704:	f4c250        	extui	a12, a5, 2, 16
40380707:	10c2a2        	addi	a10, a2, 16
4038070a:	4189      	s32i.n	a8, a1, 16
4038070c:	5139      	s32i.n	a3, a1, 20
4038070e:	000ea5        	call8	403807f8 <pulse_stream_encode>
40380711:	190192        	l8ui	a9, a1, 25
40380714:	180c      	movi.n	a8, 1
40380716:	838990        	moveqz	a8, a9, a9
40380719:	1801b2        	l8ui	a11, a1, 24
4038071c:	290c      	movi.n	a9, 2
4038071e:	209890        	or	a9, a8, a9
40380721:	9389b0        	movnez	a8, a9, a11
40380724:	0689      	s32i.n	a8, a6, 0
40380726:	0a2d      	mov.n	a2, a10
40380728:	f01d      	retw.n
