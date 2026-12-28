
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380714 <encode>:
40380714:	008136        	entry	a1, 64
40380717:	032282        	l32i	a8, a2, 12
4038071a:	18c192        	addi	a9, a1, 24
4038071d:	d0dad1        	l32r	a13, 40374a88 <_iram_text_start+0x684> (403806ec <copy_word>)
40380720:	20b440        	or	a11, a4, a4
40380723:	006192        	s32i	a9, a1, 0
40380726:	19c1f2        	addi	a15, a1, 25
40380729:	10c1e2        	addi	a14, a1, 16
4038072c:	f4c250        	extui	a12, a5, 2, 16
4038072f:	10c2a2        	addi	a10, a2, 16
40380732:	4189      	s32i.n	a8, a1, 16
40380734:	5139      	s32i.n	a3, a1, 20
40380736:	000ea5        	call8	40380820 <pulse_stream_encode>
40380739:	190192        	l8ui	a9, a1, 25
4038073c:	180c      	movi.n	a8, 1
4038073e:	838990        	moveqz	a8, a9, a9
40380741:	1801b2        	l8ui	a11, a1, 24
40380744:	290c      	movi.n	a9, 2
40380746:	209890        	or	a9, a8, a9
40380749:	9389b0        	movnez	a8, a9, a11
4038074c:	0689      	s32i.n	a8, a6, 0
4038074e:	0a2d      	mov.n	a2, a10
40380750:	f01d      	retw.n
