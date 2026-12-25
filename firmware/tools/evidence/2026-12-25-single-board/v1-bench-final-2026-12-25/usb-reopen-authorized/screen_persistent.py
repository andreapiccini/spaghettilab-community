import sys,time,json,pathlib
r=pathlib.Path(__file__).resolve().parent;w=r.parent.parent;sys.path[:0]=[str(w/'cpu-diagnostic-counters/firmware/tools'),str(w/'power-10hz-checks/sim-qualified/flow-python'),'/opt/espressif/python_env/idf5.5_py3.15_env/lib/python3.15/site-packages']
import serial,flow_pb2
from serial.tools import list_ports
from flow_cli import Client
p=None;v={'completed':False,'scope':'One native USB serial cold reopen after exclusiveowner ended; listen and one readonly FlowHELLO, no DTR/RTS pulses, reset, deploy or VM start'}
try:
 ports=[x for x in list_ports.comports() if x.vid==0x303a and x.pid==0x1001 and x.serial_number=='02:00:00:00:00:01'];assert len(ports)==1;v['location']=ports[0].location;v['port']=ports[0].device
 p=serial.Serial();p.port=ports[0].device;p.baudrate=115200;p.timeout=.02;p.write_timeout=3;p.dtr=True;p.rts=True;p.open();b=bytearray();end=time.monotonic()+2
 while time.monotonic()<end:b.extend(p.read(4096))
 (r/'private-startup.bin').write_bytes(b);v['received_bytes']=len(b);v['bench_ready_seen']=b'bench ready' in b;c=Client(p,flow_pb2,notify=lambda m:None);v['flow_hello_uid']=c.hello().unique_id;assert v['flow_hello_uid']==1;v['status']=c.status();v['rows']=c.read_rows();v['completed']=True
except BaseException as e:v['error']=repr(e)
finally:
 if p is not None:p.close()
 v['port_closed']=True;(r/'result.json').write_text(json.dumps(v,indent=2)+'\n');print({k:v.get(k) for k in ['completed','received_bytes','bench_ready_seen','status','error','location']})
