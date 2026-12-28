
../timer-prealert-pc-r58-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

403803a0 <alarm_callback>:
403803a0:	004136        	entry	a1, 32
403803a3:	d0c581        	l32r	a8, 403746b8 <_iram_text_start+0x2b4> (3fca8dd0 <port_interruptNesting>)
403803a6:	00a092        	movi	a9, 0
403803a9:	012882        	l32i	a8, a8, 4
403803ac:	0f1866        	bnei	a8, 1, 403803bf <alarm_callback+0x1f>
403803af:	d1a681        	l32r	a8, 40374a48 <_iram_text_start+0x644> (3fca8db0 <pxCurrentTCBs>)
403803b2:	0020c0        	memw
403803b5:	012882        	l32i	a8, a8, 4
403803b8:	0888      	l32i.n	a8, a8, 0
403803ba:	0020c0        	memw
403803bd:	1898      	l32i.n	a9, a8, 4
403803bf:	d1a381        	l32r	a8, 40374a4c <_iram_text_start+0x648> (3fca9c08 <sbb_native_irq>)
403803c2:	120c      	movi.n	a2, 1
403803c4:	0020c0        	memw
403803c7:	0899      	s32i.n	a9, a8, 0
403803c9:	d1a191        	l32r	a9, 40374a50 <_iram_text_start+0x64c> (3fca95b0 <target>)
403803cc:	0998      	l32i.n	a9, a9, 0
403803ce:	0020c0        	memw
403803d1:	1899      	s32i.n	a9, a8, 4
403803d3:	0020c0        	memw
403803d6:	d19f81        	l32r	a8, 40374a54 <_iram_text_start+0x650> (3fca95b8 <active>)
403803d9:	090c      	movi.n	a9, 0
403803db:	0020c0        	memw
403803de:	0899      	s32i.n	a9, a8, 0
403803e0:	0020c0        	memw
403803e3:	d19d81        	l32r	a8, 40374a58 <_iram_text_start+0x654> (3fca95bc <pending>)
403803e6:	190c      	movi.n	a9, 1
403803e8:	0020c0        	memw
403803eb:	0899      	s32i.n	a9, a8, 0
403803ed:	f72a25        	call8	40377690 <hal_runtime_deadline_signal>
403803f0:	832aa0        	moveqz	a2, a10, a10
403803f3:	f01d      	retw.n
