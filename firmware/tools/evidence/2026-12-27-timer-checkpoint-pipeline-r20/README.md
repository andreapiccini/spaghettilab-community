# R20 — diagnosi checkpoint

39605campioni60s,extra medio7,121475µs,max38,527oltre10,nessun missed/early.
Massimo38:IRQ−66,00µs,checkpoint+29,63µs,ACK+31,64µs,
READY+33,26µs,clockentry+37,54µs. Bracket clock0,92µs.
Il checkpoint viene raggiunto tardi;il suo tratto ACK dura2,01µs e
ACK→READY1,62µs. Tutte le associazioni scadenza/clock/IRQ/READY esatte.
Il peerPC dei massimi è ciclo aritmetico597..628;publish638..641.
Non dedurre l'istruzione al momentoIRQ dal soloPC finale. R21 la misura.
IRAM8163/8192B;diagnostica temporanea,non prestazioni normali.
