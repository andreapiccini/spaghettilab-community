# R17 — solo preparazione, nessun risultato sulla scheda

**NON CARICATA, NON MISURATA.** La USB ha smesso di rispondere durante il
precedente ritorno aR13. Nessun comando di caricamentoR17 è stato eseguito.
La nuova sonda è stata archiviata e rimossa dai sorgenti attivi.

Artefatto locale preparato747c0cfff5e1798790bf97721a79256f419bc2ef1cea7d109803eccb10000544.
IRAM8155/8192B,temporanei3896B;extra frame direttiRuntime224/ISR32B entro256/64.
SDK/config/protezioni invariati. Oggetti originali31corpi/literal/rilocazioni
identiciR13. Audit assembly del vero call4 `_frxt_dispatch` verso ilwrapper C
windowed; originali kernel e selettore chiamati una volta, nessun veto/yield nuovo.
Sono audit offline, non prove di corretto funzionamento sulla scheda.

Obiettivo: distinguere tempo nel selettore, rielezione diRuntime e ritorno da
TmrSvc/altro task. Restano clock originaleVM e calibrazioneIRAM. Metadati letti
solo da API standard, non dereferenziare handle sconosciuti. GenCCOUNT verificate
prima/dopo e flag per copia interrotta o record successivo alclock. L'ultimo
record lontano non è prova della causa della scadenza corrente; clock32bit e
bracket+quantizzazione1µs impongono limiti espliciti. Conservare tutti i massimi.

Reportv9,706word:26header+8record85. `decode.py TRACE.json --output SUMMARY.json`
è il lettore preparato; non è stato eseguito su dati fisiciR17 perché non esistono.
Distingue validità della fase, snapshotkernel e snapshotselettore: un flagdi
snapshot non autorizza a inventare un task o un costo esclusivo di CPU.

Prima di provare: recuperoUSB e nuovo caricamentoR13 esatta confermatoSDK/guard;
poi nuova sessione diagnostica60s,reportvialog dopoStop/Delete,ritornoR13. Non
riusare ricevute precedenti né chiamare PASS la sola compilazione o il parser.
Nessuna modifica di prioritàR16 o guardiaR15 entra nella sondaR17.
