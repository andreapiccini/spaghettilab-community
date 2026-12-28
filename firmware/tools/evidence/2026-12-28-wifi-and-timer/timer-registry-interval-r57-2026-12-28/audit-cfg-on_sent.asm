
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380754 <on_sent>:
40380754:	006136        	entry	a1, 48
40380757:	d0cd21        	l32r	a2, 40374a8c <_iram_text_start+0x688> (3fca3460 <guard>)
4038075a:	fb7c      	movi.n	a11, -1
4038075c:	02ad      	mov.n	a10, a2
4038075e:	057c65        	call8	40385f24 <xPortEnterCriticalTimeout>
40380761:	0488      	l32i.n	a8, a4, 0
40380763:	093866        	bnei	a8, 3, 40380770 <on_sent+0x1c>
40380766:	180c      	movi.n	a8, 1
40380768:	064482        	s8i	a8, a4, 6
4038076b:	080c      	movi.n	a8, 0
4038076d:	055482        	s16i	a8, a4, 10
40380770:	20a220        	or	a10, a2, a2
40380773:	059025        	call8	40386074 <vPortExitCritical>
40380776:	d0c681        	l32r	a8, 40374a90 <_iram_text_start+0x68c> (3fcbcb84 <worker>)
40380779:	00a0b2        	movi	a11, 0
4038077c:	08a8      	l32i.n	a10, a8, 0
4038077e:	01cd      	mov.n	a12, a1
40380780:	01b9      	s32i.n	a11, a1, 0
40380782:	0898e5        	call8	40389110 <vTaskGenericNotifyGiveFromISR>
40380785:	0128      	l32i.n	a2, a1, 0
40380787:	220b      	addi.n	a2, a2, -1
40380789:	40f220        	nsau	a2, a2
4038078c:	412520        	srli	a2, a2, 5
4038078f:	f01d      	retw.n
