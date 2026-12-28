
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-admission-stages-r55b-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380734 <on_sent>:
40380734:	006136        	entry	a1, 48
40380737:	d0d321        	l32r	a2, 40374a84 <_iram_text_start+0x680> (3fca3460 <guard>)
4038073a:	fb7c      	movi.n	a11, -1
4038073c:	02ad      	mov.n	a10, a2
4038073e:	057c65        	call8	40385f04 <xPortEnterCriticalTimeout>
40380741:	0488      	l32i.n	a8, a4, 0
40380743:	093866        	bnei	a8, 3, 40380750 <on_sent+0x1c>
40380746:	180c      	movi.n	a8, 1
40380748:	064482        	s8i	a8, a4, 6
4038074b:	080c      	movi.n	a8, 0
4038074d:	055482        	s16i	a8, a4, 10
40380750:	20a220        	or	a10, a2, a2
40380753:	059025        	call8	40386054 <vPortExitCritical>
40380756:	d0cc81        	l32r	a8, 40374a88 <_iram_text_start+0x684> (3fcbcffc <worker>)
40380759:	00a0b2        	movi	a11, 0
4038075c:	08a8      	l32i.n	a10, a8, 0
4038075e:	01cd      	mov.n	a12, a1
40380760:	01b9      	s32i.n	a11, a1, 0
40380762:	0898e5        	call8	403890f0 <vTaskGenericNotifyGiveFromISR>
40380765:	0128      	l32i.n	a2, a1, 0
40380767:	220b      	addi.n	a2, a2, -1
40380769:	40f220        	nsau	a2, a2
4038076c:	412520        	srli	a2, a2, 5
4038076f:	f01d      	retw.n
