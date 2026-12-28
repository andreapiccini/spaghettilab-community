
../timer-hardware-lag-r56-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403803a4 <alarm_callback>:
403803a4:	004136        	entry	a1, 32
403803a7:	002382        	l32i	a8, a3, 0
403803aa:	0223a2        	l32i	a10, a3, 8
403803ad:	d1a791        	l32r	a9, 40374a4c <_iram_text_start+0x648> (3fca95b0 <target>)
403803b0:	c088a0        	sub	a8, a8, a10
403803b3:	d1a5a1        	l32r	a10, 40374a48 <_iram_text_start+0x644> (3fca9a0c <sbb_native_irq_lag>)
403803b6:	002992        	l32i	a9, a9, 0
403803b9:	0020c0        	memw
403803bc:	0a89      	s32i.n	a8, a10, 0
403803be:	d1a481        	l32r	a8, 40374a50 <_iram_text_start+0x64c> (3fca9a08 <sbb_native_irq_due>)
403803c1:	120c      	movi.n	a2, 1
403803c3:	0020c0        	memw
403803c6:	0899      	s32i.n	a9, a8, 0
403803c8:	0020c0        	memw
403803cb:	d1a281        	l32r	a8, 40374a54 <_iram_text_start+0x650> (3fca95b8 <active>)
403803ce:	090c      	movi.n	a9, 0
403803d0:	0020c0        	memw
403803d3:	0899      	s32i.n	a9, a8, 0
403803d5:	0020c0        	memw
403803d8:	d1a081        	l32r	a8, 40374a58 <_iram_text_start+0x654> (3fca95bc <pending>)
403803db:	190c      	movi.n	a9, 1
403803dd:	0020c0        	memw
403803e0:	0899      	s32i.n	a9, a8, 0
403803e2:	f72b25        	call8	40377694 <hal_runtime_deadline_signal>
403803e5:	832aa0        	moveqz	a2, a10, a10
403803e8:	f01d      	retw.n
