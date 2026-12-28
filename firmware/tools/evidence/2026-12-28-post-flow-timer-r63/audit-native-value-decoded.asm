
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-r63-stall-partition-2026-12-28/native-value-code.bin:     file format binary


Disassembly of section .data:

4200dfc0 <.data>:
4200dfc0:	36a100        	entry	a1, 80
4200dfc3:	81a1cb        	l32r	a8, 0x42000e48
4200dfc6:	c02000        	memw
4200dfc9:	7808      	l32i.n	a7, a8, 0
4200dfcb:	c02000        	memw
4200dfce:	81a1cb        	l32r	a8, 0x42000e54
4200dfd1:	806840        	rer	a8, a8
4200dfd4:	8901      	s32i.n	a8, a1, 0
4200dfd6:	81a0cb        	l32r	a8, 0x42000e58
4200dfd9:	506840        	rer	a5, a8
4200dfdc:	60ea03        	rsr.ccount	a6
4200dfdf:	626101        	s32i	a6, a1, 4
4200dfe2:	818fcb        	l32r	a8, 0x42000e20
4200dfe5:	e00800        	callx8	a8
4200dfe8:	81a2cb        	l32r	a8, 0x42000e70
4200dfeb:	c02000        	memw
4200dfee:	e808      	l32i.n	a14, a8, 0
4200dff0:	81a1cb        	l32r	a8, 0x42000e74
4200dff3:	c02000        	memw
4200dff6:	9808      	l32i.n	a9, a8, 0
4200dff8:	81a0cb        	l32r	a8, 0x42000e78
4200dffb:	c02000        	memw
4200dffe:	d808      	l32i.n	a13, a8, 0
4200e000:	8192cb        	l32r	a8, 0x42000e48
4200e003:	c02000        	memw
4200e006:	b808      	l32i.n	a11, a8, 0
4200e008:	c02000        	memw
4200e00b:	818ccb        	l32r	a8, 0x42000e3c
4200e00e:	c02000        	memw
4200e011:	8808      	l32i.n	a8, a8, 0
4200e013:	167819        	beqz	a8, 0x4200e1ae
4200e016:	c18bcb        	l32r	a12, 0x42000e44
4200e019:	880c      	l32i.n	a8, a12, 0
4200e01b:	cc98      	bnez.n	a8, 0x4200e028
4200e01d:	8188cb        	l32r	a8, 0x42000e40
4200e020:	390c      	s32i.n	a3, a12, 0
4200e022:	39e8      	s32i.n	a3, a8, 56
4200e024:	460500        	j	0x4200e03d
4200e027:	00          	.byte	00
4200e028:	379805        	bne	a8, a3, 0x4200e031
4200e02b:	8185cb        	l32r	a8, 0x42000e40
4200e02e:	c60200        	j	0x4200e03d
4200e031:	9183cb        	l32r	a9, 0x42000e40
4200e034:	88f9      	l32i.n	a8, a9, 60
4200e036:	1b88      	addi.n	a8, a8, 1
4200e038:	89f9      	s32i.n	a8, a9, 60
4200e03a:	065c00        	j	0x4200e1ae
4200e03d:	c183cb        	l32r	a12, 0x42000e4c
4200e040:	f80c      	l32i.n	a15, a12, 0
4200e042:	f7970a        	bne	a7, a15, 0x4200e050
4200e045:	9888      	l32i.n	a9, a8, 32
4200e047:	1b99      	addi.n	a9, a9, 1
4200e049:	9988      	s32i.n	a9, a8, 32
4200e04b:	c65700        	j	0x4200e1ae
4200e04e:	000090        	addx2	a0, a0, a0
4200e051:	55c098        	call4	0x41fa6c58
4200e054:	01b0b7        	l32r	a0, 0x41ffbf14
4200e057:	c0          	.byte	0xc0
4200e058:	e0e9c0        	sub	a14, a9, a14
4200e05b:	9188cb        	l32r	a9, 0x42000e7c
4200e05e:	790c      	s32i.n	a7, a12, 0
4200e060:	0c1f      	movi.n	a15, 1
4200e062:	20aac0        	sub	a10, a10, a2
4200e065:	d0c2c0        	sub	a12, a2, a13
4200e068:	7034c0        	sub	a3, a4, a7
4200e06b:	4066c0        	sub	a6, a6, a4
4200e06e:	b0fb83        	moveqz	a15, a11, a11
4200e071:	a7b902        	bgeu	a9, a10, 0x4200e077
4200e074:	064c00        	j	0x4200e1a8
4200e077:	1baa      	addi.n	a10, a10, 1
4200e079:	c09a11        	slli	a9, a10, 4
4200e07c:	a099c0        	sub	a9, a9, a10
4200e07f:	c09911        	slli	a9, a9, 4
4200e082:	906673        	maxu	a6, a6, a9
4200e085:	d6fc00        	bgez	a12, 0x4200e098
4200e088:	9848      	l32i.n	a9, a8, 16
4200e08a:	0c2a      	movi.n	a10, 2
4200e08c:	1b99      	addi.n	a9, a9, 1
4200e08e:	a0ff20        	or	a15, a15, a10
4200e091:	9948      	s32i.n	a9, a8, 16
4200e093:	460500        	j	0x4200e0ac
4200e096:	0000b1        	sra	a0, a0
4200e099:	7acb      	add.n	a12, a11, a7
4200e09b:	9178cb        	l32r	a9, 0x42000e7c
4200e09e:	30ab62        	saltu	a10, a11, a3
4200e0a1:	c09962        	saltu	a9, a9, a12
4200e0a4:	a09920        	or	a9, a9, a10
4200e0a7:	cc19      	bnez.n	a9, 0x4200e0ac
4200e0a9:	67bb04        	bgeu	a11, a6, 0x4200e0b1
4200e0ac:	0c49      	movi.n	a9, 4
4200e0ae:	90ff20        	or	a15, a15, a9
4200e0b1:	a22819        	l32i	a10, a8, 100
4200e0b4:	92a080        	movi	a9, 128
4200e0b7:	a901      	s32i.n	a10, a1, 0
4200e0b9:	a898      	l32i.n	a10, a8, 36
4200e0bb:	b828      	l32i.n	a11, a8, 8
4200e0bd:	9a93      	add.n	a9, a3, a9
4200e0bf:	aaac      	add.n	a10, a12, a10
4200e0c1:	6a99      	add.n	a9, a9, a6
4200e0c3:	a921      	s32i.n	a10, a1, 8
4200e0c5:	1bbb      	addi.n	a11, a11, 1
4200e0c7:	573907        	bltu	a9, a5, 0x4200e0d2
4200e0ca:	92a080        	movi	a9, 128
4200e0cd:	9aa5      	add.n	a10, a5, a9
4200e0cf:	e7ba15        	bgeu	a10, a14, 0x4200e0e8
4200e0d2:	9821      	l32i.n	a9, a1, 8
4200e0d4:	b928      	s32i.n	a11, a8, 8
4200e0d6:	9998      	s32i.n	a9, a8, 36
4200e0d8:	0c89      	movi.n	a9, 8
4200e0da:	90ff20        	or	a15, a15, a9
4200e0dd:	9801      	l32i.n	a9, a1, 0
4200e0df:	67b915        	bgeu	a9, a6, 0x4200e0f8
4200e0e2:	626819        	s32i	a6, a8, 100
4200e0e5:	c60300        	j	0x4200e0f8
4200e0e8:	9821      	l32i.n	a9, a1, 8
4200e0ea:	b928      	s32i.n	a11, a8, 8
4200e0ec:	9998      	s32i.n	a9, a8, 36
4200e0ee:	9801      	l32i.n	a9, a1, 0
4200e0f0:	67b902        	bgeu	a9, a6, 0x4200e0f6
4200e0f3:	626819        	s32i	a6, a8, 100
4200e0f6:	8c4f      	beqz.n	a15, 0x4200e0fe
4200e0f8:	9838      	l32i.n	a9, a8, 12
4200e0fa:	1b99      	addi.n	a9, a9, 1
4200e0fc:	9938      	s32i.n	a9, a8, 12
4200e0fe:	0ca9      	movi.n	a9, 10
4200e100:	c7b910        	bgeu	a9, a12, 0x4200e114
4200e103:	9858      	l32i.n	a9, a8, 20
4200e105:	1c4a      	movi.n	a10, 20
4200e107:	1b99      	addi.n	a9, a9, 1
4200e109:	9958      	s32i.n	a9, a8, 20
4200e10b:	c7ba05        	bgeu	a10, a12, 0x4200e114
4200e10e:	9868      	l32i.n	a9, a8, 24
4200e110:	1b99      	addi.n	a9, a9, 1
4200e112:	9968      	s32i.n	a9, a8, 24
4200e114:	9878      	l32i.n	a9, a8, 28
4200e116:	c7b977        	bgeu	a9, a12, 0x4200e191
4200e119:	c978      	s32i.n	a12, a8, 28
4200e11b:	861c00        	j	0x4200e191
4200e11e:	9901      	s32i.n	a9, a1, 0
4200e120:	a808      	l32i.n	a10, a8, 0
4200e122:	9d0c      	mov.n	a9, a12
4200e124:	c7ba5c        	bgeu	a10, a12, 0x4200e184
4200e127:	c818      	l32i.n	a12, a8, 4
4200e129:	9908      	s32i.n	a9, a8, 0
4200e12b:	9861      	l32i.n	a9, a1, 24
4200e12d:	2838      	l32i.n	a2, a8, 12
4200e12f:	c9b1      	s32i.n	a12, a1, 44
4200e131:	c828      	l32i.n	a12, a8, 8
4200e133:	9928      	s32i.n	a9, a8, 8
4200e135:	9851      	l32i.n	a9, a1, 20
4200e137:	3858      	l32i.n	a3, a8, 20
4200e139:	2981      	s32i.n	a2, a1, 32
4200e13b:	2848      	l32i.n	a2, a8, 16
4200e13d:	9948      	s32i.n	a9, a8, 16
4200e13f:	9821      	l32i.n	a9, a1, 8
4200e141:	e878      	l32i.n	a14, a8, 28
4200e143:	3991      	s32i.n	a3, a1, 36
4200e145:	3868      	l32i.n	a3, a8, 24
4200e147:	9968      	s32i.n	a9, a8, 24
4200e149:	9841      	l32i.n	a9, a1, 16
4200e14b:	7898      	l32i.n	a7, a8, 36
4200e14d:	e971      	s32i.n	a14, a1, 28
4200e14f:	e888      	l32i.n	a14, a8, 32
4200e151:	9988      	s32i.n	a9, a8, 32
4200e153:	9831      	l32i.n	a9, a1, 12
4200e155:	f8b8      	l32i.n	a15, a8, 44
4200e157:	79a1      	s32i.n	a7, a1, 40
4200e159:	d918      	s32i.n	a13, a8, 4
4200e15b:	78a8      	l32i.n	a7, a8, 40
4200e15d:	5958      	s32i.n	a5, a8, 20
4200e15f:	6978      	s32i.n	a6, a8, 28
4200e161:	4998      	s32i.n	a4, a8, 36
4200e163:	b938      	s32i.n	a11, a8, 12
4200e165:	99a8      	s32i.n	a9, a8, 40
4200e167:	b811      	l32i.n	a11, a1, 4
4200e169:	48a1      	l32i.n	a4, a1, 40
4200e16b:	b9b8      	s32i.n	a11, a8, 44
4200e16d:	6871      	l32i.n	a6, a1, 28
4200e16f:	5891      	l32i.n	a5, a1, 36
4200e171:	b881      	l32i.n	a11, a1, 32
4200e173:	d8b1      	l32i.n	a13, a1, 44
4200e175:	c961      	s32i.n	a12, a1, 24
4200e177:	7931      	s32i.n	a7, a1, 12
4200e179:	f911      	s32i.n	a15, a1, 4
4200e17b:	e941      	s32i.n	a14, a1, 16
4200e17d:	3921      	s32i.n	a3, a1, 8
4200e17f:	2951      	s32i.n	a2, a1, 20
4200e181:	a0ca20        	or	a12, a10, a10
4200e184:	9801      	l32i.n	a9, a1, 0
4200e186:	82c830        	addi	a8, a8, 48
4200e189:	0b99      	addi.n	a9, a9, -1
4200e18b:	56f9f8        	bnez	a9, 0x4200e11e
4200e18e:	060700        	j	0x4200e1ae
4200e191:	2c09      	movi.n	a9, 32
4200e193:	813ccb        	l32r	a8, 0x42000e84
4200e196:	bd07      	mov.n	a11, a7
4200e198:	e921      	s32i.n	a14, a1, 8
4200e19a:	7931      	s32i.n	a7, a1, 12
4200e19c:	3951      	s32i.n	a3, a1, 20
4200e19e:	2961      	s32i.n	a2, a1, 24
4200e1a0:	9901      	s32i.n	a9, a1, 0
4200e1a2:	f941      	s32i.n	a15, a1, 16
4200e1a4:	06deff        	j	0x4200e120
4200e1a7:	00          	.byte	00
4200e1a8:	d60cf0        	bgez	a12, 0x4200e0ac
4200e1ab:	46b6ff        	j	0x4200e088
4200e1ae:	1df0      	retw.n
