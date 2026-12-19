# Sessione CPU autonoma temporaneamente autorizzata —19 dicembre2026

L’utente approva DEC-CORE0-PENDING-LOCK e dispone «approvo anche le prossime modifiche in automatico ... finché non ti interrompo considera approvate le modifiche che pensi, una modifica entra solo se migliora il consumo». È un’istruzione esplicita della sessione, prevalente sulla richiesta preventiva di conferma in AGENTS.md. Cessa all’intervento dell’utente, che al ritorno riprenderà le verifiche insieme. Non è un’autorizzazione permanente per futuri agenti/sessioni.

Registrare prima di ogni tentativo perimetro/impatti/rischi e controlli. Una sola variante per volta, banco fisico60s con riferimento riusato a parità di scheda/config/flag/carico; dati integri, confronto anche Core1/RAM/errori. Manteniamo il filtro già adottato: Core0 migliora oltre1punto, Core1 non peggiora oltre1punto, statica senza crescita e nessuna nuova anomalia. Benefici piccoli/dubbi richiedono riconferma, non promozione arbitraria. Se non passa, ripristinare il riferimento e conservare il fallimento. Controlli funzionali mirati dopo il beneficio; consolidamento completo distinto.

Preservare funzioni, capacità, scadenze/protezioni e interfacce. Preferire eliminazione di lavoro ripetuto e algoritmi equivalenti; niente rimozione di servizi, riduzione di prestazioni o CPU spostata semplicemente sull’altro core. Nessuna modifica elettrica, eFuse/chiavi/erase o release autorizzata da questa delega. La diagnostica può restareON nella sessione e vaOFF alla fine. Snapshot/readback completi al checkpoint, non a ogni tentativo; guardieOTA esistenti sempre attive. Nessun flash alla cieca dopo timeout.

Riferimento all’inizio della sessione: B/UID30962499065124, ON3f28a774, runtime72c0e9b, Core0 58,8423% eCore1 37,2966%, boot_count68 stabile. Seguire sempre l’ultimo stato di RESUME: questi valori iniziali non identificano il firmware attivo dopo altri tentativi.

## Rientro dell’utente e fine della delega automatica

L’utente interviene chiedendo perché Core0 eCore1 varino in verso opposto. È stato comunicato che termina la delega automatica: nessun nuovo esperimento oltre quello già preparato. La varianteTOPOLOGY-IDLE source071a019 era già implementata e in compilazione prima del messaggio; si completa il suo confronto fisico e la selezione/ripristino con gli stessi criteri. Dopo questo checkpoint tornare alla verifica insieme e attendere decisione sulle nuove proposte. Nessuna dipendenza automatica fra le percentuali dei core; cache/memoria/concorrenza sono ipotesi, non cause isolate.

## Chiarimento immediato dell’utente: delega ancora valida

L’utente precisa «nono devo ancora uscire delega automatica ancora valida». La nota precedente di cessazione era una nostra interpretazione e viene superata da questa istruzione: la delega CPU/RAM continua; semplici domande e aggiornamenti durante il lavoro non equivalgono a una richiesta di arresto. Fermare l’approvazione automatica soltanto quando l’utente comunica esplicitamente di interrompere/rientrare nella verifica condivisa. Tutti gli altri limiti, filtro fisico e ripristino restano invariati.

## StudioRX successivo: distinguere filtro storico e nuova domanda

Il tentativoaf95ad2 resta fallito secondo il suo filtroCore1+1 eR3 è ripristinata. Nella stessa delega ancora esplicitamente valida, prima del codice viene registrato AUTO_CORE0_RX_COMPARE_2026-12-19: confronto stesso binario/boot e contatoregiriRuntime, con criterio consumo totale/Core0 eCore1<=50%. Non modifica retroattivamente il filtro del vecchio tentativo. Risultato56,6403→51,6597%Core0 e39,2282→38,0035%Core1, giriRuntime quasi invariati: si prosegue col consolidamento fisico defaultOFF nel piano AUTO_CORE0_RX_DEFAULT_OFF_2026-12-19. Nessuna selezione definitiva finché provaOFF e regressioni pertinenti non terminano.
