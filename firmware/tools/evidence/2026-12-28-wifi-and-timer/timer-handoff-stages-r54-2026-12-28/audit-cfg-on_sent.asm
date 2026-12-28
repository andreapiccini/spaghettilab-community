
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-handoff-stages-r54-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038074c <on_sent>:
4038074c:	006136        	entry	a1, 48
4038074f:	d0ce21        	l32r	a2, 40374a88 <_iram_text_start+0x684> (3fca3460 <guard>)
40380752:	fb7c      	movi.n	a11, -1
40380754:	02ad      	mov.n	a10, a2
40380756:	057c65        	call8	40385f1c <xPortEnterCriticalTimeout>
40380759:	0488      	l32i.n	a8, a4, 0
4038075b:	093866        	bnei	a8, 3, 40380768 <on_sent+0x1c>
4038075e:	180c      	movi.n	a8, 1
40380760:	064482        	s8i	a8, a4, 6
40380763:	080c      	movi.n	a8, 0
40380765:	055482        	s16i	a8, a4, 10
40380768:	20a220        	or	a10, a2, a2
4038076b:	059025        	call8	4038606c <vPortExitCritical>
4038076e:	d0c781        	l32r	a8, 40374a8c <_iram_text_start+0x688> (3fcbcddc <worker>)
40380771:	00a0b2        	movi	a11, 0
40380774:	08a8      	l32i.n	a10, a8, 0
40380776:	01cd      	mov.n	a12, a1
40380778:	01b9      	s32i.n	a11, a1, 0
4038077a:	0898e5        	call8	40389108 <vTaskGenericNotifyGiveFromISR>
4038077d:	0128      	l32i.n	a2, a1, 0
4038077f:	220b      	addi.n	a2, a2, -1
40380781:	40f220        	nsau	a2, a2
40380784:	412520        	srli	a2, a2, 5
40380787:	f01d      	retw.n
