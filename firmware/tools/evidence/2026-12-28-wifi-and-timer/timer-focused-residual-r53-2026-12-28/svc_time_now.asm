
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .iram0.text:

4038e924 <svc_time_now>:
4038e924:	004136        	entry	a1, 32
4038e927:	207220        	or	a7, a2, a2
4038e92a:	03ea20        	rsr.ccount	a2
4038e92d:	f1dd25        	call8	40380700 <hal_time_us>
4038e930:	03eab0        	rsr.ccount	a11
4038e933:	9b8681        	l32r	a8, 4037574c <_iram_text_start+0x1348> (3fca99c0 <sbb_native_timer_state>)
4038e936:	1fa092        	movi	a9, 31
4038e939:	0020c0        	memw
4038e93c:	066822        	s32i	a2, a8, 24
4038e93f:	0020c0        	memw
4038e942:	78b9      	s32i.n	a11, a8, 28
4038e944:	0020c0        	memw
4038e947:	88a9      	s32i.n	a10, a8, 32
4038e949:	050782        	l8ui	a8, a7, 5
4038e94c:	9b4321        	l32r	a2, 40375658 <_iram_text_start+0x1254> (802 <UserFrameTotalSize+0x702>)
4038e94f:	0b3987        	bltu	a9, a8, 4038e95e <svc_time_now+0x3a>
4038e952:	981b      	addi.n	a9, a8, 1
4038e954:	054792        	s8i	a9, a7, 5
4038e957:	a08870        	addx4	a8, a8, a7
4038e95a:	38a9      	s32i.n	a10, a8, 12
4038e95c:	020c      	movi.n	a2, 0
4038e95e:	f01d      	retw.n
