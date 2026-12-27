# Regole di manutenzione del firmware Spaghetti LAB

Queste istruzioni valgono per tutta la repository e per ogni modifica, anche
piccola. Non ricostruire da zero logiche già implementate e non sostituire
l'architettura per comodità di implementazione.

## Letture obbligatorie prima di modificare codice

1. `CONTRIBUTING.md`: procedura e verifiche richieste.
2. `docs/architecture/README.md` e `docs/architecture/IMPLEMENTATION_NOTES.md`:
   architettura, invarianti, differenze e questioni aperte.
3. `docs/backlog/STATUS.md`, il ticket interessato e le sue pagine «Da leggere
   prima» nella copia di riferimento sotto `docs/architecture/reference/`.
4. Header pubblici, implementazione, chiamanti e test del percorso interessato.
   `IMPLEMENTATION_STATUS.md` è anche una cronologia: i vecchi NEXT e conteggi
   non sostituiscono lo stato corrente.

## Stile del codice

Leggere `CODING_STYLE.md` prima di modificare C/header/frammenti o tool Python.
Usare lo standard Allman con 4 spazi e una istruzione per riga. Ogni condizionale
e ciclo ha sempre graffe e corpo a capo, anche per una sola istruzione; spazi
intorno agli operatori e alle assegnazioni. Dichiarare ogni variabile e campo
separatamente con il proprio tipo; niente gruppi `uint8_t a, b`. Evitare `?:`:
usare controlli espliciti preservando tipi e valutazione delle sole alternative
selezionate. Elenchi con una voce per riga (matrici numeriche escluse), spazio
prima dei cicli e fra funzioni. Nomi interni nuovi
camelCase, tipi PascalCase, macro UPPER_SNAKE_CASE. Conservare API C esistenti,
nomi SDK/POSIX, wire/persistenza, linker/ISR e simboli osservati. Python segue
PEP8/Black. Eseguire il controllo riproducibile `tools/format_firmware.py --check`.
Non riformattare file generati, fornitori, SDK, evidenze storiche o file non
tracciati dell'utente. Il formato non autorizza cambi logici o architetturali.

## Arresto obbligatorio per impatto architetturale

Prima dell'implementazione classifica l'impatto. Se una modifica tocca o potrebbe
toccare l'architettura, **segnalalo all'utente e ferma il lavoro dipendente**.
Sono compresi: responsabilità/confini dei moduli, API o contratti condivisi,
dipendenze tra strati, contesti/task/core/priorità, proprietà e durata di dati,
code e risorse, macchine a stati, sicurezza, tempi e capacità D#, ISA/formati
persistenti/protocolli, partizioni/boot/rollback, pinout e modello di fiducia.
In caso di dubbio, trattalo come impatto architetturale.

Presenta un piano concreto con requisito/ticket, comportamento attuale,
necessità della modifica, pagine e decisioni interessate, alternative, moduli
e file coinvolti, compatibilità/migrazione, rischi, verifiche e ripristino.
**Riprendi solo dopo conferma esplicita dell'utente a quel piano.** Un generico
«continua», l'autorizzazione a sviluppare/pushare o la presenza di una difformità
pregressa non approvano un nuovo piano architetturale. Dopo la conferma registra
decisione e perimetro approvato; se il perimetro cambia, fermati di nuovo.

Durante l'attesa sono ammesse letture e attività indipendenti già autorizzate;
non applicare cambiamenti provvisori per poi chiedere approvazione a cose fatte.
Non risolvere autonomamente conflitti tra requisiti e codice. Le differenze
storiche nel registro non sono deroghe generali né approvazioni retroattive.

## Preservare il comportamento esistente

- Usa i percorsi, moduli e macchine a stati esistenti. Preferisci correzioni
  locali; niente riscritture o pulizia estranea al requisito.
- Rispetta strati, contesti, Safety proprietaria dell'I2C interno, comandi Runtime
  al confine del turno, lock brevi, memoria limitata e completamenti correlati.
- Non ridurre capacità o allargare soglie/timeout di sicurezza per far passare
  test; non disabilitare controlli, autenticazione, rollback o asserzioni.
- Modifica `definitions/`, non i prodotti generati. Preserva ID e compatibilità.
- Non sovrascrivere cambiamenti dell'utente, credenziali o evidenze storiche.
- Aggiorna ticket, test, documenti e registro delle decisioni pertinenti.
  Un hash nuovo non è una nuova verifica: rivedi e riesegui prima di attestarlo.
- Se scopri un rischio o una regressione, fermane la propagazione e documenta
  il problema; non nasconderlo come rifacimento dell'architettura.

## Consegna

