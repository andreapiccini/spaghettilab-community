
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-return-recheck-r59-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40377638 <__wrap_xTaskGetTickCount>:
40377638:	004136        	entry	a1, 32
4037763b:	100aa5        	call8	403876e4 <xTaskGetTickCount>
4037763e:	f43961        	l32r	a6, 40374724 <_iram_text_start+0x320> (3fca8fe8 <i2c_urgent_owner>)
40377641:	0a2d      	mov.n	a2, a10
40377643:	0020c0        	memw
40377646:	0678      	l32i.n	a7, a6, 0
40377648:	0020c0        	memw
4037764b:	039716        	beqz	a7, 40377688 <__wrap_xTaskGetTickCount+0x50>
4037764e:	0e88a5        	call8	40385ed8 <xPortInIsrContext>
40377651:	3afc      	bnez.n	a10, 40377688 <__wrap_xTaskGetTickCount+0x50>
40377653:	10a9e5        	call8	403880f0 <xTaskGetCurrentTaskHandle>
40377656:	2e9a77        	bne	a10, a7, 40377688 <__wrap_xTaskGetTickCount+0x50>
40377659:	ffe3e5        	call8	40377498 <esp_timer_get_time>
4037765c:	f43391        	l32r	a9, 40374728 <_iram_text_start+0x324> (3fca8fe0 <i2c_urgent_until>)
4037765f:	1988      	l32i.n	a8, a9, 4
40377661:	233b87        	bltu	a11, a8, 40377688 <__wrap_xTaskGetTickCount+0x50>
40377664:	0498b7        	bne	a8, a11, 4037766c <__wrap_xTaskGetTickCount+0x34>
40377667:	0988      	l32i.n	a8, a9, 0
40377669:	1b3a87        	bltu	a10, a8, 40377688 <__wrap_xTaskGetTickCount+0x50>
4037766c:	0020c0        	memw
4037766f:	0a0c      	movi.n	a10, 0
40377671:	0020c0        	memw
40377674:	06a9      	s32i.n	a10, a6, 0
40377676:	f42d91        	l32r	a9, 4037472c <_iram_text_start+0x328> (3fca8fd8 <i2c_urgent_expiries>)
40377679:	f42db1        	l32r	a11, 40374730 <_iram_text_start+0x32c> (3fca8fdc <i2c_urgent_previous>)
4037767c:	0988      	l32i.n	a8, a9, 0
4037767e:	0bb8      	l32i.n	a11, a11, 0
40377680:	881b      	addi.n	a8, a8, 1
40377682:	006982        	s32i	a8, a9, 0
40377685:	10aaa5        	call8	40388130 <vTaskPrioritySet>
40377688:	f01d      	retw.n
	...
