#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>

#define DIM_NOME 50
#define DIM_PATH 256
#define DIM_BUF 1024

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("\nNumero totale di byte ricevuti da P2: %d\n", count);
    exit(0);
}

int main(int argc, char **argv)
{
    char nome[DIM_NOME], filepath[DIM_PATH], buf[DIM_BUF];
    int pid1, pid2;
    int p0p1[2], p2p0[2];
    int nread;
    struct stat st;

    // 1. Controllo numero argomenti
    if (argc != 3)
    {
        fprintf(stderr, "Uso: %s <dir_relativa> <YYYYMMGG>\n", argv[0]);
        exit(1);
    }

    // 2. Controllo directory relativa (non inizia con '/') e esistenza
    if (argv[1][0] == '/')
    {
        fprintf(stderr, "Errore: la directory deve avere un path relativo.\n");
        exit(2);
    }

    // 3. Controllo formato data YYYYMMGG (8 caratteri)
    if (strlen(argv[2]) != 8)
    {
        fprintf(stderr, "Errore: la data deve essere nel formato YYYYMMGG.\n");
        exit(4);
    }

    // Costruzione del percorso del file: dir/YYYYMMGG.txt
    sprintf(filepath, "%s/%s.txt", argv[1], argv[2]);

    // Gestione del segnale Ctrl-C
    signal(SIGINT, handler);

    // Ciclo infinito fino a Ctrl-C
    while (1)
    {
        printf("\nInserisci nome di chi ha refertato il test (Ctrl-C per uscire): ");
        fflush(stdout);
        if (scanf("%49s", nome) != 1)
        {
            continue;
        }

        // Creazione delle due pipe necessarie:
        // p0p1: P0 -> P1 (invia il nome)
        // p2p0: P2 -> P0 (invia l'output di grep)
        if (pipe(p0p1) < 0)
        {
            perror("Errore pipe p0p1");
            exit(5);
        }
        if (pipe(p2p0) < 0)
        {
            perror("Errore pipe p2p0");
            exit(6);
        }

        pid1 = fork();
        if (pid1 < 0)
        {
            perror("Errore fork P1");
            exit(7);
        }

        if (pid1 == 0)
        {
            /* --- PROCESSO FIGLIO P1 --- */
            signal(SIGINT, SIG_DFL); // Ripristina comportamento default per Ctrl-C

            close(p0p1[1]); // P1 legge da p0p1, chiude scrittura
            close(p2p0[0]); // P1 non legge da p2p0, chiude lettura

            // Riceve il nome da P0 tramite pipe
            nread = read(p0p1[0], nome, sizeof(nome));
            if (nread <= 0)
            {
                perror("Errore read P1");
                exit(8);
            }
            close(p0p1[0]);

            // P1 crea il processo nipote P2
            pid2 = fork();
            if (pid2 < 0)
            {
                perror("Errore fork P2");
                exit(9);
            }

            if (pid2 == 0)
            {
                /* --- PROCESSO NIPOTE P2 --- */
                // Redirezione stdout verso la pipe p2p0[1] per inviare i risultati a P0
                close(1);
                dup(p2p0[1]);
                close(p2p0[1]);

                // Esegue grep cercando 'nome' nel file 'filepath'
                execlp("grep", "grep", nome, filepath, (char *)0);
                perror("Errore execlp grep");
                exit(10);
            }

            // P1 chiude il lato di scrittura di p2p0 (lo usa solo P2) e attende P2
            close(p2p0[1]);
            wait(NULL);
            exit(0);
        }

        /* --- PROCESSO PADRE P0 --- */
        close(p0p1[0]); // P0 scrive su p0p1, chiude lettura
        close(p2p0[1]); // P0 legge da p2p0, chiude scrittura

        // Invia il nome a P1 (incluso il terminatore '\0')
        if (write(p0p1[1], nome, strlen(nome) + 1) < 0)
        {
            perror("Errore write P0");
            exit(11);
        }
        close(p0p1[1]); // Chiude scrittura dopo l'invio

        // Legge i risultati inviati da P2 e li stampa a video
        while ((nread = read(p2p0[0], buf, sizeof(buf))) > 0)
        {
            write(1, buf, nread);
            count += nread; // Aggiorna il contatore globale dei byte
        }
        close(p2p0[0]);

        // Attende la terminazione del figlio P1 (che a sua volta ha atteso P2)
        wait(NULL);
    }

    return 0;
}