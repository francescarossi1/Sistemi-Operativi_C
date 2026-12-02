#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

#define DIM_REF 100
#define DIM_RES 1024
#define DIM_FP 200

// segnali
// contatore globale e handler per CTRL-C
static volatile sig_atomic_t count = 0;
void handler(int signal)
{
    printf("numero byte ricevuti: %d \n", count);
    exit(0);
}

int main(int argc, char *argv[])
{
    int pid, status;
    int nread, nwrite;
    int p0p1[2];
    int p0p2[2];
    char ref[DIM_REF], res[DIM_RES]; // refertatore (chi ha refertato il test) : po legge il nome, lo invia a p1 che lo passa a p2 per la grep
                                     // risultati: trovati da grep di p2 inviati a p0

    char filepath[DIM_FP];
    int fd;

    // controllo argomenti
    if (argc != 3)
    {
        printf("errore num paramentri: test_eseguiti <dir> <data> \n");
        exit(1);
    }

    if (argv[1][0] == '/')
    {
        printf("errore <dir> deve essere un path relativo \n");
        exit(2);
    }

    // controllo che dir esista e non sia una dir
    fd = open(argv[1], O_DIRECTORY);
    if (fd < 0)
    {
        perror("p0 open");
        exit(3);
    }
    close(fd);

    // costruisco percorso file
    // argv[1]="dati" e argv[2]="20210419" --> "dati/20210419.txt"
    sprintf(filepath, "%s/%s.txt", argv[1], argv[2]);

    // controllo che file esista
    fd = open(filepath, O_RDONLY);
    if (fd < 0)
    {
        perror("p0 open");
        exit(4);
    }
    close(fd);

    signal(SIGINT, handler); // segnali

    // creo pipe
    if (pipe(p0p1) < 0)
    {
        perror("errore creazione p0p1");
        exit(5);
    }

    if (pipe(p0p2) < 0)
    {
        perror("errore pipe p0p2");
        exit(6);
    }

    // p0
    pid = fork();
    if (pid < 0)
    {
        perror("P0: fork");
        exit(7);
    }
    if (pid == 0)
    {
        // p1
        // legge il nome del refertatore da p0
        // crea il nipote p2

        close(p0p1[1]); // legge perciò chiudo la scrittura

        close(p0p2[0]); // scrive a p2

        signal(SIGINT, SIG_DFL); // segnali MA CON SIG_DFL

        while (1)
        {
            // p1 legge il nome del refertatore inviato da p0
            nread = read(p0p1[0], ref, sizeof(ref) - 1);
            if (nread < 0)
            {
                perror("p1 read");
                exit(8);
            }
            ref[nread] = '\0';

            // p2
            pid = fork();
            if (pid < 0)
            {
                perror("P1: fork");
                exit(9);
            }
            if (pid == 0)
            {
                close(p0p1[0]);

                // redirigo stdout sul lato di scrittura verso p0
                close(1);
                dup(p0p2[1]);
                close(p0p2[1]);

                //  cerca le righe contenenti 'ref' dentro 'filepath' e le manda su stdout pop2
                execlp("grep", "grep", ref, filepath, (char *)0);
                perror("p2 grep");
                exit(10);
            }
            // aspetta la terminazione di p2
            wait(&status);
        }
    }

    close(p0p1[0]); // chiudo lettura
    close(p0p2[1]); // chiudo scrittura

    // p0
    // legge da tastiera e invia a p1
    // legge il risultato da p2 e lo stampa
    while (1)
    {
        printf("Inserire il nome del refertatore \n ");
        scanf("%s", ref);

        // invio la scritta a p1 con p0p1
        nwrite = write(p0p1[1], ref, strlen(ref) + 1);
        if (nwrite != (int)(strlen(ref) + 1))
        {
            perror("p0 write");
            exit(11);
        }

        // legge i risultati da p2
        nread = read(p0p2[0], res, sizeof(res) - 1);
        if (nread < 0)
        {
            perror("p0: read");
            exit(12);
        }
        res[nread] = '\0';
        printf("%s\n", res);

        count += nread; // sommo i byte ricevuti da p2
    }
    return 0;
}