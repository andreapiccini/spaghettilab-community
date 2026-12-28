# R10 — tick interno al kernel e lettura originale della VM

Sonda temporanea versione3,602word,nonunprofilonormale. Mantiene i simboli
normali,sposta solo ilpush dopo iltimestampinunhelperFlash,registra CCOUNT nel
hookSDKTickCore1 prima delkernelwork e unbracketattornoallaletturaorologio.
NessunSDKmodificato,IRQmascherata o tickrimosso. IRAM8171/8192B,dati2968B,
frameosservatoredirette+96Bentro128Btemporanei(16KiBstackallocatoinvariato).

38.626attese/media7,045254/max796µs/413oltre10/2oltre100/zeroanticipi/crash.
Picco796a+5,028646s,altro141:conservati,nonfiltrati. Somiglianza temporale con
R5a+5,029234s suggerisce indaginefinalizzazione,nonprovaFlash come causa.
Tickentro40µs dalclockin1423campioni(3,68%),e260dei413oltresoglia(62,95%);
153eventioltre10nonsonoassociati aquestafinestra. Associazione forte,nondurata
esclusiva né provaditutticasi. 781tickfuturirispettoalbracketstart,53bracketoltre
2µs e785timelineinvalide contate. I8massimiglobalirestanonelreportancheinvalidi.
Primo796:tick+783,77µs,clockbracket1,029µs,phaseScheduler;nonspiegal'intero796.

Sondarimossadalsorgenteattivo;R9normale5f91esattaconfermataSDK,guard60fresco
PASS,boot738/crash0/Standby/vuoto/16FREE/radioOFF/INFO. NessunJTAG. Target<10
restaaperto;prossimolocalizzarecosto interno kernel e finalizzazione5s.
