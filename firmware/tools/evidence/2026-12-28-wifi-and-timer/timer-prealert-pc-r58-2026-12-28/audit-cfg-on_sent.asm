
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380760 <on_sent>:
40380760:	006136        	entry	a1, 48
40380763:	d0ca21        	l32r	a2, 40374a8c <_iram_text_start+0x688> (3fca3460 <guard>)
40380766:	fb7c      	movi.n	a11, -1
40380768:	02ad      	mov.n	a10, a2
4038076a:	057c65        	call8	40385f30 <xPortEnterCriticalTimeout>
4038076d:	0488      	l32i.n	a8, a4, 0
4038076f:	093866        	bnei	a8, 3, 4038077c <on_sent+0x1c>
40380772:	180c      	movi.n	a8, 1
40380774:	064482        	s8i	a8, a4, 6
40380777:	080c      	movi.n	a8, 0
40380779:	055482        	s16i	a8, a4, 10
4038077c:	20a220        	or	a10, a2, a2
4038077f:	059025        	call8	40386080 <vPortExitCritical>
40380782:	d0c381        	l32r	a8, 40374a90 <_iram_text_start+0x68c> (3fcbcb84 <worker>)
40380785:	00a0b2        	movi	a11, 0
40380788:	08a8      	l32i.n	a10, a8, 0
4038078a:	01cd      	mov.n	a12, a1
4038078c:	01b9      	s32i.n	a11, a1, 0
4038078e:	0898e5        	call8	4038911c <vTaskGenericNotifyGiveFromISR>
40380791:	0128      	l32i.n	a2, a1, 0
40380793:	220b      	addi.n	a2, a2, -1
40380795:	40f220        	nsau	a2, a2
40380798:	412520        	srli	a2, a2, 5
4038079b:	f01d      	retw.n
