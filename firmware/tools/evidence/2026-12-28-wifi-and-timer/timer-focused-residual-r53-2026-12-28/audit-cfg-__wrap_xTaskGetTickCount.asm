
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

40377644 <__wrap_xTaskGetTickCount>:
40377644:	004136        	entry	a1, 32
40377647:	100ea5        	call8	40387730 <xTaskGetTickCount>
4037764a:	f43661        	l32r	a6, 40374724 <_iram_text_start+0x320> (3fca90e8 <i2c_urgent_owner>)
4037764d:	0a2d      	mov.n	a2, a10
4037764f:	0020c0        	memw
40377652:	0678      	l32i.n	a7, a6, 0
40377654:	0020c0        	memw
40377657:	039716        	beqz	a7, 40377694 <__wrap_xTaskGetTickCount+0x50>
4037765a:	0e8ca5        	call8	40385f24 <xPortInIsrContext>
4037765d:	3afc      	bnez.n	a10, 40377694 <__wrap_xTaskGetTickCount+0x50>
4037765f:	10ade5        	call8	4038813c <xTaskGetCurrentTaskHandle>
40377662:	2e9a77        	bne	a10, a7, 40377694 <__wrap_xTaskGetTickCount+0x50>
40377665:	ffe3e5        	call8	403774a4 <esp_timer_get_time>
40377668:	f43091        	l32r	a9, 40374728 <_iram_text_start+0x324> (3fca90e0 <i2c_urgent_until>)
4037766b:	1988      	l32i.n	a8, a9, 4
4037766d:	233b87        	bltu	a11, a8, 40377694 <__wrap_xTaskGetTickCount+0x50>
40377670:	0498b7        	bne	a8, a11, 40377678 <__wrap_xTaskGetTickCount+0x34>
40377673:	0988      	l32i.n	a8, a9, 0
40377675:	1b3a87        	bltu	a10, a8, 40377694 <__wrap_xTaskGetTickCount+0x50>
40377678:	0020c0        	memw
4037767b:	0a0c      	movi.n	a10, 0
4037767d:	0020c0        	memw
40377680:	06a9      	s32i.n	a10, a6, 0
40377682:	f42a91        	l32r	a9, 4037472c <_iram_text_start+0x328> (3fca90d8 <i2c_urgent_expiries>)
40377685:	f42ab1        	l32r	a11, 40374730 <_iram_text_start+0x32c> (3fca90dc <i2c_urgent_previous>)
40377688:	0988      	l32i.n	a8, a9, 0
4037768a:	0bb8      	l32i.n	a11, a11, 0
4037768c:	881b      	addi.n	a8, a8, 1
4037768e:	006982        	s32i	a8, a9, 0
40377691:	10aea5        	call8	4038817c <vTaskPrioritySet>
40377694:	f01d      	retw.n
	...
