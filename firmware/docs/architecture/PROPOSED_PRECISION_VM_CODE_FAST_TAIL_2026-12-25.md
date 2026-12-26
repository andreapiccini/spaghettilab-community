# DEC-PRECISION-VM-CODE-FAST-TAIL

PSRAMmirrorconfermata266B/errore0: normale35504/7,829681µs/108max;flash35321/9,212876µs/1810max/61oltre100/22oltre1ms. Nessunanticipo/crash,8casiprogrammaPASS. Nonadottata. TogliereletturebytecodeFlashnonbasta inquestoassetto; confrontare conRAMinternaprima dialtri cambiamenti deldispatcher.

## Riutilizzo della sola coda non assegnata

Flag defaultOFF SBB_EXPERIMENT_VM_CODE_FAST_TAIL,baseB senzaPSRAMmirror/TABLE/MAP/FAST/sonde. fast_buffersègià4096B DRAMstaticiriservatiVM. assign_buffersassegnaprima TUTTI ibufferrichiesti conoriginalilimiti/controlli;nessuna capacità tolta. SOLOalLoadriuscito,primaStart,calcolasomma sizesdeibuffernonBIG(giàvalidati≤4096). Secode_size≤4096−used,copiailbytecode nellacodanonassegnata epunta package.code lì. AltrimentirestapuntatoreFlash originale,stessaprogrammabilità/limiti/risorse; nessun nuovoerrore. Nessunaallocazione,puntatoreHALnuovo o prelievo daibuffergiàdichiarati. Tutti i writer noti difast_buffers sono assign_buffers eistruzioni/serviziVM suVmBuffer validati: nessun crescitabufferruntime,indici/sizeimmutabili mentreVMattiva. Nuovobuf/resizein futurodeverispettarelacodice-coda,aggiornarecontrattoprimadellamodifica.

ProprietàunicadelRuntime,codeimmutabile duranteVM. A nuovoLoad esecuzione/debug ritirati econtext_count0primaassegnazione;UnloadazzeraPackage/contesti ecodeptr,vitaRAMstaticainvariata. FallimentoLoadnonriavviailprecedenteprogramma,comeprima;ProgramManagerrollbackrileggeFlash. I4096Brestano tutti dichiarabiliall’utente:quandooccupati ilmirroringnonavviene. NonpromettereRTugualeperprogettichenonrientrano:èunfastpathopzionale misurato,nessunridimensionamentofunzionale. Metadati/constantpool/funzioniCrestanoFlash. Niente copia di packageintero o doppio usodispaziBIG.

Solo3witnessuint32(12B,target≤32Ballineato),impostati alLoad/retained dopoUnload e nonletti dalVMper scheduling. Nessunheap/PSRAMnuovo;capIRAM8192contatointero,deltaimmagineIRAM0. SDKidenticoB/unicamacro,nessunISA/protocolli/task/code/frequenza/stack/protezione/soglia cambiati. Decisioneregistrataprima codice nelladelegatiming.

Build/auditLED/cap esatto;5testhostmiratiASan/UBSan conbranchattivo efixtureoriginali(validanoanchebufferpieni/fallback,bounds/trap/PC),nonCPUtimingsimulati.8casifisici programma/rollback,60snormale+60sflash(primi5sinclusi,3uploadinattivi). PoiStop/Delete/radioOFF+letturaJTAGhash/3witness266B eoffset+size≤4096;subitonormaleBOTAconfermataobbligatoriaperripristinoSDKwatchdog. Nonadottaresebeneficioassente oregressioni;seutilequalificareADC/digital/debug/RAMsenzaallargaresoglie. Ripristino3ca semprepronto;nessun eFuse/key/bootloader/full-erase/main/tag/release.

## Stato di consegna

Build364416114e5460ea5672157caa789279ef2d90cae78be750fa61dcf1a4a37147: capesatto7787/8192B(selezione+4B da codegen,delta sezioneIRAM0),deltaDRAMnetto8B(witness12B conallineamenti),zeroheapnuovo. Sei suiteUBSanPASSin1,81s e due nuovi casi di capacità/lifecycle. ASan bloccato prima dimain nel runtimehost,nessunaqualificaASan. NuovomodoSBB_TEST_VM_CODE_FAST_TAIL solosim,defaultOFF; abilita ramo/casi in testsenzaaggirare i vincoliBoard della flagproduttiva. Immaginenoncaricata: USBnonrisponde dopoBreturnprecedente. Richiestoricollegamento/preflight; nessunrisultatotemporale sulla scheda perfast-tail.

ASan non è un PASS né una regressione firmware: lo stack campionato è nel loader/runtime prima di main. Per la prossima sola prova esplorativaMCU si conserva la sequenza rapida autorizzata dall’utente conUBSan+guardie/casi di capacità già passati; non modificare l’implementazione per aggirare il problema del runtime. Prima di un’adozione finale riesaminare i controlli di memoria pertinenti su un host compatibile. Nessuna qualifica fisica oASan è attestata oggi.
