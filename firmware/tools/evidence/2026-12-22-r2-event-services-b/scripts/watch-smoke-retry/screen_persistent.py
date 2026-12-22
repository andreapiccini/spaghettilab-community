import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();d={'completed':False,'scope':'Physical known math-only program: dormant-to-active watch, pause, remove/reuse, resume with no GPIO/ADC action','cycles':[]};loaded=False
original=None
try:
 assert str(c.hello().unique_id)=='30962499065124';d['boot']=int.from_bytes(c.read_setting(2),'little');status=c.status();assert status['program_state']==0 and status['board_mode']==1 and not status['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in c.read_rows())
 original=c.read_setting(0x30);levels=bytearray(original);levels[7]=1;c.set_log_levels(levels)
 p=w/'v1-r2-sustained-delay-2026-12-22/sustained.sbp';assert hashlib.sha256(p.read_bytes()).hexdigest()=='b2e427c85a385118dc714e66a46271b528b9b22e1862547e3a164743e126a477'
 c.load(p);loaded=True;c.request('start',timeout=12);after=0;last=0
 for n in range(2):
  watch=c.watchpoint(0x202,compare=1,value=0,action=0);assert watch['generation']!=last;last=watch['generation']
  stopped=c.wait_stopped(1,after=after,timeout=5,reason=3);after=stopped['sequence'];snap=c.read_variables(1);assert snap['debug_flags']&1
  c.remove_breakpoint(watch['watchpoint']);c.debug_control('resume',0);c.debug_control('resume',1)
  d['cycles'].append({'watch':watch,'stop':stopped,'compute_increments':snap['locals'][1]})
 until=time.monotonic()+.2
 while time.monotonic()<until:c.keepalive();c.receive()
 assert 1 not in getattr(c,'stops',{});d['inactive_watch_did_not_repause']=True
 c.debug_control('pause',1);d['explicit_pause_after_removal']=c.wait_stopped(1,after=after,timeout=5,reason=2);snap=c.read_variables(1);assert snap['debug_flags']&1;d['completed']=True
finally:
 if loaded and not c.closed:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12)
 if original is not None and not c.closed:c.set_log_levels(original)
 d['final']=c.status();assert d['final']['program_state']==0 and d['final']['board_mode']==1 and not d['final']['running'];assert int.from_bytes(c.read_setting(2),'little')==d['boot'];d['cleanup_completed']=True;out.write_text(json.dumps(d,indent=2)+'\n')
