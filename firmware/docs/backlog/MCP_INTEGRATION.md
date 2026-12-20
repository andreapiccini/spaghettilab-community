# Esposizione delle funzionalità della scheda tramite MCP

Stato: requisito futuro da analizzare; nessuna implementazione o modifica
architetturale approvata. Richiesta del 20 dicembre 2026, corretta dal successivo
chiarimento dell’utente. Questo documento sostituisce la precedente proposta
AI-01–AI-06, che aveva interpretato troppo specificamente gli esempi.

## Obiettivo

Permettere a un client AI compatibile di scoprire e usare le funzionalità della
scheda tramite MCP: ad esempio leggere misure, acquisire segnali o richiedere
operazioni disponibili. **Flow non deve essere un prerequisito obbligatorio.**

Valutare esplicitamente l’esposizione MCP direttamente dal firmware ESP32.
Confrontarla con un eventuale bridge indipendente da Flow, documentando se e
perché serva un host. Non decidere in anticipo che il server debba risiedere in
Flow o sul PC. Flow potrà eventualmente riusare l’integrazione.

Microfono, conversazione vocale e notifiche di completamento erano esempi di
possibili utilizzi, non richieste di periferiche o funzionalità da implementare.
Non aggiungere per essi task dedicati, requisiti hardware o dipendenze.

## Task futuri

| ID | Attività | Risultato atteso |
|---|---|---|
| MCP-01 | Valutare collocazione e fattibilità | Confrontare server sul micro e bridge indipendente; verificare specifica MCP corrente, trasporti e compatibilità dei client desiderati, connettività, autenticazione, CPU/RAM e comportamento durante disconnessioni. Presentare un piano concreto con alternative e limiti. Nessuna dipendenza obbligatoria da Flow introdotta per assunzione. |
| MCP-02 | Definire le funzionalità esposte | Inventariare servizi firmware riutilizzabili e capacità effettive per variante. Definire tool, parametri, unità, timestamp, qualità dei dati, limiti delle acquisizioni, errori e operazioni consentite. Non assumere compatibilità fra il protocollo corrente del firmware e altre versioni documentate in Flow. |
| MCP-03 | Progettare e implementare l’accesso approvato | Dopo conferma del piano: adattare i servizi esistenti, preservando ownership, arbitraggio fra client, protezioni, Stop, modalità, capacità e scadenze. Nessuna seconda logica di controllo che aggiri i moduli firmware. Ogni nuova API, servizio, task, buffer o esposizione di rete richiede il piano architetturale pertinente prima del codice. |
| MCP-04 | Collaudare e documentare | Client compatibile e scheda fisica, anche senza Flow avviato; letture e azioni ammesse, capacità assenti, errori, timeout, riconnessione e uso concorrente. Misurare risorse e latenza con normale lavoro firmware attivo; verificare assenza di regressioni. Documentare configurazione, requisiti dell’eventuale host, limiti e recupero. |

## Confini e ripresa

L’analisi riguarda firmware e integrazione software; la collocazione finale
segue la decisione MCP-01. Nessun parser MCP, pin, periferica, chiave, rete,
partizione, task o buffer viene aggiunto con la sola registrazione del backlog.
Modifiche architetturali richiedono piano concreto e conferma dell’utente secondo
[AGENTS](../../AGENTS.md) e [CONTRIBUTING](../../CONTRIBUTING.md).

Non cambia i 106 ticket o 256 criteri originali e non amplia il consolidamento
v1 in corso. I test restano in pausa; [stato di ripresa](../../tools/RESUME_2026-12-20.md).
