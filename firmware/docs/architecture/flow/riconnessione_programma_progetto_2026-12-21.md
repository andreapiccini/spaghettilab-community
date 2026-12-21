---
aggiornato: 2026-12-21
stato: requisito_riconnessione_proposta_recupero
punto: 1/12
---

# Riconnessione, programma installato e recupero progetto

Andrea conferma il caso [[caso_completo_sensore_temperatura]] e richiede ripresa automatica dell'acquisizione dopo distacco/ritorno della Backbone, previa verifica di configurazione e programma realmente installati. Propone lettura configurazione e bytecode per recuperare/aprire il grafo associato. Punto 1 resta in corso per discutere questa integrazione.

## Ripresa

Nuova sessione/handshake → identità/versioni/capacità → inventario cluster e configurazione rilevante → identificazione programma attivo → confronto con binding e acquisizione richiesta → riattivazione delle sottoscrizioni/acquisizioni compatibili, nei permessi e risorse disponibili. Non richiesta manualmente a ogni distacco ordinario. La conferma è automatica quando verificabile; variazioni incompatibili o ambiguità sospendono i soli passi dipendenti e producono diagnostica. Nuova acquisizione hardware con effetti richiede controllo/autorizzazione validi: osservatore non ottiene scritture implicite.

Non equiparare riattivazione dell'osservazione host con Start della VM o redeploy. Se il programma è fermo, non avviarlo automaticamente per il solo ritorno USB. Gap dei dati espliciti, nessuna ricostruzione fittizia dei campioni mancanti. Schede aggiunte o rimosse riconciliate senza riscrivere automaticamente progetto o programma.

## Manifesto del programma — proposta

Handshake iniziale leggero e interrogazioni successive/paginate, non trasferimento completo di bytecode a ogni connessione. Esporre dove supportato: UID/epoca avvio, configurazione applicata/revisione, identità dell'artefatto attivo e della compilazione, progetto/revisione di origine se presenti, contratto/formato pacchetto, capacità e descrittori funzionali necessari, stato VM. Ambito per scheda e piano distribuito espliciti: una Backbone può contenere solo una parte del progetto.

Identificativo di integrità dell'artefatto è uso ordinario del contratto di deployment, non ricerca crittografica. Manifesto/ID non prova esistenza dei sorgenti né autorizza recuperarli; dettagli identità/consistenza da specificare nei punti 2/5/9/10. Identità attiva distinta da immagine caricata ma non attivata o slot precedente.

## Tre livelli di recupero

1. Stato osservato: hardware/configurazioni/capacità/dati effettivamente leggibili; non tutti i cablaggi o moduli sono rilevabili.
2. Associazione progetto: manifesto consente ricerca del progetto e revisione corrispondenti nel deposito locale o remoto autorizzato; apertura senza sovrascrivere modifiche locali o applicare il progetto all'hardware.
3. Recupero completo: archivio sorgente/grafo e dipendenze/descrittori separati dal bytecode, eventualmente incorporati se memoria/contratto lo permettono, oppure disponibili come allegato/repository autorizzato. Layout/nomi/commenti e relazione blocchi→bytecode richiedono metadati/sorgenti.

Bytecode da solo non garantisce ricostruzione fedele del grafo: ottimizzazione, abbassamento e distribuzione perdono informazioni e una scheda può contenere solo un frammento. Se sorgenti mancanti, mostrare vista diagnostica delle informazioni ricostruibili, esplicitamente distinta dal progetto originale editabile. Download del bytecode è capacità opzionale da verificare, non condizione necessaria all'associazione progetto né contratto già attestato.

## Riscontro firmware del 21 dicembre 2026

Letto `/Users/andreapiccini/Desktop/firmware/definitions/flow.proto`: Info espone UID/versioni/limiti/flag hardware; Status espone stato programma/modalità/running e carico; sono descritti topologia e readback righe. Nelle definizioni lette non individuati manifesto completo del programma attivo o download generale bytecode/progetto. Metadati di caricamento non sono automaticamente interrogazione dell'artefatto attivo. Verifica circoscritta delle definizioni, non attestazione esaustiva di codice o prova hardware. Registrare esigenza di estensione nella matrice; nessuna modifica unilaterale firmware.

## Accettazione

Stesso programma/configurazione: ripresa automatica compatibile; configurazione diversa: riallineamento o conflitto motivato; nuovo programma: niente binding a vecchi topic; VM ferma: nessun Start implicito; sorgenti disponibili: aprire revisione corretta senza overwrite; soli bytecode/metadati: nessuna promessa di recupero grafo originale. Dipendenze di implementazione ai punti 2/5/9/10; comportamento del punto 1 da validare.

Conferma successiva Andrea: «Perfetto, allora proseguiamo» e richiesta esplicita di passare al punto 2. Principi di riconnessione/associazione progetto validati; estensioni firmware non implementate né assegnazione ad altro agente verificata da questa chat. Messaggio di passaggio consegnato all’utente.
