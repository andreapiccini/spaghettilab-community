# DEC-CORE0-RX-COMPARE-20261219 — studio fisico controllato

Delega CPU/RAM esplicita ancora valida, confermata nuovamente dall’utente. CAN-03/CTX-01; nessuna modifica a funzioni, frequenze, stack allocati, capacità, Safety o SDK. RiferimentoR3 ripristinato viaOTA e conferma avvio osservata, SHA3f7d46f9; nessuna riletturaSDK nuova.

Il tentativo RX-NODE-MASK af95ad2/ON21f75bce ha misurato Core0 50,3224% contro55,8984% e Core1 41,5971% contro38,1264%: somma migliore di2,1053punti ma filtro storico Core1+1 fallito. Quel tentativo resta respinto secondo il suo piano, evidenze originali immutate. Non promuoverlo retroattivamente. La crescita diCore1 non dimostra uno spostamento di lavoro: i contesti non sono stati spostati.

## Nuova domanda e perimetro

Confrontare i due corpi di can_receive_round nella **stessa immagine e nello stesso avvio**, con sondaR3 sempre attiva, contando anche i giriRuntime. Flag separato SBB_DIAG_RX_COMPARE OFF di default, richiede CPU_PROFILE. FlagOFF conserva il ricevitore originale53273cf e rimuove duplicazione, selettore e contatori nuovi. FlagON mantiene la maschera node!=0 aggiornata atomicamente in entrambi i percorsi; soltanto la manutenzione del giro cambia. Corpi originali/reference e af95ad2/optimized conservati, helper noinline per non sommare due frame928B. Wrapper/frame aggiuntivo massimo96B; nessun nuovo heap, nuovo stato24B massimo40B con padding. Verificare layout/stack prima del caricamento.

Nel solo banco selezionare percorso reference con livelloWARNING della fonteTopologyDiscovery13, optimized con tabellaoriginaleINFO. La fonteCAN12 rimaneINFO per tutte le misure; salvare prima tutti32byte e ripristinarli in finally. Nessun servizio viene disabilitato. Cambio riconosciuto una volta ogni128giri, log F082(mode,version1) fuori lock; attendere conferma successiva all’ancora temporale prima di misurare. Non avviare questa prova se la tabella originale non abilita INFO per13/20/12 e gli osservatoriCPU necessari.

Runtime conta le iterazioni effettive a fine giro, verifica tempo ogni128giri ed emette ogni>=2s F081(rounds,elapsed_us), fonteScheduler20. Solo Runtime accede al contatore. Overflow invalida la misura; nessuna saturazione silenziosa e nessun timeout modificato. Record16B esistenti, nuovi ID append-only, decoderCPU/fasi ignorano gli altri ID come già previsto. Legare finestreRuntime a boot/timestamp; almeno24finestre e50s utili entro segmento60s. CPU/iterazione è una stima media con finestre non identiche, non una durata hard realtime.

## Criterio dichiarato prima della nuova prova

Questa è uno studio causale, non una promozione di af95ad2. Candidato promettente per successiva prova con diagnosticaOFF se: Core0 migliora oltre1punto, mediaCPU dei due core migliora almeno0,5punti, Core1 resta<=50%, RAM funzionale invariata e nessun reset/errore/perdita. Il limite storico Core1+1 non viene reinterpretato per la prova precedente; qui si misura anche consumo totale e lavoroRuntime per verificare la domanda dell’utente. Nessun esito attribuito alla sola cache senza evidenze.

UnaOTA protetta,60s reference e60s optimized, stesso dispositivoB/USB/nopeer/EMPTY/240MHz e stessi osservatori. Exacttable restore obbligatorio. Fallimento integrità: fermare e ripristinareR3ON conservando dati. Nessun retry cieco dopo timeout. Dopo beneficio: regressioniCAN/source generation/clock/lease/reentrancy normali e sanitizzate e thread nativi; poi confronto reale defaultOFF prima di trattenere una modifica funzionale. Studi diagnostici e host non chiudono ticket, rete fisica, CPU<5%, RAM disponibile interna o collaudo di tutte le funzioni.
