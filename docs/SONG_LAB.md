# Laboratorio dei brani

`fga_song_lab` si compila con i test (`tests/SongLab.cpp`). Serve a due cose: ascoltare le scelte di GENERA BRANO senza sapere quale versione si sente, e leggere i numeri della scelta stile per stile. Usa lo stesso codice dell’app.

## Preparare un ascolto

```
fga_song_lab make ascolto --genre 2 --rounds 3 --seed 41
fga_song_lab make ascolto-mio --project mio-brano.fga --rounds 3
```

Senza `--genre` prepara tutti e 16 gli stili (0 Piano House … 15 Latin House). `--vocals` lascia posto a un cantante. Ogni giro è una pressione di GENERA BRANO: il giro seguente parte dal brano scelto in quello prima e ricorda gli ultimi otto, come nell’app.

Per ogni giro ci sono fino a tre versioni, in ordine casuale e senza doppioni:

- **diretta**: il seme estratto, scritto senza alcuna scelta;
- **scelta**: quella che l’app terrebbe;
- **seconda**: la prima delle altre.

La cartella contiene i progetti `.fga` (già in loop sul groove) e i `.mid`, `leggimi.txt` con le battute da ascoltare e la domanda dello stile, `scheda.csv` da compilare e `chiave.txt`, che si apre solo alla fine.

## Ascoltare

1. Stessi suoni e stesso volume per tutte le versioni.
2. Prima il groove, poi l’ultimo break con il suo ritorno, alla fine il brano intero per lo sviluppo.
3. In `scheda.csv` scrivi la lettera preferita oppure `pari`, poi battuta, strumento e motivo.
4. `fga_song_lab reveal ascolto` conta le preferenze per strada. Non apre la chiave finché la scheda ha righe vuote.

La domanda è una per stile, sul suo punto più delicato. Una preferenza vale quando ritorna su altri semi: un solo giro non basta per cambiare i pesi.

## Riscrivere una sessione

`stato/` conserva per ogni giro il progetto di partenza, il seme, l’ordine delle sei versioni e quella tenuta. `fga_song_lab replay ascolto` riscrive tutto e controlla ogni nota; dice quale giro non torna. Dopo una modifica al motore è normale che non torni: si prepara una sessione nuova con lo stesso `--seed` e si confrontano le due.

## I numeri della scelta

```
fga_song_lab calibrate --songs 6 --base 9000
```

Per ogni stile: punteggio medio delle sei versioni e di quella tenuta, distanza dai brani prima, difetti, brani che APPLICA lascia identici, tipo di hook (riff, frase aperta, linea cantata) prima e dopo la scelta, e ciascuna lettura prima e dopo. Usa una `--base` mai usata per regolare i pesi. Se la scelta sposta sempre lo stesso tipo di hook, i pesi di quello stile sono sbilanciati.

I difetti e i gusti stanno in `Source/core/SongChoice.cpp`: un difetto esclude una versione, un gusto la pesa secondo lo stile e il carattere del brano.
