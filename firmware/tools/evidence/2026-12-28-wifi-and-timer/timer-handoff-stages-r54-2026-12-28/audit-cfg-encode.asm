
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038070c <encode>:
4038070c:	008136        	entry	a1, 64
4038070f:	032282        	l32i	a8, a2, 12
40380712:	18c192        	addi	a9, a1, 24
40380715:	d0dbd1        	l32r	a13, 40374a84 <_iram_text_start+0x680> (403806e4 <copy_word>)
40380718:	20b440        	or	a11, a4, a4
4038071b:	006192        	s32i	a9, a1, 0
4038071e:	19c1f2        	addi	a15, a1, 25
40380721:	10c1e2        	addi	a14, a1, 16
40380724:	f4c250        	extui	a12, a5, 2, 16
40380727:	10c2a2        	addi	a10, a2, 16
4038072a:	4189      	s32i.n	a8, a1, 16
4038072c:	5139      	s32i.n	a3, a1, 20
4038072e:	000ea5        	call8	40380818 <pulse_stream_encode>
40380731:	190192        	l8ui	a9, a1, 25
40380734:	180c      	movi.n	a8, 1
40380736:	838990        	moveqz	a8, a9, a9
40380739:	1801b2        	l8ui	a11, a1, 24
4038073c:	290c      	movi.n	a9, 2
4038073e:	209890        	or	a9, a8, a9
40380741:	9389b0        	movnez	a8, a9, a11
40380744:	0689      	s32i.n	a8, a6, 0
40380746:	0a2d      	mov.n	a2, a10
40380748:	f01d      	retw.n
