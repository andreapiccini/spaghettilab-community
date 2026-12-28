
/Users/andreapiccini/.codex/.chatgpt-projects/g-p-69ecc56b01448191ad75ea03ebb19144/work/timer-focused-residual-r53-2026-12-28/sdk-board/backbone.elf:     file format elf32-xtensa-le


Disassembly of section .flash.text:

420f8c10 <hal_native_timer_sample>:
420f8c10:	012136        	entry	a1, 144
420f8c13:	36dc81        	l32r	a8, 420c6784 <pp_timer_process+0xa10> (3fca99c0 <sbb_native_timer_state>)
420f8c16:	126152        	s32i	a5, a1, 72
420f8c19:	0020c0        	memw
420f8c1c:	0898      	l32i.n	a9, a8, 0
420f8c1e:	03dd      	mov.n	a13, a3
420f8c20:	339916        	beqz	a9, 420f8f5d <hal_native_timer_sample+0x34d>
420f8c23:	0020c0        	memw
420f8c26:	1898      	l32i.n	a9, a8, 4
420f8c28:	029927        	bne	a9, a2, 420f8c2e <hal_native_timer_sample+0x1e>
420f8c2b:	00cb86        	j	420f8f5d <hal_native_timer_sample+0x34d>
420f8c2e:	01ad      	mov.n	a10, a1
420f8c30:	0b0c      	movi.n	a11, 0
420f8c32:	10a092        	movi	a9, 16
420f8c35:	038976        	loop	a9, 420f8c3c <hal_native_timer_sample+0x2c>
420f8c38:	0ab9      	s32i.n	a11, a10, 0
420f8c3a:	aa4b      	addi.n	a10, a10, 4
420f8c3c:	0020c0        	memw
420f8c3f:	6898      	l32i.n	a9, a8, 24
420f8c41:	0020c0        	memw
420f8c44:	7858      	l32i.n	a5, a8, 28
420f8c46:	0020c0        	memw
420f8c49:	88a8      	l32i.n	a10, a8, 32
420f8c4b:	136192        	s32i	a9, a1, 76
420f8c4e:	1961a2        	s32i	a10, a1, 100
420f8c51:	36ce71        	l32r	a7, 420c678c <pp_timer_process+0xa18> (3fca9158 <nativeReport>)
420f8c54:	c09590        	sub	a9, a5, a9
420f8c57:	160c      	movi.n	a6, 1
420f8c59:	079ad7        	bne	a10, a13, 420f8c64 <hal_native_timer_sample+0x54>
420f8c5c:	a7a8      	l32i.n	a10, a7, 40
420f8c5e:	060c      	movi.n	a6, 0
420f8c60:	aa1b      	addi.n	a10, a10, 1
420f8c62:	a7a9      	s32i.n	a10, a7, 40
420f8c64:	e0a1a2        	movi	a10, 0x1e0
420f8c67:	0aba97        	bgeu	a10, a9, 420f8c75 <hal_native_timer_sample+0x65>
420f8c6a:	d7a8      	l32i.n	a10, a7, 52
420f8c6c:	2b0c      	movi.n	a11, 2
420f8c6e:	aa1b      	addi.n	a10, a10, 1
420f8c70:	2066b0        	or	a6, a6, a11
420f8c73:	d7a9      	s32i.n	a10, a7, 52
420f8c75:	e7a8      	l32i.n	a10, a7, 56
420f8c77:	01ba97        	bgeu	a10, a9, 420f8c7c <hal_native_timer_sample+0x6c>
420f8c7a:	e799      	s32i.n	a9, a7, 56
420f8c7c:	27a8      	l32i.n	a10, a7, 8
420f8c7e:	aa1b      	addi.n	a10, a10, 1
420f8c80:	0c1a27        	beq	a10, a2, 420f8c90 <hal_native_timer_sample+0x80>
420f8c83:	37b8      	l32i.n	a11, a7, 12
420f8c85:	01cbb2        	addi	a11, a11, 1
420f8c88:	37b9      	s32i.n	a11, a7, 12
420f8c8a:	04a0b2        	movi	a11, 4
420f8c8d:	2066b0        	or	a6, a6, a11
420f8c90:	0020c0        	memw
420f8c93:	1829      	s32i.n	a2, a8, 4
420f8c95:	27a9      	s32i.n	a10, a7, 8
420f8c97:	021a66        	bnei	a10, 1, 420f8c9d <hal_native_timer_sample+0x8d>
420f8c9a:	1867d2        	s32i	a13, a7, 96
420f8c9d:	0084d6        	bgez	a4, 420f8ca9 <hal_native_timer_sample+0x99>
420f8ca0:	5788      	l32i.n	a8, a7, 20
420f8ca2:	881b      	addi.n	a8, a8, 1
420f8ca4:	5789      	s32i.n	a8, a7, 20
420f8ca6:	00acc6        	j	420f8f5d <hal_native_timer_sample+0x34d>
420f8ca9:	36ba81        	l32r	a8, 420c6794 <pp_timer_process+0xa20> (3fca90f4 <tickCursor>)
420f8cac:	1321c2        	l32i	a12, a1, 76
420f8caf:	11a4c0        	slli	a10, a4, 4
420f8cb2:	0020c0        	memw
420f8cb5:	08b8      	l32i.n	a11, a8, 0
420f8cb7:	c0aa40        	sub	a10, a10, a4
420f8cba:	419190        	srli	a9, a9, 1
420f8cbd:	99ca      	add.n	a9, a9, a12
420f8cbf:	8f0c      	movi.n	a15, 8
420f8cc1:	11aac0        	slli	a10, a10, 4
420f8cc4:	638bf0        	minu	a8, a11, a15
420f8cc7:	c0cd40        	sub	a12, a13, a4
420f8cca:	c099a0        	sub	a9, a9, a10
420f8ccd:	c08b80        	sub	a8, a11, a8
420f8cd0:	1761c2        	s32i	a12, a1, 92
420f8cd3:	186192        	s32i	a9, a1, 96
420f8cd6:	561b87        	beq	a11, a8, 420f8d30 <hal_native_timer_sample+0x120>
420f8cd9:	030c      	movi.n	a3, 0
420f8cdb:	36afe1        	l32r	a14, 420c6798 <pp_timer_process+0xa24> (3fca90f8 <tickRing>)
420f8cde:	032d      	mov.n	a2, a3
420f8ce0:	106132        	s32i	a3, a1, 64
420f8ce3:	116132        	s32i	a3, a1, 68
420f8ce6:	c09b80        	sub	a9, a11, a8
420f8ce9:	1461b2        	s32i	a11, a1, 80
420f8cec:	1561d2        	s32i	a13, a1, 84
420f8cef:	166142        	s32i	a4, a1, 88
420f8cf2:	368976        	loop	a9, 420f8d2c <hal_native_timer_sample+0x11c>
420f8cf5:	24c080        	extui	a12, a8, 0, 3
420f8cf8:	90ccc0        	addx2	a12, a12, a12
420f8cfb:	a0cce0        	addx4	a12, a12, a14
420f8cfe:	0020c0        	memw
420f8d01:	0cd8      	l32i.n	a13, a12, 0
420f8d03:	0020c0        	memw
420f8d06:	1cb8      	l32i.n	a11, a12, 4
420f8d08:	0020c0        	memw
420f8d0b:	2cc8      	l32i.n	a12, a12, 8
420f8d0d:	881b      	addi.n	a8, a8, 1
420f8d0f:	c045b0        	sub	a4, a5, a11
420f8d12:	0618c7        	beq	a8, a12, 420f8d1c <hal_native_timer_sample+0x10c>
420f8d15:	2066f0        	or	a6, a6, a15
420f8d18:	000386        	j	420f8d2a <hal_native_timer_sample+0x11a>
420f8d1b:	a49600        	extui	a9, a0, 6, 11
420f8d1e:	3bd000        	ueq.s	b13, f0, f0
420f8d21:	082dc0        	lsx	f2, a13, a12
420f8d24:	1061b2        	s32i	a11, a1, 64
420f8d27:	1161d2        	s32i	a13, a1, 68
420f8d2a:	f03d      	nop.n
420f8d2c:	000846        	j	420f8d51 <hal_native_timer_sample+0x141>
420f8d2f:	00          	.byte	00
420f8d30:	369981        	l32r	a8, 420c6794 <pp_timer_process+0xa20> (3fca90f4 <tickCursor>)
420f8d33:	0020c0        	memw
420f8d36:	0888      	l32i.n	a8, a8, 0
420f8d38:	3c1b87        	beq	a11, a8, 420f8d78 <hal_native_timer_sample+0x168>
420f8d3b:	152782        	l32i	a8, a7, 84
420f8d3e:	030c      	movi.n	a3, 0
420f8d40:	881b      	addi.n	a8, a8, 1
420f8d42:	2066f0        	or	a6, a6, a15
420f8d45:	156782        	s32i	a8, a7, 84
420f8d48:	106132        	s32i	a3, a1, 64
420f8d4b:	116132        	s32i	a3, a1, 68
420f8d4e:	000b86        	j	420f8d80 <hal_native_timer_sample+0x170>
420f8d51:	1421b2        	l32i	a11, a1, 80
420f8d54:	1521d2        	l32i	a13, a1, 84
420f8d57:	162142        	l32i	a4, a1, 88
420f8d5a:	368e81        	l32r	a8, 420c6794 <pp_timer_process+0xa20> (3fca90f4 <tickCursor>)
420f8d5d:	0020c0        	memw
420f8d60:	0888      	l32i.n	a8, a8, 0
420f8d62:	0c18b7        	beq	a8, a11, 420f8d72 <hal_native_timer_sample+0x162>
420f8d65:	152782        	l32i	a8, a7, 84
420f8d68:	890c      	movi.n	a9, 8
420f8d6a:	881b      	addi.n	a8, a8, 1
420f8d6c:	206690        	or	a6, a6, a9
420f8d6f:	156782        	s32i	a8, a7, 84
420f8d72:	92dc      	bnez.n	a2, 420f8d8f <hal_native_timer_sample+0x17f>
420f8d74:	000206        	j	420f8d80 <hal_native_timer_sample+0x170>
420f8d77:	030c00        	rsr.scompare1	a0
420f8d7a:	106132        	s32i	a3, a1, 64
420f8d7d:	116132        	s32i	a3, a1, 68
420f8d80:	020c      	movi.n	a2, 0
420f8d82:	081c      	movi.n	a8, 16
420f8d84:	206680        	or	a6, a6, a8
420f8d87:	02fd      	mov.n	a15, a2
420f8d89:	146122        	s32i	a2, a1, 80
420f8d8c:	0016c6        	j	420f8deb <hal_native_timer_sample+0x1db>
420f8d8f:	1021b2        	l32i	a11, a1, 64
420f8d92:	368291        	l32r	a9, 420c679c <pp_timer_process+0xa28> (2580 <_rtc_slow_length+0x1560>)
420f8d95:	c085b0        	sub	a8, a5, a11
420f8d98:	629980        	saltu	a9, a9, a8
420f8d9b:	c08a50        	sub	a8, a10, a5
420f8d9e:	f90b      	addi.n	a15, a9, -1
420f8da0:	88ba      	add.n	a8, a8, a11
420f8da2:	60f0f0        	neg	a15, a15
420f8da5:	1018a6        	blti	a8, 1, 420f8db9 <hal_native_timer_sample+0x1a9>
420f8da8:	112192        	l32i	a9, a1, 68
420f8dab:	132182        	l32i	a8, a1, 76
420f8dae:	c08890        	sub	a8, a8, a9
420f8db1:	290c      	movi.n	a9, 2
420f8db3:	146192        	s32i	a9, a1, 80
420f8db6:	0268d6        	bgez	a8, 420f8de0 <hal_native_timer_sample+0x1d0>
420f8db9:	132192        	l32i	a9, a1, 76
420f8dbc:	f0a082        	movi	a8, 240
420f8dbf:	8a8a      	add.n	a8, a10, a8
420f8dc1:	c08890        	sub	a8, a8, a9
420f8dc4:	102192        	l32i	a9, a1, 64
420f8dc7:	889a      	add.n	a8, a8, a9
420f8dc9:	090c      	movi.n	a9, 0
420f8dcb:	146192        	s32i	a9, a1, 80
420f8dce:	0e18a6        	blti	a8, 1, 420f8de0 <hal_native_timer_sample+0x1d0>
420f8dd1:	112182        	l32i	a8, a1, 68
420f8dd4:	c08580        	sub	a8, a5, a8
420f8dd7:	318f80        	srai	a8, a8, 31
420f8dda:	01c882        	addi	a8, a8, 1
420f8ddd:	146182        	s32i	a8, a1, 80
420f8de0:	132782        	l32i	a8, a7, 76
420f8de3:	02b837        	bgeu	a8, a3, 420f8de9 <hal_native_timer_sample+0x1d9>
420f8de6:	136732        	s32i	a3, a7, 76
420f8de9:	c68c      	beqz.n	a6, 420f8df9 <hal_native_timer_sample+0x1e9>
420f8deb:	4788      	l32i.n	a8, a7, 16
420f8ded:	a90c      	movi.n	a9, 10
420f8def:	881b      	addi.n	a8, a8, 1
420f8df1:	4789      	s32i.n	a8, a7, 16
420f8df3:	672947        	blt	a9, a4, 420f8e5e <hal_native_timer_sample+0x24e>
420f8df6:	003f06        	j	420f8ef6 <hal_native_timer_sample+0x2e6>
420f8df9:	142182        	l32i	a8, a1, 80
420f8dfc:	b798      	l32i.n	a9, a7, 44
420f8dfe:	f7b8      	l32i.n	a11, a7, 60
420f8e00:	fec8a2        	addi	a10, a8, -2
420f8e03:	180c      	movi.n	a8, 1
420f8e05:	9386a0        	movnez	a8, a6, a10
420f8e08:	998a      	add.n	a9, a9, a8
420f8e0a:	bbfa      	add.n	a11, a11, a15
420f8e0c:	b799      	s32i.n	a9, a7, 44
420f8e0e:	f7b9      	s32i.n	a11, a7, 60
420f8e10:	a90c      	movi.n	a9, 10
420f8e12:	022947        	blt	a9, a4, 420f8e18 <hal_native_timer_sample+0x208>
420f8e15:	003746        	j	420f8ef6 <hal_native_timer_sample+0x2e6>
420f8e18:	c7a8      	l32i.n	a10, a7, 48
420f8e1a:	102792        	l32i	a9, a7, 64
420f8e1d:	aa8a      	add.n	a10, a10, a8
420f8e1f:	99fa      	add.n	a9, a9, a15
420f8e21:	106792        	s32i	a9, a7, 64
420f8e24:	c7a9      	s32i.n	a10, a7, 48
420f8e26:	491c      	movi.n	a9, 20
420f8e28:	102947        	blt	a9, a4, 420f8e3c <hal_native_timer_sample+0x22c>
420f8e2b:	6798      	l32i.n	a9, a7, 24
420f8e2d:	192782        	l32i	a8, a7, 100
420f8e30:	991b      	addi.n	a9, a9, 1
420f8e32:	6799      	s32i.n	a9, a7, 24
420f8e34:	f90c      	movi.n	a9, 15
420f8e36:	33b987        	bgeu	a9, a8, 420f8e6d <hal_native_timer_sample+0x25d>
420f8e39:	002e46        	j	420f8ef6 <hal_native_timer_sample+0x2e6>
420f8e3c:	1127b2        	l32i	a11, a7, 68
420f8e3f:	1227a2        	l32i	a10, a7, 72
420f8e42:	6798      	l32i.n	a9, a7, 24
420f8e44:	bb8a      	add.n	a11, a11, a8
420f8e46:	991b      	addi.n	a9, a9, 1
420f8e48:	aafa      	add.n	a10, a10, a15
420f8e4a:	192782        	l32i	a8, a7, 100
420f8e4d:	6799      	s32i.n	a9, a7, 24
420f8e4f:	1167b2        	s32i	a11, a7, 68
420f8e52:	1267a2        	s32i	a10, a7, 72
420f8e55:	f90c      	movi.n	a9, 15
420f8e57:	12b987        	bgeu	a9, a8, 420f8e6d <hal_native_timer_sample+0x25d>
420f8e5a:	001b46        	j	420f8ecb <hal_native_timer_sample+0x2bb>
420f8e5d:	679800        	ee.stf.64.xp	f9, f6, a0, a8
420f8e60:	192782        	l32i	a8, a7, 100
420f8e63:	991b      	addi.n	a9, a9, 1
420f8e65:	6799      	s32i.n	a9, a7, 24
420f8e67:	0fa092        	movi	a9, 15
420f8e6a:	583987        	bltu	a9, a8, 420f8ec6 <hal_native_timer_sample+0x2b6>
420f8e6d:	11a8a0        	slli	a10, a8, 6
420f8e70:	881b      	addi.n	a8, a8, 1
420f8e72:	196782        	s32i	a8, a7, 100
420f8e75:	172182        	l32i	a8, a1, 92
420f8e78:	a7aa      	add.n	a10, a7, a10
420f8e7a:	1189      	s32i.n	a8, a1, 4
420f8e7c:	132182        	l32i	a8, a1, 76
420f8e7f:	0c4c      	movi.n	a12, 64
420f8e81:	3189      	s32i.n	a8, a1, 12
420f8e83:	192182        	l32i	a8, a1, 100
420f8e86:	01bd      	mov.n	a11, a1
420f8e88:	5189      	s32i.n	a8, a1, 20
420f8e8a:	122182        	l32i	a8, a1, 72
420f8e8d:	68caa2        	addi	a10, a10, 104
420f8e90:	6189      	s32i.n	a8, a1, 24
420f8e92:	112182        	l32i	a8, a1, 68
420f8e95:	21d9      	s32i.n	a13, a1, 8
420f8e97:	8189      	s32i.n	a8, a1, 32
420f8e99:	102182        	l32i	a8, a1, 64
420f8e9c:	1661d2        	s32i	a13, a1, 88
420f8e9f:	9189      	s32i.n	a8, a1, 36
420f8ea1:	182182        	l32i	a8, a1, 96
420f8ea4:	e1f9      	s32i.n	a15, a1, 56
420f8ea6:	c189      	s32i.n	a8, a1, 48
420f8ea8:	142182        	l32i	a8, a1, 80
420f8eab:	1561f2        	s32i	a15, a1, 84
420f8eae:	0149      	s32i.n	a4, a1, 0
420f8eb0:	4159      	s32i.n	a5, a1, 16
420f8eb2:	7169      	s32i.n	a6, a1, 28
420f8eb4:	a129      	s32i.n	a2, a1, 40
420f8eb6:	b139      	s32i.n	a3, a1, 44
420f8eb8:	d189      	s32i.n	a8, a1, 52
420f8eba:	360d81        	l32r	a8, 420c66f0 <pp_timer_process+0x97c> (400011f4 <memcpy>)
420f8ebd:	0008e0        	callx8	a8
420f8ec0:	1621d2        	l32i	a13, a1, 88
420f8ec3:	1521f2        	l32i	a15, a1, 84
420f8ec6:	481c      	movi.n	a8, 20
420f8ec8:	2aa847        	bge	a8, a4, 420f8ef6 <hal_native_timer_sample+0x2e6>
420f8ecb:	142782        	l32i	a8, a7, 80
420f8ece:	892c      	movi.n	a9, 40
420f8ed0:	881b      	addi.n	a8, a8, 1
420f8ed2:	146782        	s32i	a8, a7, 80
420f8ed5:	1da947        	bge	a9, a4, 420f8ef6 <hal_native_timer_sample+0x2e6>
420f8ed8:	7788      	l32i.n	a8, a7, 28
420f8eda:	095c      	movi.n	a9, 80
420f8edc:	881b      	addi.n	a8, a8, 1
420f8ede:	7789      	s32i.n	a8, a7, 28
420f8ee0:	12a947        	bge	a9, a4, 420f8ef6 <hal_native_timer_sample+0x2e6>
420f8ee3:	8788      	l32i.n	a8, a7, 32
420f8ee5:	64a092        	movi	a9, 100
420f8ee8:	881b      	addi.n	a8, a8, 1
420f8eea:	8789      	s32i.n	a8, a7, 32
420f8eec:	06a947        	bge	a9, a4, 420f8ef6 <hal_native_timer_sample+0x2e6>
420f8eef:	9788      	l32i.n	a8, a7, 36
420f8ef1:	881b      	addi.n	a8, a8, 1
420f8ef3:	096782        	s32i	a8, a7, 36
420f8ef6:	0a1c      	movi.n	a10, 16
420f8ef8:	362a91        	l32r	a9, 420c67a0 <pp_timer_process+0xa2c> (3fca95c0 <nativeReport+0x468>)
420f8efb:	0aed      	mov.n	a14, a10
420f8efd:	fc7c      	movi.n	a12, -1
420f8eff:	0a8d      	mov.n	a8, a10
420f8f01:	0d8876        	loop	a8, 420f8f12 <hal_native_timer_sample+0x302>
420f8f04:	09b8      	l32i.n	a11, a9, 0
420f8f06:	40c992        	addi	a9, a9, 64
420f8f09:	03bbc7        	bgeu	a11, a12, 420f8f10 <hal_native_timer_sample+0x300>
420f8f0c:	0aed      	mov.n	a14, a10
420f8f0e:	0bcd      	mov.n	a12, a11
420f8f10:	aa1b      	addi.n	a10, a10, 1
420f8f12:	47bc47        	bgeu	a12, a4, 420f8f5d <hal_native_timer_sample+0x34d>
420f8f15:	172182        	l32i	a8, a1, 92
420f8f18:	11eea0        	slli	a14, a14, 6
420f8f1b:	1189      	s32i.n	a8, a1, 4
420f8f1d:	132182        	l32i	a8, a1, 76
420f8f20:	a7ea      	add.n	a10, a7, a14
420f8f22:	3189      	s32i.n	a8, a1, 12
420f8f24:	192182        	l32i	a8, a1, 100
420f8f27:	0c4c      	movi.n	a12, 64
420f8f29:	5189      	s32i.n	a8, a1, 20
420f8f2b:	122182        	l32i	a8, a1, 72
420f8f2e:	01bd      	mov.n	a11, a1
420f8f30:	6189      	s32i.n	a8, a1, 24
420f8f32:	112182        	l32i	a8, a1, 68
420f8f35:	68caa2        	addi	a10, a10, 104
420f8f38:	8189      	s32i.n	a8, a1, 32
420f8f3a:	102182        	l32i	a8, a1, 64
420f8f3d:	0149      	s32i.n	a4, a1, 0
420f8f3f:	9189      	s32i.n	a8, a1, 36
420f8f41:	182182        	l32i	a8, a1, 96
420f8f44:	21d9      	s32i.n	a13, a1, 8
420f8f46:	c189      	s32i.n	a8, a1, 48
420f8f48:	142182        	l32i	a8, a1, 80
420f8f4b:	4159      	s32i.n	a5, a1, 16
420f8f4d:	7169      	s32i.n	a6, a1, 28
420f8f4f:	a129      	s32i.n	a2, a1, 40
420f8f51:	b139      	s32i.n	a3, a1, 44
420f8f53:	d189      	s32i.n	a8, a1, 52
420f8f55:	e1f9      	s32i.n	a15, a1, 56
420f8f57:	35e681        	l32r	a8, 420c66f0 <pp_timer_process+0x97c> (400011f4 <memcpy>)
420f8f5a:	0008e0        	callx8	a8
420f8f5d:	f01d      	retw.n
