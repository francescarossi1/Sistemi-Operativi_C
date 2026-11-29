// --- LIBRERIE DI SISTEMA ---
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

// --- COSTANTI PER LE DIMENSIONI DEI BUFFER ---
#define DIM_ID_FILIALE 20
#define DIM_DATA 9
#define DIM_PATH 100

// gestione dei segnali
// il programma termina quando riceve CTRL-C
static volatile sig_atomic_t count = 0;
void handler_sigint()
{
    printf("numero di richieste: %d\n", count);
    exit(0);
}

// --- (Processo P0) ---
int main(int argc, char *argv[])
{
    char id_filiale[DIM_ID_FILIALE],
        data[DIM_DATA], path[DIM_PATH], buf;
    int n, pid, fd;                // n = numero risultati richiesti
    int p1p2[2], p2p3[2], p3p0[2]; // Array di 2 interi per i file descriptor delle 3 pipe ([0]=lettura, [1]=scrittura)

    signal(SIGINT, handler_sigint); // collega SIGINT a handler

    if (argc != 2)
    {
        printf("errore: numero sbagliato di parametri\n");
        exit(1);
    }

    if (argv[1][0] != '/')
    {
        printf("errore: <dir> deve essere un path assoluto\n");
        exit(2);
    }

    if (opendir(argv[1]) == NULL)
    {
        printf("errore: <dir> non esiste\n");
        exit(3);
    }

    // Ciclo infinito per servire le richieste dell'utente una dopo l'altra (fino a Ctrl-C)
    while (1)
    {
        // --- 1. LETTURA INPUT  ---
        printf("inserisci filiale \n");
        scanf("%s", id_filiale);
        printf("inserisci data YYYYMMDD\n");
        scanf("%s", data);
        printf("inserisci il numero di risultati da visualizzare\n ");
        scanf("%d", &n);
        if (n <= 0)
        {
            printf("errore: %d non è un intero positivo\n", n);
            continue;
        }

        // Costruisce il percorso completo del file unendo directory (argv[1]) e nome filiale (es. "/var/dati/Roma.book")
        sprintf(path, "%s/%s.book", argv[1], id_filiale);
        fd = open(path, O_RDONLY);
        if (fd < 0)
        {
            printf("errore: il file %s non esiste\n", path);
            continue;
        }
        close(fd);

        // --- 2. CREAZIONE PIPE P1 -> P2 E PROCESSO P1 ---
        if (pipe(p1p2) < 0) // Crea la pipe p1p2; se restituisce < 0 c'è stato un errore di sistema
        {
            perror("errore creazione p1p2");
            exit(1);
        }

        // Genera il primo processo figlio (P1)
        pid = fork(); // Duplica il processo corrente: restituisce 0 al figlio, il PID del figlio al padre
        if (pid == 0)
        {
            signal(SIGINT, SIG_DFL); // gestione SIGINT

            close(p1p2[0]); // P1 deve solo scrivere, quindi chiude il lato di lettura della pipe
            close(1);       // Chiude lo standard output (file descriptor 1, cioè il terminale)
            dup(p1p2[1]);   // Duplica p1p2[1] nel primo descrittore libero (che è 1): ora stdout punta alla pipe
            close(p1p2[1]); // Chiude il descrittore originale della pipe ormai duplicato su 1

            execlp("grep", "grep", data, path, NULL); //  per filtrare le righe per data e mandarle su stdout (cioè in p1p2)
            perror("P1: execlp");
            exit(6);

            exit(0);
        }

        // --- 3. CREAZIONE PIPE P2 -> P3 E PROCESSO P2 ---
        if (pipe(p2p3) < 0) // Crea la seconda pipe per collegare P2 a P3
        {
            perror("errore creazione p2p3");
            exit(1);
        }

        // Genera il secondo processo figlio (P2)
        pid = fork();
        if (pid == 0)
        {
            signal(SIGINT, SIG_DFL); // gestione SIGINT

            close(p1p2[1]); // P2 deve leggere da p1p2, quindi chiude il lato di scrittura di p1p2
            close(p2p3[0]); // P2 deve scrivere su p2p3, quindi chiude il lato di lettura di p2p3

            close(0);       // Chiude lo standard input (file descriptor 0, cioè la tastiera)
            dup(p1p2[0]);   // Duplica p1p2[0] sul descrittore 0: ora P2 legge dallo stdin i dati inviati da P1
            close(p1p2[0]); // Chiude il descrittore originale di lettura ormai duplicato su 0

            close(1);       // Chiude lo standard output (file descriptor 1)
            dup(p2p3[1]);   // Duplica p2p3[1] sul descrittore 1: ora P2 scrive su stdout verso P3
            close(p2p3[1]); // Chiude il descrittore originale di scrittura ormai duplicato su 1

            execlp("sort", "sort", "-n", NULL); // per ordinare i dati ricevuti da P1 e mandarli a P3
            perror("P2: execlp");
            exit(9);

            exit(0); // Termina P2
        }

        // Il padre P0 non usa la pipe p1p2 (serve solo tra P1 e P2), quindi chiude entrambi i lati
        close(p1p2[0]);
        close(p1p2[1]);

        // --- 4. CREAZIONE PIPE P3 -> P0 E PROCESSO P3 ---
        if (pipe(p3p0) < 0) // Crea la terza pipe per restituire il risultato finale da P3 al padre P0
        {
            perror("errore creazione p3p0");
            exit(1);
        }

        // Genera il terzo processo figlio (P3)
        pid = fork();
        if (pid == 0) // Questo blocco viene eseguito SOLO dal processo figlio P3
        {
            signal(SIGINT, SIG_DFL); // gestione SIGINT

            close(p2p3[1]); // P3 legge da p2p3, quindi chiude il lato di scrittura di p2p3
            close(p3p0[0]); // P3 scrive su p3p0, quindi chiude il lato di lettura di p3p0

            close(0);       // Chiude lo standard input (descrittore 0)
            dup(p2p3[0]);   // Redirige lo stdin sulla lettura di p2p3 (riceve i dati ordinati da P2)
            close(p2p3[0]); // Chiude il descrittore originale ormai duplicato

            close(1);       // Chiude lo standard output (descrittore 1)
            dup(p3p0[1]);   // Redirige lo stdout sulla scrittura di p3p0 (invia il risultato finale a P0)
            close(p3p0[1]); // Chiude il descrittore originale ormai duplicato

            char str_n[10];
            sprintf(str_n, "%d", n);
            execlp("head", "head", "-n", str_n, NULL); //  per prendere le prime N righe e mandarle a P0
            perror("P3: execlp");
            exit(12);

            exit(0);
        }

        // --- 5. PULIZIA PIPE NEL PADRE E LETTURA RISULTATO FINALE ---
        close(p2p3[0]); // P0 non usa p2p3, chiude lettura
        close(p2p3[1]); // P0 non usa p2p3, chiude scrittura
        close(p3p0[1]); // P0 deve solo leggere da p3p0, quindi chiude il lato di scrittura

        // Legge un byte alla volta dalla pipe p3p0 finché P3 non chiude la pipe (read restituisce 0 = EOF)
        while (read(p3p0[0], &buf, 1) > 0)
        {
            write(1, &buf, 1); // Scrive il byte appena letto sullo standard output del padre (descrittore 1 = terminale)
        }
        close(p3p0[0]); // Finita la lettura, chiude anche il lato di lettura di p3p0

        // --- 6. ATTESA TERMINAZIONE DEI FIGLI (evita processi zombie) ---
        wait(NULL);
        wait(NULL);
        wait(NULL);

        count++;
    }
    return 0;
}