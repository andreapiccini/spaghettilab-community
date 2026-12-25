import json,subprocess,re,socket,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;root=r.parent;w=root.parent;out=r/'result.json';assert not out.exists();elf=root/'sdk-board/backbone.elf';gdb='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';base=Path('/opt/espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
expr={'urgent_expiries':"(unsigned)&'hal_bus_esp32s3.c'::i2c_urgent_expiries",'urgent_owner':"(unsigned)&'hal_bus_esp32s3.c'::i2c_urgent_owner",'urgent_previous':"(unsigned)&'hal_bus_esp32s3.c'::i2c_urgent_previous",'urgent_selftest':"(unsigned)&'hal_bus_esp32s3.c'::i2c_urgent_selftest",'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','retry':"(unsigned)&'power.c'::sbb_power_retry_stats",'start':"(unsigned)&'power.c'::p.pair.started_us",'complete':"(unsigned)&'power.c'::p.pair.completed_us",'reading_time':"(unsigned)&'power.c'::p.reading.timestamp_us",'reading_status':"(unsigned)&'power.c'::p.reading.status",'failures':"(unsigned)&'power.c'::p.failures"}
expr.update({'history':"(unsigned)&'safety_supervisor.c'::safety.history",'history_bytes':'sizeof(Intervention)','history_head':"(unsigned)&'safety_supervisor.c'::safety.history_head",'history_count':"(unsigned)&'safety_supervisor.c'::safety.history_count",'safety_state':"(unsigned)&'safety_supervisor.c'::safety.state",'locked_rows':"(unsigned)&'safety_supervisor.c'::safety.locked_rows"})
expr.update({'fresh_power':"(unsigned)&'power.c'::sbb_power_freshness_diag",'fresh_power_bytes':"sizeof('power.c'::sbb_power_freshness_diag)",'fresh_safety':"(unsigned)&'safety_supervisor.c'::sbb_safety_freshness_diag",'fresh_safety_bytes':"sizeof('safety_supervisor.c'::sbb_safety_freshness_diag)"})
expr.update({'wpa_time':"(unsigned)&'hal_wifi_timing_esp32s3.c'::sbb_wifi_derivation_diag",'wpa_time_bytes':"sizeof('hal_wifi_timing_esp32s3.c'::sbb_wifi_derivation_diag)"})
expr.update({'phases':"(unsigned)&'hal_radio_esp32s3.c'::sbb_radio_lifecycle_trace",'phases_bytes':"sizeof('hal_radio_esp32s3.c'::sbb_radio_lifecycle_trace)"})
expr.update({'priority_diag':"(unsigned)&'hal_wifi_priority_esp32s3.c'::sbb_wifi_priority_diag",'priority_bytes':"sizeof('hal_wifi_priority_esp32s3.c'::sbb_wifi_priority_diag)"})
expr.update({'pipeline':"(unsigned)&'hal_sampler_esp32s3.c'::sampler_pipeline_diag",'pipeline_bytes':"sizeof('hal_sampler_esp32s3.c'::sampler_pipeline_diag)",'dma_failure':"(unsigned)&'sampler_digital.c'::sampler_dma_failure"})
expr.update({'stages':'(unsigned)&sampler_stage_profile','stages_bytes':'sizeof(sampler_stage_profile)'})
expr.update({'integrity':'(unsigned)&psram_integrity_diag','integrity_bytes':'sizeof(psram_integrity_diag)'})
expr.update({'radio_start':"(unsigned)&'hal_radio_esp32s3.c'::sbb_radio_start_diag",'radio_start_bytes':"sizeof('hal_radio_esp32s3.c'::sbb_radio_start_diag)"})
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
import os
os.environ['XTENSA_GNU_CONFIG']='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset)
v={'completed':False,'scope':'I2C stage/Power timing metadata after Stop/Delete with radiosOFF, all row modesFREE; no payload, stack, key reads or firmware calls. Not a functional timing window'};server=None;conn=None;halted=False;start=0
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def cmd(command):
 if halted and command not in ['resume','shutdown'] and time.monotonic()-start>.15:raise TimeoutError('150ms halt guard')
 conn.sendall(command.encode()+b'\x1a');data=bytearray()
 while not data.endswith(b'\x1a'):
  part=conn.recv(65536)
  if not part:raise RuntimeError('debug connection closed')
  data.extend(part)
 return data[:-1].decode()
def read(addr,bits,n):return [int(x,0) for x in cmd(f'read_memory 0x{addr:x} {bits} {n}').split()]
try:
 log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 02:00:00:00:00:01'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic();v['running_elf_sha256']=bytes(read(offset['app_hash'],8,32)).hex();assert v['running_elf_sha256']==hashlib.sha256(elf.read_bytes()).hexdigest()
 assert offset['integrity_bytes']==64
 v['psram_integrity_words']=read(offset['integrity'],32,16)
 assert offset['radio_start_bytes']<=80
 v['radio_start_words']=read(offset['radio_start'],32,offset['radio_start_bytes']//4)
 v['retry_words']=read(offset['retry'],32,8)
 for key in ('urgent_expiries','urgent_owner','urgent_previous','urgent_selftest'):v[key]=read(offset[key],32,1)[0]
 def u64(addr):
  x=read(addr,32,2);return x[0]+(x[1]<<32)
 v['pair_started_us']=u64(offset['start']);v['pair_completed_us']=u64(offset['complete']);v['reading_time_us']=u64(offset['reading_time']);v['reading_status']=read(offset['reading_status'],16,1)[0];v['pending_failures']=read(offset['failures'],8,1)[0]
 assert offset['history_bytes']==16
 v['safety_state']=read(offset['safety_state'],32,1)[0];v['locked_rows']=read(offset['locked_rows'],16,1)[0];v['history_head']=read(offset['history_head'],8,1)[0];v['history_count']=read(offset['history_count'],8,1)[0];v['intervention_words']=read(offset['history'],32,64)
 assert offset['fresh_power_bytes']==64 and offset['fresh_safety_bytes']==32
 v['power_freshness_words']=read(offset['fresh_power'],32,16);v['safety_freshness_words']=read(offset['fresh_safety'],32,8)
 assert offset['wpa_time_bytes']==32
 v['wifi_derivation_words']=read(offset['wpa_time'],32,8)
 assert offset['phases_bytes']==520
 v['phase_trace_words']=read(offset['phases'],32,130)
 assert offset['priority_bytes']==12
 v['wifi_priority_words']=read(offset['priority_diag'],32,3)
 assert offset['stages_bytes']==64
 v['sampler_stage_layout']='v2_max_us5_total_us5_runtime_start_runtime_us_op_start_op_end_reserved2';v['sampler_stage_words']=read(offset['stages'],32,16)
 assert offset['pipeline_bytes']==64
 v['sampler_pipeline_layout']='v2_index15_producer_work_max_us';v['sampler_pipeline_words']=read(offset['pipeline'],32,16);v['digital_dma_failure']=read(offset['dma_failure'],32,1)[0]
 cmd('resume');halted=False;v['halt_seconds']=time.monotonic()-start;cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True;save();print(v,flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if conn is not None:
  try:
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:v['cleanup_error']=repr(e)
  conn.close()
 if server is not None:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;save()
