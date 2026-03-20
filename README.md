# Web server in C 

Un server web HTTP/1.1 scritto da zero in C, senza l'utilizzo di alcun framework o libreria esterna di alto livello. 

Ho sviluppato questo progetto per esplorare l'ingegneria del software a basso livello, comprendere i fondamenti delle reti informatiche e mettere in pratica concetti di programmazione concorrente.

# Caratteristiche Tecniche

* C & POSIX Sockets: Gestione manuale e diretta dell'intero ciclo di vita della connessione di rete (`socket()`, `bind()`, `listen()`, `accept()`, `recv()`, `send()`).
* Architettura Multithread (Thread Pool): Non utilizza un approccio bloccante o un dispendioso "un thread per richiesta". Il server istanzia un pool di thread all'avvio e distribuisce il carico di lavoro tramite il pattern Produttore-Consumatore, garantendo alta efficienza e prevenendo l'esaurimento delle risorse.
* Sincronizzazione Sicura: Utilizzo rigoroso di `pthread_mutex` e `pthread_cond` (Condition Variables) per evitare race conditions nell'accesso alla coda delle connessioni.
* Parsing HTTP Custom: Estrazione manuale di metodi e percorsi (URI) direttamente dal buffer di ricezione TCP.
* Routing e Sicurezza: Gestione dei file statici (HTML, immagini) serviti da una directory `public/` dedicata, isolando e proteggendo il codice sorgente del server. Implementazione della risposta `404 Not Found` per percorsi non validi.

# Come avviare il progetto

Per testare il server in locale, assicurati di avere `gcc` e `make` installati sul tuo sistema (testato su ambiente macOS).

*1. Clona la repository:*
```bash
git clone https://github.com/danieleprisco/Web_server.git
cd Web_server