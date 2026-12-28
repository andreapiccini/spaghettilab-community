
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4037763c <__wrap_xTaskGetTickCount>:
4037763c:	004136        	entry	a1, 32
4037763f:	100da5        	call8	40387718 <xTaskGetTickCount>
40377642:	f43861        	l32r	a6, 40374724 <_iram_text_start+0x320> (3fca90e8 <i2c_urgent_owner>)
40377645:	0a2d      	mov.n	a2, a10
40377647:	0020c0        	memw
4037764a:	0678      	l32i.n	a7, a6, 0
4037764c:	0020c0        	memw
4037764f:	039716        	beqz	a7, 4037768c <__wrap_xTaskGetTickCount+0x50>
40377652:	0e8ba5        	call8	40385f0c <xPortInIsrContext>
40377655:	3afc      	bnez.n	a10, 4037768c <__wrap_xTaskGetTickCount+0x50>
40377657:	10ace5        	call8	40388124 <xTaskGetCurrentTaskHandle>
4037765a:	2e9a77        	bne	a10, a7, 4037768c <__wrap_xTaskGetTickCount+0x50>
4037765d:	ffe3e5        	call8	4037749c <esp_timer_get_time>
40377660:	f43291        	l32r	a9, 40374728 <_iram_text_start+0x324> (3fca90e0 <i2c_urgent_until>)
40377663:	1988      	l32i.n	a8, a9, 4
40377665:	233b87        	bltu	a11, a8, 4037768c <__wrap_xTaskGetTickCount+0x50>
40377668:	0498b7        	bne	a8, a11, 40377670 <__wrap_xTaskGetTickCount+0x34>
4037766b:	0988      	l32i.n	a8, a9, 0
4037766d:	1b3a87        	bltu	a10, a8, 4037768c <__wrap_xTaskGetTickCount+0x50>
40377670:	0020c0        	memw
40377673:	0a0c      	movi.n	a10, 0
40377675:	0020c0        	memw
40377678:	06a9      	s32i.n	a10, a6, 0
4037767a:	f42c91        	l32r	a9, 4037472c <_iram_text_start+0x328> (3fca90d8 <i2c_urgent_expiries>)
4037767d:	f42cb1        	l32r	a11, 40374730 <_iram_text_start+0x32c> (3fca90dc <i2c_urgent_previous>)
40377680:	0988      	l32i.n	a8, a9, 0
40377682:	0bb8      	l32i.n	a11, a11, 0
40377684:	881b      	addi.n	a8, a8, 1
40377686:	006982        	s32i	a8, a9, 0
40377689:	10ada5        	call8	40388164 <vTaskPrioritySet>
4037768c:	f01d      	retw.n
	...
