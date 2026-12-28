# R10b — kernel e persistenza appaiati

Sonda versione4,617word,nessuna modificaSDK. Linkerwrapper verificato nella
Core1branch delcallsite;richiama una volta la routineoriginale e preservailreturn.
38.859attese/media7,018837/max34/393oltre10/zeroanticipi/crash. Neimassimi33–34
ilkernel costa0,983–0,988µs e restano24,96–27,74µs dopo ilritorno;massimokernel
campionato5,5375µs. Nonattribuire quei25–28µs allockinternodelkernel.
Runtimepriorità1,TmrSvc1 senzaaffinità(SDKmetadata). La routine puòchiedereyield,
ma questa versione nonregistrailreturn:saràmisuratonellaprova successiva.

Persistenzatreimpostazioni7571µs,seq2(una sola TrialOK),nessuno degli8massimi
lainterseca. Il796delR10nonèricomparso:nonèspiegato orisolto daquestaminuta.
274/393late hanno tickentro40µs,119nonlo hanno;735tickfuturi e739timeline
invalide contate. Ilreportconserva anche i massimi invalidi. Nessunfiltro.

IRAM8187/8192B,dati3040B,frameobserverdirette+96entro128temporanei,wrapperIRQ
32Bentro64,stackallocati invariati. NessunJTAG. NormalR95f91ripristinataSDK e
guard65frescoPASS,boot740/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
Sorgentev4 congelatonellapatch;quelloattivo oraèsondav5inpreparazione.
