
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038072c <on_sent>:
4038072c:	006136        	entry	a1, 48
4038072f:	d0d521        	l32r	a2, 40374a84 <_iram_text_start+0x680> (3fca3360 <guard>)
40380732:	fb7c      	movi.n	a11, -1
40380734:	02ad      	mov.n	a10, a2
40380736:	057c65        	call8	40385efc <xPortEnterCriticalTimeout>
40380739:	0488      	l32i.n	a8, a4, 0
4038073b:	093866        	bnei	a8, 3, 40380748 <on_sent+0x1c>
4038073e:	180c      	movi.n	a8, 1
40380740:	064482        	s8i	a8, a4, 6
40380743:	080c      	movi.n	a8, 0
40380745:	055482        	s16i	a8, a4, 10
40380748:	20a220        	or	a10, a2, a2
4038074b:	059025        	call8	4038604c <vPortExitCritical>
4038074e:	d0ce81        	l32r	a8, 40374a88 <_iram_text_start+0x684> (3fcbc41c <worker>)
40380751:	00a0b2        	movi	a11, 0
40380754:	08a8      	l32i.n	a10, a8, 0
40380756:	01cd      	mov.n	a12, a1
40380758:	01b9      	s32i.n	a11, a1, 0
4038075a:	0898e5        	call8	403890e8 <vTaskGenericNotifyGiveFromISR>
4038075d:	0128      	l32i.n	a2, a1, 0
4038075f:	220b      	addi.n	a2, a2, -1
40380761:	40f220        	nsau	a2, a2
40380764:	412520        	srli	a2, a2, 5
40380767:	f01d      	retw.n
