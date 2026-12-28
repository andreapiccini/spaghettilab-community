
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-registry-interval-r57-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40377640 <__wrap_xTaskGetTickCount>:
40377640:	004136        	entry	a1, 32
40377643:	100ca5        	call8	4038770c <xTaskGetTickCount>
40377646:	f43761        	l32r	a6, 40374724 <_iram_text_start+0x320> (3fca90e8 <i2c_urgent_owner>)
40377649:	0a2d      	mov.n	a2, a10
4037764b:	0020c0        	memw
4037764e:	0678      	l32i.n	a7, a6, 0
40377650:	0020c0        	memw
40377653:	039716        	beqz	a7, 40377690 <__wrap_xTaskGetTickCount+0x50>
40377656:	0e8aa5        	call8	40385f00 <xPortInIsrContext>
40377659:	3afc      	bnez.n	a10, 40377690 <__wrap_xTaskGetTickCount+0x50>
4037765b:	10abe5        	call8	40388118 <xTaskGetCurrentTaskHandle>
4037765e:	2e9a77        	bne	a10, a7, 40377690 <__wrap_xTaskGetTickCount+0x50>
40377661:	ffe3e5        	call8	403774a0 <esp_timer_get_time>
40377664:	f43191        	l32r	a9, 40374728 <_iram_text_start+0x324> (3fca90e0 <i2c_urgent_until>)
40377667:	1988      	l32i.n	a8, a9, 4
40377669:	233b87        	bltu	a11, a8, 40377690 <__wrap_xTaskGetTickCount+0x50>
4037766c:	0498b7        	bne	a8, a11, 40377674 <__wrap_xTaskGetTickCount+0x34>
4037766f:	0988      	l32i.n	a8, a9, 0
40377671:	1b3a87        	bltu	a10, a8, 40377690 <__wrap_xTaskGetTickCount+0x50>
40377674:	0020c0        	memw
40377677:	0a0c      	movi.n	a10, 0
40377679:	0020c0        	memw
4037767c:	06a9      	s32i.n	a10, a6, 0
4037767e:	f42b91        	l32r	a9, 4037472c <_iram_text_start+0x328> (3fca90d8 <i2c_urgent_expiries>)
40377681:	f42bb1        	l32r	a11, 40374730 <_iram_text_start+0x32c> (3fca90dc <i2c_urgent_previous>)
40377684:	0988      	l32i.n	a8, a9, 0
40377686:	0bb8      	l32i.n	a11, a11, 0
40377688:	881b      	addi.n	a8, a8, 1
4037768a:	006982        	s32i	a8, a9, 0
4037768d:	10aca5        	call8	40388158 <vTaskPrioritySet>
40377690:	f01d      	retw.n
	...
