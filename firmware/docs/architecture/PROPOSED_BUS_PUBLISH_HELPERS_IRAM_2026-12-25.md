# DEC-BUS-PUBLISH-HELPERS-IRAM-20261225

Piano prima codice,nel perimetrotiming,cap8192immutato. La sonda mostra
anche33usprima dellock e52usfind_topic;nonattribuire tuttoallascansione.
Dopoilconfrontofisico dello slice, preparare una variante di solaplacement
per4helperesistenti:internal_bus_try_publish/find_topic e
svc_bus:check_owner/instance_topic,senza modificare iloro corpi.

Sono pochecentinaia dibyte dicodice task conguardie/controlli identici;
non trasferire publish_atintera(oltrecap). Riferimento40aed,delta macro
solo BUS_PUBLISH_HELPERS_IRAM;nessuna staticadata/heap/task/stacknuovi.
Budget COMPLETO R2+slice+helper+literalipadding≤8192B primaOTA,
0Bstaticiattesi/≤1024IRAMdelta. Se capfallisce,noncaricare néallargare;
ridurre le selezioni solo con nuovo conteggio documentato. NonISRsafe.

60soriginaleasset/due radioREADY soltanto dopo esito slice;stessaSDK
/protezioni/capacità/frequenze. Beneficio nonteorico,dopo numerosuite
mirate sulcandidato utile. RipristinoflagOFF eimmagine congelata,
nessunaconversioneISA/protocollo/persistenza,nessun nuovoindirizzoVM.
