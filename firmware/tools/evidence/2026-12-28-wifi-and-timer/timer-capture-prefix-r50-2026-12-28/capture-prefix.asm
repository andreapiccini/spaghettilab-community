4038eaac:	004136        	entry	a1, 32
4038eaaf:	9b2b81        	l32r	a8, 4037575c <_iram_text_start+0x1358> (3fcb3630 <job>)
4038eab2:	002892        	l32i	a9, a8, 0
4038eab5:	008916        	beqz	a9, 4038eac1 <meter_capture_round+0x15>
4038eab8:	9b2b81        	l32r	a8, 40375764 <_iram_text_start+0x1360> (42108044 <runCaptureJob>)
4038eabb:	0008e0        	callx8	a8
4038eabe:	000586        	j	4038ead8 <meter_capture_round+0x2c>
4038eac1:	780882        	l8ui	a8, a8, 120
4038eac4:	ff0856        	bnez	a8, 4038eab8 <meter_capture_round+0xc>
4038eac7:	0020c0        	memw
4038eaca:	9b2581        	l32r	a8, 40375760 <_iram_text_start+0x135c> (3fcb3620 <claimed>)
4038eacd:	0020c0        	memw
4038ead0:	0888      	l32i.n	a8, a8, 0
4038ead2:	0020c0        	memw
4038ead5:	fdf856        	bnez	a8, 4038eab8 <meter_capture_round+0xc>
4038ead8:	f01d      	retw.n
	...
