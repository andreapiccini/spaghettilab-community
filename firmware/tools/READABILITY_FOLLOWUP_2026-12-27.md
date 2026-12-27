# Leggibilità: completamento del 27 dicembre 2026

Secondo passaggio richiesto dall’utente: dichiarazioni separate con tipo esplicito,
nessun operatore condizionale C `?:`, graffe Allman, una istruzione per riga,
operatori spaziati, una voce per riga negli elenchi (matrici numeriche escluse),
separazione dei cicli e delle funzioni. API pubbliche, simboli SDK/linker,
protocolli, ordine dei campi, capacità e soglie conservati.

Sono stati separati 1658 gruppi di dichiarazioni in 320 file. I controlli
coprono 548 file C/header/frammenti e 69 Python; comprendono le macro C.
I nuovi nomi locali sono camelCase; i nomi pubblici esistenti restano compatibili.
Il tool `readable_layout.py` e le dipendenze fissate rendono il controllo ripetibile.

## Verifiche

- Stile: zero violazioni, self-test del controllo superato.
- Native: 161/161 test superati (443,72 s). Non sono prove fisiche.
- SDK ESP32-S3: compilazione finale riuscita; corretta anche la variabile
  temporanea `unsigned long` usata dal printf del banco ADC.
- Sette compilazioni diagnostiche mirate superate con le dipendenze previste.
- Configurazione SDK e macro del profilo b6 invariati; RAM statica invariata.
- Riserva IRAM selezionata: 7911/8192 byte, inclusi letterali e allineamenti.
  Il limite conservativo 8616 richiede revisione esatta: conservato anche il FAIL.
- Percorso ISR dei LED e letterali verificati nel nuovo ELF.

BIN: `63a96de5c4c8f5025119c9512897daf2fd19e1d450d0756532fa8ac57b45386e`,
1442704 byte. Non è stato ancora misurato sulla scheda al momento del checkpoint.
Le trasformazioni if/else possono cambiare il codice macchina: la precedente
identità binaria del primo intervento di stile non vale per questo passaggio.
Prima di attribuire al nuovo BIN i risultati temporali, serve una nuova misura.

Evidenze: [riepilogo](evidence/2026-12-27-readable-layout/build-summary.json),
[budget esatto](evidence/2026-12-27-readable-layout/exact-budget.json).
Nessuna nuova qualifica generale o chiusura del requisito picchi sotto 10 µs.

## Ripresa

Push di questo checkpoint, poi installazione ordinaria protetta e confronto da
60 secondi. Conservare il BIN b6 come ripristino. Proseguire con Claude secondo
081–084: fase delle scadenze e anticipo realmente disponibile; solo dopo una
causa misurata, variante mirata. Bootloader QIO per ultimo, con backup verificato
prima di scritture e ripristino se soltanto diagnostico. Nessun eFuse/erase.