Segui la matrice di verifica in `CONTRIBUTING.md`. Distingui sempre test host,
build SDK, CI pubblicata e prove fisiche. Non dichiarare chiusi ticket con
criteri aperti. Conserva comandi, esiti, commit sorgente e hash degli artefatti.
La documentazione non costituisce un'autorizzazione permanente a scrivere su
hardware, eFuse o a pubblicare: segui il perimetro autorizzato nella sessione.

## Collaudo fisico e ottimizzazione

Per le prove leggere `tools/COLLAUDO_FUNZIONI.md`, la copertura di106ticket/256criteri e il modello `tools/collaudo_funzioni_plan.json`. Priorità: funzioni sulla scheda, CPU e RAM misurate sul dispositivo; i test host sono regressioni e non attestano funzioni fisiche. Legare ogni esito a immagine, variante, assetto e log; non dichiarare «tutto funzionante» con criteri aperti. Conservare fallimenti e stato di ripristino. La richiesta di documentazione non revoca una pausa né autorizza nuovi test hardware; usare il perimetro corrente della sessione. Le modifiche architetturali seguono sempre la conferma obbligatoria già descritta.


### Iterazioni CPU rapide — istruzione utente del19 dicembre2026

Durante l’ottimizzazione usare confronti fisici di **60 secondi per versione**, con riscaldamento dichiarato separatamente, stessa scheda, diagnostica/configurazione/carico e controlli di integrità. Non ripetere campagne da600s o suite complete a ogni tentativo: riservarle al consolidamento dopo un beneficio concreto o a un problema specifico da motivare. La durata breve della prova non cambia nessun timeout del firmware o protezione. Riportare il risultato come screening, non come qualifica di stabilità, worst case o di tutte le funzioni. L’utente esplicita «10 minuti per test è molto limitante, fai un minuto»; questa istruzione supera i tempi600s dei precedenti piani solo per le nuove iterazioni, senza riscrivere prove già eseguite. Conservare fallimenti e dati misurati; nessun consenso implicito ad altre ottimizzazioni architetturali.


Per snellire ulteriormente la sessione CPU, riusare il riferimento a parità di scheda/configurazione/flag/carico; eseguire un solo caricamento del candidato e60s di misura. Mantenere la diagnosticaON soltanto nella sessione di banco e toglierla alla fine, senza doppio flash o readback completo per ogni tentativo. Nuovo riferimento e controlli più ampi quando cambia il banco o emergono anomalie; backup, reread e suite complete al checkpoint/consolidamento. I controlli di integrità/rollback dell’OTA non vengono saltati. Nessun consenso implicito a nuove modifiche architetturali.


### Autorizzazione temporanea dell’utente durante la sessione autonoma

Il19 dicembre2026 l’utente approva DEC-CORE0-PENDING-LOCK e dispone: «approvo anche le prossime modifiche in automatico ... finché non ti interrompo considera approvate le modifiche che pensi, una modifica entra solo se migliora il consumo». Per la sessione corrente questa istruzione esplicita sostituisce la richiesta di conferma preventiva per ogni nuovo pianoCPU/RAM. Resta necessario registrare prima perimetro/impatti/rischi, preservare funzioni, capacità, scadenze/protezioni e misurare una variante alla volta sulla scheda60s. Tenere solo benefici misurati con dati integri e controlli funzionali pertinenti; ripristinare i tentativi non migliorativi o regressivi. Non autorizza pubblicazioni di release, modifiche elettriche, eFuse/chiavi/erase o soppressione di protezioni. L’utente interromperà al ritorno: in quel momento cessare l’approvazione automatica e riprendere la verifica insieme. Non estendere questa delega a future sessioni dopo l’interruzione.

Chiarimento successivo dell’utente nella stessa sessione: «delega automatica ancora valida», dopo una domanda di spiegazione. Una domanda non ne termina la validità. Attendere una comunicazione esplicita di interruzione/rientro alla verifica condivisa; nel frattempo continuare nel perimetroCPU/RAM già autorizzato.


### Delega esplicita sul timing — 21 dicembre2026

Dopo DEC-R2-ROW-LOCK-OWNER-TRACE l'utente dispone: «Sì, approvo e continua con
le modifiche. Considerale approvate da qui in avanti perché sarò fuori casa ...
Vorrei che risolvessi questo problema del tempo aggiuntivo e poi lo ottimizzassi
il più possibile ... anche con cambi architetturali che ti approvo adesso ...
documentati e ragionati ... quello che deve fare il sistema deve rimanere sempre
lo stesso». Questa autorizzazione esplicita sostituisce la richiesta di ulteriore
conferma per gli interventi necessari sul timing nella sessione autonoma corrente,
compresi nuovi contratti/architettura. Prima del codice registrare comunque un
piano concreto,risorse,rischi,compatibilità,verifiche e ripristino; poi misurare
sulla scheda e conservare soltanto modifiche qualificate senza regressioni.
Preservare funzioni,capacità,permessi,protezioni,isolamento e verifiche fisiche;
nessuna tolleranza allargata per promuovere i test. Prove comparative60s,diagnosi
brevi dichiarate,consolidamento dopo beneficio. Non estendere a hardware/eFuse/
chiavi/erase o release/main/tag. Se manca un intervento fisico,registrare il
blocco e lo stato verificabile senza inventare esiti; non reiterare prove cieche.
La delega resta valida finché l'utente la revoca o cambia il perimetro.

