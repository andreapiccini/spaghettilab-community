
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-r63-stall-partition-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.vectors:

Disassembly of section .iram0.text:

403803ac <alarm_callback>:
403803ac:	004136        	entry	a1, 32
403803af:	d1a781        	l32r	a8, 40374a4c <_iram_text_start+0x648> (3fca95b0 <target>)
403803b2:	d1a591        	l32r	a9, 40374a48 <_iram_text_start+0x644> (3fca9c50 <sbb_native_irq>)
403803b5:	08a8      	l32i.n	a10, a8, 0
403803b7:	d1a681        	l32r	a8, 40374a50 <_iram_text_start+0x64c> (101080 <_rtc_slow_length+0x100060>)
403803ba:	4068b0        	rer	a11, a8
403803bd:	884b      	addi.n	a8, a8, 4
403803bf:	4068c0        	rer	a12, a8
403803c2:	03ead0        	rsr.ccount	a13
403803c5:	09b9      	s32i.n	a11, a9, 0
403803c7:	19c9      	s32i.n	a12, a9, 4
403803c9:	29a9      	s32i.n	a10, a9, 8
403803cb:	0020c0        	memw
403803ce:	39d9      	s32i.n	a13, a9, 12
403803d0:	0020c0        	memw
403803d3:	d1a081        	l32r	a8, 40374a54 <_iram_text_start+0x650> (3fca95b8 <active>)
403803d6:	00a092        	movi	a9, 0
403803d9:	0020c0        	memw
403803dc:	006892        	s32i	a9, a8, 0
403803df:	0020c0        	memw
403803e2:	d19d81        	l32r	a8, 40374a58 <_iram_text_start+0x654> (3fca95bc <pending>)
403803e5:	01a092        	movi	a9, 1
403803e8:	0020c0        	memw
403803eb:	0899      	s32i.n	a9, a8, 0
403803ed:	f72ae5        	call8	4037769c <hal_runtime_deadline_signal>
403803f0:	120c      	movi.n	a2, 1
403803f2:	832aa0        	moveqz	a2, a10, a10
403803f5:	f01d      	retw.n

Disassembly of section .flash.text:
