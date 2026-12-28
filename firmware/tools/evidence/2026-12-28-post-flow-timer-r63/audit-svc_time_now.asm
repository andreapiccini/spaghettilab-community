
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-r63-stall-partition-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.vectors:

Disassembly of section .iram0.text:

4038e90c <svc_time_now>:
4038e90c:	004136        	entry	a1, 32
4038e90f:	f1dda5        	call8	403806e8 <hal_time_us>
4038e912:	027d      	mov.n	a7, a2
4038e914:	03eac0        	rsr.ccount	a12
4038e917:	050282        	l8ui	a8, a2, 5
4038e91a:	f91c      	movi.n	a9, 31
4038e91c:	9b4f21        	l32r	a2, 40375658 <_iram_text_start+0x1254> (802 <UserFrameTotalSize+0x702>)
4038e91f:	133987        	bltu	a9, a8, 4038e936 <svc_time_now+0x2a>
4038e922:	981b      	addi.n	a9, a8, 1
4038e924:	054792        	s8i	a9, a7, 5
4038e927:	a08870        	addx4	a8, a8, a7
4038e92a:	38a9      	s32i.n	a10, a8, 12
4038e92c:	07bd      	mov.n	a11, a7
4038e92e:	9b8781        	l32r	a8, 4037574c <_iram_text_start+0x1348> (4200dfc0 <hal_native_timer_value>)
4038e931:	0008e0        	callx8	a8
4038e934:	020c      	movi.n	a2, 0
4038e936:	f01d      	retw.n

Disassembly of section .flash.text:
