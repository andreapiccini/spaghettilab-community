
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/v1-led-ota-cache-safe-2026-12-23/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40380570 <on_sent>:
40380570:	006136        	entry	a1, 48
40380573:	d13e21        	l32r	a2, 40374a6c <_iram_text_start+0x668> (3fca2b60 <guard>)
40380576:	fb7c      	movi.n	a11, -1
40380578:	02ad      	mov.n	a10, a2
4038057a:	0575a5        	call8	40385cd4 <xPortEnterCriticalTimeout>
4038057d:	0488      	l32i.n	a8, a4, 0
4038057f:	093866        	bnei	a8, 3, 4038058c <on_sent+0x1c>
40380582:	180c      	movi.n	a8, 1
40380584:	064482        	s8i	a8, a4, 6
40380587:	080c      	movi.n	a8, 0
40380589:	055482        	s16i	a8, a4, 10
4038058c:	20a220        	or	a10, a2, a2
4038058f:	058965        	call8	40385e24 <vPortExitCritical>
40380592:	d13781        	l32r	a8, 40374a70 <_iram_text_start+0x66c> (3fcbcf1c <worker>)
40380595:	00a0b2        	movi	a11, 0
40380598:	08a8      	l32i.n	a10, a8, 0
4038059a:	01cd      	mov.n	a12, a1
4038059c:	01b9      	s32i.n	a11, a1, 0
4038059e:	089265        	call8	40388ec4 <vTaskGenericNotifyGiveFromISR>
403805a1:	0128      	l32i.n	a2, a1, 0
403805a3:	220b      	addi.n	a2, a2, -1
403805a5:	40f220        	nsau	a2, a2
403805a8:	412520        	srli	a2, a2, 5
403805ab:	f01d      	retw.n