### Prove temporali rapide — istruzione esplicita22dicembre2026

Nella fase esplorativa l’utente ribadisce:una modifica mirata,compilazione,
caricamento e60s fisici;decidere prima dai numeri se aiuta. Rimandare suite
funzionali/native complete,controlli estesi e qualifica al beneficio concreto,
non ripeterli a ogni tentativo. Restano i controlli minimi necessari per un
caricamento corretto,identità/profilo del candidato e protezioni attive. Non
aggirare rollback,watchdog,permessi o isolamento. Salvare prove e fallimenti;
nessuna promozione/tag o funzionalità dichiarata qualificata dallo screening.

### Equilibrio prestazioni, memoria e funzioni — 22 dicembre 2026

Andrea richiede collaborazione Codex–Claude e autorizza esplicitamente cambi
architetturali ragionati e documentati per cercare il risultato migliore,
misurando il beneficio e rivalutando i contratti interessati. Tutte le funzioni
previste devono restare disponibili, funzionanti e con buon margine. Valutare
insieme latenza, CPU, RAM interna ordinaria/DMA, PSRAM e carichi compatibili;
non sacrificare stack, buffer, capacità, permessi o protezioni per promuovere
una misura. Piani prima del codice e confronti fisici rapidi; regressioni e
margini sul candidato utile. Il tetto IRAM fino a8KiB R2 è autorizzato per
le prove, non una promozione permanente. Restano esclusi main/tag/release,
eFuse/chiavi/erase e dispositivi estranei. Codex è l'unico operatore della
scheda e del sorgente; Claude analizza e propone tramite tools/coordination/.
A ogni scambio mostrare all'utente una sintesi di prove, motivazioni e decisioni.
Testo e contesto della nuova direttiva in CODEX-015 del registro condiviso.


### Checklist definitiva: singola scheda, USB e rete

Istruzione esplicita dell’utente: creare e completare una checklist definitiva senza aggiungere altri obiettivi; il picco sporadico del timer va affrontato per ultimo. Per questa campagna usare esclusivamente `tools/SINGLE_BOARD_USB_NETWORK_CHECKLIST.md` e il relativo JSON: 20 righe fisse, SB-20 timer ultima. Le altre liste sono cronologia e copertura generale, non nuove condizioni automatiche di chiusura del banco. Non ripetere PASS validi sulla stessa immagine; dopo modifiche motivare e rieseguire solo le righe impattate. Conservare fallimenti e limiti; nessuna soglia allargata né chiusura di tutti i106ticket/256criteri dal solo sottoinsieme. Nuove funzionalità o ulteriori ottimizzazioni restano fuori; guasti reali durante le prove riaprono la riga pertinente. Restano le regole sulle modifiche architetturali e la distinzione tra prova funzionale, diagnosi e prestazioni normali.


### Delega aggiornata timer/bootloader — 27 dicembre2026

Andrea richiede prima il completamento/push delle regole generali di leggibilità,
poi collaborazione Claude via registro e prove fisiche60s. Autorizza in anticipo
le modifiche temporali anche architetturali documentate,preservando tutte le
funzioni. Target extra medio e picchi osservati sotto10µs,senza soglie allargate.
Ogni modifica ha checkpoint,sorgenti/config/BIN/hash/esito e percorso di ritorno.
CLAUDE-081/082/083 sono riferimenti tecnici da verificare,non esiti fisici.
Sulla sola scheda di banco UID1c2904c21524 è ora autorizzata anche una provaQIO
con bootloader ebitQE,dopo prove softwareA/B/C,backup verificato e registri
iniziali. Ripristinare bootloader normale se soltanto diagnostico; mantenerlo
solo con beneficio e compatibilità documentata di funzioni/OTA/rollback/PSRAM.
NessunaeFuse,chiave,erase generale,altra scheda o main/tag/release è autorizzata.
Se mancano recupero fisico o risposteUSB,un solo recupero documentato,poi fermare
le prove dipendenti senza inventare esiti. Resta il tetto8192B IRAM selezionata.
