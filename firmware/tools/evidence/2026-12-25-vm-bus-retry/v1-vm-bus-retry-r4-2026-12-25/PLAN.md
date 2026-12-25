# DEC-VM-BUS-RETRY — affinamento locale R4

Nel perimetro del piano approvato: stessa API immediata, stessi argomenti/PC e stato, nessun task/cache/risorsa nuova. Il tentativo HAL viene spostato nel wrapper try, prima di entrare nel corpo comune e prepararne stack/temporanei. Il timestamp resta campionato prima del tentativo. Il corpo comune sa soltanto che il mutex è già posseduto, continua a validare e a pubblicare nello stesso modo, poi rilascia prima dei callback come prima. Chiamanti bloccanti invariati. In caso BUSY nessun effetto, nessuna allocazione né nuova lettura delle tabelle.

Scopo: ridurre lavoro sprecato e costo medio senza cambiare la semantica approvata. Budget originari invariati, confronto fisico60s con stesso bytecode/due radioREADY. Conservare solo beneficio misurato e funzioni integre. Ripristino: sorgente R3 nel backup, immagini R3 e riferimento R19 congelate. Nessuna modifica SDK/priorità/soglie/frequenze o capacità.
