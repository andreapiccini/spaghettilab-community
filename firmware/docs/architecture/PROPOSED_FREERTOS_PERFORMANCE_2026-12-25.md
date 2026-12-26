# DEC-FREERTOS-PERFORMANCE-20261225

Piano prima codice,nel perimetroautonomotimingapprovato. Le proveIRAM
non dannovantaggionetto:nonadottarle. Cattura249us senza taskswitch
non esclude costo dei mutex/queue nelkernel:span600→601 misura33us
pertrylock,SDKè -Og. Non dichiararlo causaesclusivasenza confronto.

Solo componenteSDKfreertos C/C++ conoverridePRIVATE-O2 viaAPI CMake
esistente,come profiliSDKgiàapprovati. Progetto restaPerformance-O2,
altriSDK-Og,assembly/bootloader/managed esclusi. ChoiceKconfigDEBUG,
wrapper task,assertionlevel2,WDT,stack,clock,tick,buffers eprotezioni
IDENTICI,nessuna modificasorgenteSDK. NonpassarechoiceSDKPERF:
Kconfigtoglieràwrapper e sarebbeinammissibile. Nuovaflag sperimentale
FREERTOS_PERFORMANCEdefaultOFF e manifestoesplicitoeccezione.

Riferimentob066 senzaindice/IRAMextra/debugguard,stessaSDKconfigcompleta.
Compare TUTTI i compile_commands:solo-O2addizionale inC/C++ sotto
SDK/components/freertos;nessunaltraflag/translationunitmutata salvo
metadatidescrizioneversioni. Preferireproveadattatealnuovooverride,
non presentareil vecchio checkerprofiloSDK-Og comePASS.

Max+512Bdatastatici/+2048IRAMSDK globali,capR2progetto8192immutato;
registrareancheriduzionesezioni;seoverbudgetnonflashare. Radio+ADC
eStackwatermark dopo beneficio e primaadozione;firmwarecompleto.

Primo testfisico60s stessofixture/radioREADY,guardieOTA/SDK/LEDIRAM
immutate. Dopo beneficio controlliKernelwrapper/auditWDT,VM/debug/PM,
ADC/digitale/radio,memoria e riavvio richiesti dalcodice toccato.
RipristinoflagOFF eimmaginecongelata,nessunISA/protocollo/migrazione,
nessunsuccessoanticipato o servizi diradati.
