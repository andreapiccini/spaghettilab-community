# DEC-LATENCY-LIGHT-20261225 — campionare il valore realmente letto

Le due sonde iniziali classificano il PRIMO resume, ma eseguono lavoro prima
della syscall time_now del programma: il tempo medio bytecode strumentato è
98/103us contro37us normale. Nel secondo caso il primo resume massimo369us
non coincide con il massimo1744us della time_now. Non attribuire quindi tutta
la distribuzione reale alle sole fasi del primo resume.

La variante Registry-first normale è respinta:35925attese,media41.547us,max320,
2261oltre100; nessun vantaggio sul riferimento. I checkpoint0B mostrano solo un
beneficio medio parziale (35.572us), senza ridurre la quota oltre100. Nessuna
adozione definitiva da questi dati.

## Nuova misura, autorizzata nella diagnosi corrente

Sonda LIGHT defaultOFF, incompatibile con sonde syscall/census/critical window.
Disabilita la strumentazione di OGNI mutex. Conserva solo i timestamp IRQ/READY/
primo resume e fase/task all'IRQ. La time_now cattura prima il valore originale
del clock, POI il hook aggiorna il censimento: il suo costo non viene aggiunto
artificialmente alla misura appena letta. La fixture nota chiama time_now come
prima istruzione dopo wait_until; nessun dato temporale sintetico o retrodatato.

Censimento a indice diretto,14fasi×2classi task, senza ricerca/scansioni sui casi
non tardivi. Conta tutti i campioni e gli extra>100us della time_now effettiva,
con somma/massimo e somme IRQ→READY,READY→resume,resume→time_now. I non coerenti,
anticipo/cancellazioni e overflow sono contati. Confrontare seen/late con i
contatori del bytecode: devono coincidere, nessuna pulizia selettiva dei dati.

Budget1024B statici interni e1024B IRAM temporanei (tetto totaleR2 8192 invariato),
nessun heap/PSRAM/task/stack/protezione modificato. La sonda costa comunque tempo
nella preparazione e dopo il campione: resta diagnosi, non prestazione normale.
Una sola scheda/radioREADY,60s, Stop/Delete/radioOFF prima di leggere solo la
struttura nominata/hashELF tramite JTAG<50ms. Normale OTA dopo la lettura per
riattivare anche i watchdog. CAN in pausa e nessun nuovo obiettivo di qualifica.

Il prossimo cambiamento funzionale sarà scelto dalla separazione dei tempi
MISURATI, non soltanto dalla fase all'IRQ. Patch scartate archiviate e flag
funzionali dei due tentativi OFF nella nuova diagnosi del riferimento.

## R2 della sola sonda: evitare codice Flash prima del valore

LIGHT1 verifica esattamente seen31414/late8782 uguali ai contatori del bytecode,
ma media81.727us resta troppo distante dal normale. Il tratto resume→valore è
26–29us nei gruppi principali e contiene ancora la lettura delle metainformazioni
della sonda; anche i marker phase/ready sono funzioni Flash. Non usare questa
distribuzione per dichiarare il costo del prodotto o una causa esclusiva.

R2 rimanda TUTTE le letture di task/fase/IRQ e la classificazione a dopo il valore
del clock. Il primo resume conserva solo timestamp/due/ready. I tre marker
phase/ready/resume vengono collocati in IRAM nella SOLA sonda, per non aggiungere
cache miss Flash al percorso osservato; nessun normale viene cambiato. L'IRQ
cattura il tempo di ingresso prima delle metainformazioni. Budget1024B statici/
1024B IRAM temporanei invariato; verificare il vero costo ELF prima del flash.
Se il nuovo IRQ sopravviene dopo il resume, l'attribuzione viene marcata non
coerente anziché inventare una fase; il campione tardivo resta comunque contato.
