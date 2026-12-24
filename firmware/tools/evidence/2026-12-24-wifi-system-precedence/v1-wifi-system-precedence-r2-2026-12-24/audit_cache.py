import pathlib,subprocess,re,os,json
w=pathlib.Path.cwd()/'work';r=w/'v1-wifi-system-precedence-r2-2026-12-24';elf=r/'sdk-board/backbone.elf';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-';env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/lib/xtensa_esp32s3.so');symbols={}
for line in subprocess.check_output([xt+'nm','-S',str(elf)],text=True).splitlines():
 x=line.split()
 if len(x)==4:symbols.setdefault(x[3],[]).append({'address':int(x[0],16),'bytes':int(x[1],16),'kind':x[2]})
project=['__wrap_xTaskGetTickCount','encode','copy_word','reset_encoder','on_sent','pulse_stream_encode','stream_half'];sdk=['rmt_encode_bytes','rmt_encode_copy','rmt_encoder_reset','rmt_tx_default_isr']
v={'completed':False,'scope':'Reachable CFG blocks of project TX ISR roots; standard SDK ISR support and selected encoder implementation retained; valid API/data paths, not arbitrary future callbacks','symbols':{},'calls':{},'indirect_calls':{},'literal_addresses':{}}
def internal(a):return 0x40370000<=a<0x403e0000 or 0x3fc80000<=a<0x3fd00000
for name in project+sdk:
 rows=symbols.get(name);assert rows and len(rows)==1,(name,rows);row=rows[0];assert 0x40370000<=row['address']<0x403e0000,(name,row);v['symbols'][name]=row
for name in project:
 row=symbols[name][0];begin=row['address'];end=begin+row['bytes'];
 if name.startswith('__wrap_'):
  following=min(x['address'] for group in symbols.values() for x in group if x['kind'] in ('t','T') and x['address']>begin);assert following-begin<=1024
  v.setdefault('relaxed_wrapper_extents',{})[name]={'nm_end':hex(end),'next_function':hex(following)};end=following
 todo=[begin];seen=set();calls=[];indirect=[];literals=[];blocks=[]
 while todo:
  start=todo.pop()
  if start in seen:continue
  assert begin<=start<end,(name,hex(begin),hex(end),hex(start))
  text=subprocess.check_output([xt+'objdump','-d','--start-address='+hex(start),'--stop-address='+hex(end),str(elf)],env=env,text=True);blocks.append(text)
  code={int(a,16):(b,op,args) for a,b,op,args in re.findall(r'^([0-9a-f]+):\s+([0-9a-f]+)\s+(\S+)([^\n]*)$',text,re.M)};pc=start
  while pc<end and pc not in seen:
   assert pc in code,(name,hex(pc));seen.add(pc);raw,op,args=code[pc];nextpc=pc+len(raw)//2;targets=re.findall(r'\b([0-9a-f]{8})\s+<([^>]+)>',args)
   if op.startswith('call'):
    if op.startswith('callx'):indirect.append(hex(pc))
    else:
     assert targets,(name,op,args);a,target=targets[0];address=int(a,16);assert 0x40000000<=address<0x40080000 or internal(address),(name,hex(pc),a,target);calls.append({'target':target,'address':hex(address)})
   if op=='l32r':
    assert targets,(name,op,args);a,target=targets[0];assert internal(int(a,16)),(name,a,target);literals.append(a)
   if op.startswith('ret'):break
   if op=='j':
    assert targets;target_address=int(targets[0][0],16)
    if begin<=target_address<end:todo.append(target_address)
    else:
     assert internal(target_address),(name,hex(pc),hex(target_address));calls.append({'target':targets[0][1],'address':hex(target_address),'tail_call':True})
    break
   if op.startswith('b'):
    assert targets,(name,op,args);todo.append(int(targets[0][0],16))
   if op=='jx':raise AssertionError(('unreviewed indirect jump',name,hex(pc)))
   pc=nextpc
 (r/('audit-cfg-'+name+'.asm')).write_text('\n'.join(blocks));v['calls'][name]=calls;v['indirect_calls'][name]=indirect;v['literal_addresses'][name]=sorted(set(literals))
assert set(k for k,a in v['indirect_calls'].items() if a)<={'copy_word','pulse_stream_encode'}
assert not any(k in symbols for k in ('pulse_stream_init','pulse_stream_next'))
assert 0x3fc80000<=symbols['reset_symbol'][0]['address']<0x3fd00000
config=dict(line.split('=',1) for line in (r/'sdk-board/sdkconfig').read_text().splitlines() if line.startswith('CONFIG_'))
for k in ('CONFIG_RMT_TX_ISR_CACHE_SAFE','CONFIG_RMT_TX_ISR_HANDLER_IN_IRAM','CONFIG_RMT_ENCODER_FUNC_IN_IRAM','CONFIG_RMT_OBJ_CACHE_SAFE'):assert config[k]=='y'
v.update({'completed':True,'reset_symbol':symbols['reset_symbol'][0],'inlined_helpers':['pulse_stream_init','pulse_stream_next'],'indirect_call_contract':'copy_word calls SDK internal copy encoder; pulse_stream_encode calls private copy_word sink; all active TX data in static internal pools/jobs; no flash/PSRAM payload','sdk_flags':{k:z for k,z in config.items() if k.startswith('CONFIG_RMT_')}});(r/'led-cache-audit.json').write_text(json.dumps(v,indent=2)+'\n');print('Reachable code and literal placement PASS',v['calls'])
