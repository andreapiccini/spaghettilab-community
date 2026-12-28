
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380738 <encode>:
40380738:	008136        	entry	a1, 64
4038073b:	032282        	l32i	a8, a2, 12
4038073e:	18c192        	addi	a9, a1, 24
40380741:	d0d1d1        	l32r	a13, 40374a88 <_iram_text_start+0x684> (40380710 <copy_word>)
40380744:	20b440        	or	a11, a4, a4
40380747:	006192        	s32i	a9, a1, 0
4038074a:	19c1f2        	addi	a15, a1, 25
4038074d:	10c1e2        	addi	a14, a1, 16
40380750:	f4c250        	extui	a12, a5, 2, 16
40380753:	10c2a2        	addi	a10, a2, 16
40380756:	4189      	s32i.n	a8, a1, 16
40380758:	5139      	s32i.n	a3, a1, 20
4038075a:	000ea5        	call8	40380844 <pulse_stream_encode>
4038075d:	190192        	l8ui	a9, a1, 25
40380760:	180c      	movi.n	a8, 1
40380762:	838990        	moveqz	a8, a9, a9
40380765:	1801b2        	l8ui	a11, a1, 24
40380768:	290c      	movi.n	a9, 2
4038076a:	209890        	or	a9, a8, a9
4038076d:	9389b0        	movnez	a8, a9, a11
40380770:	0689      	s32i.n	a8, a6, 0
40380772:	0a2d      	mov.n	a2, a10
40380774:	f01d      	retw.n
