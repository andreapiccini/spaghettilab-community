
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380598 <fullTickProbe>:
40380598:	004136        	entry	a1, 32
4038059b:	20a220        	or	a10, a2, a2
4038059e:	03ea20        	rsr.ccount	a2
403805a1:	060925        	call8	40386634 <SysTickIsrHandler>
403805a4:	03eab0        	rsr.ccount	a11
403805a7:	d131a1        	l32r	a10, 40374a6c <_iram_text_start+0x668> (3fca90f4 <tickCursor>)
403805aa:	d131c1        	l32r	a12, 40374a70 <_iram_text_start+0x66c> (3fca90f8 <tickRing>)
403805ad:	0020c0        	memw
403805b0:	002a92        	l32i	a9, a10, 0
403805b3:	248090        	extui	a8, a9, 0, 3
403805b6:	908880        	addx2	a8, a8, a8
403805b9:	a088c0        	addx4	a8, a8, a12
403805bc:	0020c0        	memw
403805bf:	006822        	s32i	a2, a8, 0
403805c2:	0020c0        	memw
403805c5:	18b9      	s32i.n	a11, a8, 4
403805c7:	991b      	addi.n	a9, a9, 1
403805c9:	0020c0        	memw
403805cc:	2899      	s32i.n	a9, a8, 8
403805ce:	0020c0        	memw
403805d1:	0020c0        	memw
403805d4:	0a99      	s32i.n	a9, a10, 0
403805d6:	f01d      	retw.n
