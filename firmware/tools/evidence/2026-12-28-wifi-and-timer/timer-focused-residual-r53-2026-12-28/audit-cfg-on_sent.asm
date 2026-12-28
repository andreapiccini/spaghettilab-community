
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380778 <on_sent>:
40380778:	006136        	entry	a1, 48
4038077b:	d0c421        	l32r	a2, 40374a8c <_iram_text_start+0x688> (3fca3460 <guard>)
4038077e:	fb7c      	movi.n	a11, -1
40380780:	02ad      	mov.n	a10, a2
40380782:	057c65        	call8	40385f48 <xPortEnterCriticalTimeout>
40380785:	0488      	l32i.n	a8, a4, 0
40380787:	093866        	bnei	a8, 3, 40380794 <on_sent+0x1c>
4038078a:	180c      	movi.n	a8, 1
4038078c:	064482        	s8i	a8, a4, 6
4038078f:	080c      	movi.n	a8, 0
40380791:	055482        	s16i	a8, a4, 10
40380794:	20a220        	or	a10, a2, a2
40380797:	059025        	call8	40386098 <vPortExitCritical>
4038079a:	d0bd81        	l32r	a8, 40374a90 <_iram_text_start+0x68c> (3fcbce14 <worker>)
4038079d:	00a0b2        	movi	a11, 0
403807a0:	08a8      	l32i.n	a10, a8, 0
403807a2:	01cd      	mov.n	a12, a1
403807a4:	01b9      	s32i.n	a11, a1, 0
403807a6:	0898e5        	call8	40389134 <vTaskGenericNotifyGiveFromISR>
403807a9:	0128      	l32i.n	a2, a1, 0
403807ab:	220b      	addi.n	a2, a2, -1
403807ad:	40f220        	nsau	a2, a2
403807b0:	412520        	srli	a2, a2, 5
403807b3:	f01d      	retw.n
