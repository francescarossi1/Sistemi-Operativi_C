#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dirent.h>

#define DIM_MATRICOLA 20
#define DIM_DATA 5
#define DIM_PATH 100

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("numero di richieste  %d\n", count);
    exit(0);
}

int main(int argc, char *argv[])
{
    int pid1, pid2, pid3;
    int n, fd;
    int p1p2[2], p2p3[2];

    char matricola[DIM_MATRICOLA], data[DIM_DATA], filepath[DIM_PATH];
    char str_n[10]; // per estrarre le utilme n righe (le piu recenti)

    if (argc != 2)
    {
        printf("errore numero argomenti");
        exit(13);
    }

    if (argv[1][0] == '/')
    {
        printf("errore deve essere un path relativo");
        exit(14);
    }

    if (opendir(argv[1]) == NULL)
    {
        printf("errore apertura directory");
        exit(15);
    }

    signal(SIGINT, handler);

    while (1)
    {
        printf("Inserire matricola: ");
        scanf("%s", matricola);

        printf("Inserire giorno (MMDD): ");
        scanf("%s", data);

        sprintf(filepath, "%s/%s.log", argv[1], data);
        fd = open(filepath, O_RDONLY);
        if (fd < 0)
        {
            printf("errore: file %s non esistente\n", filepath);
            continue; // Torna a chiedere senza uscire dal programma
        }
        close(fd);

        printf("Inserire numero N di timbrature: ");
        scanf("%d", &n);
        if (n <= 0)
        {
            printf("errore: N deve essere > 0\n");
            continue;
        }

        if (pipe(p1p2) < 0)
        {
            perror("errore p1p2");
            exit(1);
        }

        pid1 = fork();
        if (pid1 == 0)
        {
            signal(SIGINT, SIG_DFL);

            close(p1p2[0]);

            close(1);
            dup(p1p2[1]);
            close(p1p2[1]);

            execlp("grep", "grep", matricola, filepath, (char *)0);
            printf("errore execlp");
            exit(3);
        }

        if (pipe(p2p3) < 0)
        {
            perror("errore p2p3");
            exit(2);
        }

        pid2 = fork();
        if (pid2 == 0)
        {
            signal(SIGINT, SIG_DFL);

            close(p1p2[1]);

            close(0);
            dup(p1p2[0]);
            close(p1p2[0]);

            close(p2p3[0]);

            close(1);
            dup(p2p3[1]);
            close(p2p3[1]);

            execlp("sort", "sort", "-n", (char *)0);
            printf("errore execlp sort");
            exit(6);
        }

        close(p1p2[0]);
        close(p1p2[1]);

        pid3 = fork();
        if (pid3 == 0)
        {
            signal(SIGINT, SIG_DFL);

            close(p2p3[1]);

            close(0);
            dup(p2p3[0]);
            close(p2p3[0]);

            close(1); // libero stdout
            open("ultime_presenze.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);

            sprintf(str_n, "%d", n); // conversione stringa
            execlp("tail", "tail", "-n", str_n, (char *)0);
            printf("errore execlp");
            exit(12);
        }

        close(p2p3[0]);
        close(p2p3[1]);

        wait(NULL);
        wait(NULL);
        wait(NULL);

        count++;
    }
}