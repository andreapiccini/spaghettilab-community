"""Fail-closed physical qualification chain, using the existing exclusive port."""
import json,runpy,traceback
from pathlib import Path
r=Path(__file__).resolve().parent
root=r.parent
out=r/'result.json'
assert not out.exists()
v={'completed':False,'scope':'Continue only after successful recorder hour and cleanup; stop at first failed case','actions':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 previous=json.loads((root/'recorder-hour-cable-retry/result.json').read_text())
 assert previous.get('completed') and previous.get('cleanup_completed') and not previous.get('error') and not previous.get('cleanup_error'), 'Recorder qualification did not pass; no further test started'
 proof=json.loads((root/'vm/result.json').read_text());assert proof.get('completed') and proof.get('cleanup_completed') and not proof.get('error') and not proof.get('cleanup_error')
 for name in ['normal-recovery','recorder-rollover','metadata','persistence']:
  action={'name':name,'completed':False};v['actions'].append(action);save()
  runpy.run_path(str(root/name/'screen_persistent.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT,'EXISTING_PORT':EXISTING_PORT,'KEEP_PORT_OPEN':True,'PERSISTENT_BENCH':True})
  result=json.loads((root/name/'result.json').read_text())
  assert result.get('completed') and result.get('cleanup_completed') and not result.get('error') and not result.get('cleanup_error'),name
  action['completed']=True;save()
 v['completed']=True
except BaseException as e:
 v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 save()
 plan=json.loads((root/'campaign-plan.json').read_text())
 lines=['# Collaudi USB/rete — esiti automatici', '',
        'Rapporto generato dai risultati fisici salvati; non equivale alla chiusura di tutti i collaudi V1.', '',
        'Immagine attesa: `'+plan['expected_image_sha256']+'`.', '',
        '| Gruppo | Esito | Ripristino confermato |',
        '|---|---|---|']
 errors=[]
 for name in ['recorder-hour-cable-retry','vm','events','events-retry','debug','settings','radio-cycles','normal-recovery','recorder-rollover','metadata','persistence']:
  path=root/name/'result.json'
  if not path.exists():
   lines.append('| '+name+' | NON ESEGUITO | — |');continue
  result=json.loads(path.read_text())
  passed=result.get('completed') and result.get('cleanup_completed') and not result.get('error') and not result.get('cleanup_error')
  lines.append('| '+name+' | '+('SUPERATO' if passed else 'NON SUPERATO / INCOMPLETO')+' | '+('sì' if result.get('cleanup_completed') and not result.get('cleanup_error') else 'non confermato')+' |')
  if result.get('error'):errors.extend(['',name+': `'+result['error'].replace('`',"'")+'`',''])
 lines.extend(errors)
 lines.extend(['', 'Nota: il terzo ciclo radio è FALLITO (PWR_READING_FAILED, riga2 bloccata); diagnostica salvata prima del recupero SAF-04. Le prove successive sono indipendenti e non promuovono quel ciclo. Il primo test eventi usava un raccoglitore che ignorava Frame.event. Vedere events-retry per il risultato con il banco corretto; nessuna modifica firmware.', 'Limiti: i cicli radio non provano il trasferimento RF simultaneo né la perdita del segnale; le impostazioni senza reset non provano la persistenza dopo riavvio o interruzione di alimentazione. I test VM usano programmi reali sul microcontrollore; non generano segnali elettrici esterni. Nessun nuovo collaudo di accuratezza ADC, protezioni elettriche, stack, CAN o matrice viene dedotto.', '', 'Le evidenze dettagliate sono nei result.json delle sottocartelle di questa campagna. Nessun firmware, soglia o architettura è stato modificato da questa sequenza.'])
 (root/'campaign-summary.md').write_text('\n'.join(lines)+'\n')
 runpy.run_path(str(root/'write_report.py'))
