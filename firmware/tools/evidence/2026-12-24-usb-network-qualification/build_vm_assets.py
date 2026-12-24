"""Deterministic existing-ISA fixtures; no firmware changes or physical outputs."""
import sys,json,struct,hashlib
from pathlib import Path
R=Path(__file__).resolve().parent
sys.path.insert(0,str(R.parent/'cpu-diagnostic-counters/firmware/tools/asm'))
from asm import assemble
A=R/'vm/assets';A.mkdir(parents=True,exist_ok=True)
manifest={}
def emit(name,source,**extra):
 data,_=assemble(source);(A/(name+'.sbs')).write_text(source);(A/(name+'.sbp')).write_bytes(data)
 manifest[name]={'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest(),**extra};return data
def fbits(value):return struct.unpack('<I',struct.pack('<f',value))[0]
def chapter(name,cases):
 text=f'.chapter {name} protothread autostart\n'
 for i,(code,expected) in enumerate(cases):text+=code+f'    STORE_L {i}\n'
 return text+'    HALT\n',[expected & 0xffffffff for _,expected in cases]
def binary(op,a,b,expected,real=False):
 push='PUSH_F32' if real else 'PUSH_I32'
 return f'    {push} {a}\n    {push} {b}\n    {op}\n',expected
integers=[binary(op,a,b,out) for op,a,b,out in [('ADD_I',7,5,12),('SUB_I',7,5,2),('MUL_I',7,5,35),('DIV_I',-7,3,-2),('MOD_I',-7,3,-1),('EQ_I',5,5,1),('NE_I',5,6,1),('LT_I',-2,1,1),('LE_I',5,5,1),('AND',85,15,5),('OR',80,15,95),('XOR',85,15,90),('SHL',1,8,256),('SHR',16,2,4)]]
integers += [('    PUSH_I8 -5\n    NEG_I\n',5),('    PUSH_I8 0\n    NOT\n',-1)]
floats=[binary(op,a,b,fbits(out),True) for op,a,b,out in [('ADD_F',2.5,.25,2.75),('SUB_F',2.5,.25,2.25),('MUL_F',2.5,2,5),('DIV_F',7,2,3.5)]]
floats += [binary(op,a,b,out,True) for op,a,b,out in [('EQ_F',2.5,2.5,1),('NE_F',2.5,2,1),('LT_F',-1,2,1),('LE_F',2.5,2.5,1)]]
floats += [('    PUSH_F32 1.25\n    NEG_F\n',fbits(-1.25)),('    PUSH_I8 9\n    I2F\n',fbits(9)),('    PUSH_F32 -2.75\n    F2I\n',-2)]
s1,e1=chapter('integers',integers);s2,e2=chapter('floats',floats)
control='''.chapter control protothread autostart
    NOP
    PUSH_I8 0
    JZ zero
    PUSH_I8 -1
    STORE_L 0
zero:
    PUSH_I8 7
    CALL twice
    STORE_L 0
    PUSH_I8 1
    JNZ nonzero
    HALT
nonzero:
    PUSH_K marker
    DUP
    STORE_G 0
    LOAD_G 0
    SWAP
    DROP
    STORE_L 1
    YIELD
    HALT
.function twice
    PUSH_I8 2
    MUL_I
    RET
'''
buf='''.chapter buffers protothread autostart
    PUSH_B b
    BUF_LEN
    STORE_L 0
    PUSH_B b
    PUSH_I32 165
    SYSCALL buf_fill
    PUSH_B b
    PUSH_I8 3
    PUSH_I32 255
    BUF_SET
    PUSH_B b
    PUSH_I8 3
    BUF_GET
    STORE_L 1
    PUSH_B b
    PUSH_I8 4
    PUSH_I32 4660
    PUSH_I8 0
    SYSCALL buf_set16
    PUSH_B b
    PUSH_I8 4
    PUSH_I8 0
    SYSCALL buf_get16
    STORE_L 2
    PUSH_B b
    PUSH_I8 4
    PUSH_I8 1
    SYSCALL buf_get16
    STORE_L 3
    PUSH_B q
    PUSH_I8 0
    PUSH_B b
    PUSH_I8 4
    PUSH_I8 2
    SYSCALL buf_copy
    PUSH_B q
    PUSH_I8 0
    BUF_GET
    STORE_L 4
    PUSH_B q
    PUSH_I8 1
    BUF_GET
    STORE_L 5
    PUSH_B b
    PUSH_I8 0
    PUSH_I8 16
    PUSH_I8 49
    SYSCALL buf_crc8
    STORE_L 6
    HALT
'''
data=bytearray([165]*16);data[3:6]=bytes([255,52,18]);crc=0
for byte in data:
 crc^=byte
 for _ in range(8):crc=((crc<<1)^49)&255 if crc&128 else (crc<<1)&255
emit('scalar_buffers','.const marker int 42\n.buffer b 16\n.buffer q 16\n'+s1+s2+control+buf,
 expected_locals={'0':e1,'1':e2,'2':[14,42],'3':[16,255,4660,13330,52,18,crc]},expected_global0=42)
trap='''.buffer b 4
.chapter healthy protothread autostart
loop:
    LOAD_L 0
    PUSH_I8 1
    ADD_I
    STORE_L 0
    PUSH_I8 10
    SYSCALL wait_ms
    JMP loop
.chapter divide_zero protothread autostart
    PUSH_I32 7000
    SYSCALL wait_ms
    PUSH_I8 1
    PUSH_I8 0
    DIV_I
    HALT
.chapter bounds protothread autostart
    PUSH_I32 7100
    SYSCALL wait_ms
    PUSH_B b
    PUSH_I8 4
    BUF_GET
    HALT
.chapter bad_wait protothread autostart
    PUSH_I32 7200
    SYSCALL wait_ms
    PUSH_I8 -1
    SYSCALL wait_us
    HALT
'''
emit('delayed_traps',trap,expected_errors={'1':2052,'2':2051,'3':2055})
negatives={
 'operand_jump':'.chapter bad protothread autostart\n.bytes 2 1 0 0 0 80 250 255 86\n',
 'underflow':'.chapter bad protothread autostart\n    DROP\n    HALT\n',
 'type_mismatch':'.chapter bad protothread autostart\n    PUSH_F32 1.0\n    PUSH_I8 2\n    ADD_I\n    HALT\n',
 'unknown_service':'.chapter bad protothread autostart\n    SYSCALL 65535\n    HALT\n',
 'bad_buffer_ref':'.chapter bad protothread autostart\n    PUSH_B 99\n    HALT\n',
 'too_many_threads':''.join(f'.chapter t{i} protothread autostart\n    HALT\n' for i in range(33))}
for name,text in negatives.items():emit(name,text,expected_refusal=2311 if name=='too_many_threads' else 2308)
# Max total128KiB, with each section within its16-bit count; constants remain in flash.
source=''.join(f'.const k{i} int {i}\n' for i in range(8191))+'.chapter maximum protothread autostart\n'+'    NOP\n'*65440+'    PUSH_I32 4660\n    STORE_L 0\n    HALT\n'
data=emit('max128k',source,expected_locals={'0':[4660]});assert len(data)==131072,len(data)
(A/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print({name:row['bytes'] for name,row in manifest.items()})
