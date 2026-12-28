# R16 — priorità Runtime2 non adottata; ripristino non confermato

Riutilizzato il flag esistente per cambiare solo Runtime1→2, stessoCore1/stack/
servizi e SDKconfig. Non contiene il negativoR15. Firmware realmente provato
`ee59b10ffe891dad5818e399dd38dc4992812056379dd65ff7c670544d7eaa0e`.

| Minuto | Campioni | Media extra µs | Max µs | Oltre10 |
|---|---:|---:|---:|---:|
|1|41620|6,991446|26|344|
|2|41669|6,995056|43|348|
|Insieme|83289|6,993252|43|692|

**Non adottato.** Numero dei ritardi sostanzialmente uguale aR13 e massimo
peggiore del suo30µs. Non si dimostra un beneficio sufficiente a conservare una
nuova politica di precedenza. Nessuna suite ampia su variante non qualificata.
DRAMstatica+0,IRAM8027/8192B;stack/protezioni/frequenze invariati.

Durante il ritorno al binario esattoR13`4b29fd9b...` il trasferimento termina,
con gateway_trial_selected true. Poi Hello e l'unico recupero previsto non
rispondono. Owner156 termina a comando100 e chiude la porta. **Nessuna conferma
SDK o identità del firmware avviato**: non chiamare riuscito questo ripristino.
Ultima immagine realmente confermata prima del ritorno: R16,boot753.

`return-block/` conserva errore e stato. Il semplice nodo seriale esistente e
la ricerca del seriale in un inventarioIOUSB non identificano il firmware.
Nessun'altra scheda/adattatore,resetUSB,chiave/eFuse/erase o release è toccato.
Il sorgente di progetto rimaneR13; nuova sondaR17 solo preparata,mai caricata.
Alla ripresa fisica usare un proprietario seriale nuovo e confermare laR13
esatta prima di riprendere la diagnosi. Non rieseguire la vecchia cartellaOTA.
