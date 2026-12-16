#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

#define DIM_DATA 9
#define DIM_PATH 100

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("richieste %d \n", count);
    exit(0);
}

int main(int argc, char **argv)
{
    char data[DIM_DATA], filepath[DIM_PATH];
    int  pid1, pid2, pid3;
    int p1p2[2], p2p3[2];
    int giorno, mese, anno;

    if (argc != 3)
    {
        printf("errore numero argomenti\n");
        exit(11);
    }

    if (argv[1][0] == '/')
    {
        printf("errore path deve essere relativo\n");
        exit(12);
    }

    sprintf(filepath, "/var/local/ticket/%s.txt", argv[1]);

    signal(SIGINT, handler);
    while (1)
    {
        printf("inserisci giorno\n");
        scanf("%d", &giorno);

        printf("inserisci mese\n");
        scanf("%d", &mese);

        printf("inserisci anno\n");
        scanf("%d", &anno);

        if (giorno == -1 || mese == -1 || anno == -1)
        {
            printf("richieste %d", count);
            exit(0);
        }

        sprintf(data, "%02d%02d%04d", giorno, mese, anno);


        if (pipe(p1p2) < 0)
        {
            perror("errore creazione pipe p1p2");
            exit(4);
        }
        pid1 = fork();
        if (pid1 < 0)
        {
            perror("errore fork p1");
            exit(1);
        }
        if (pid1 == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p1p2[0]);

            close(1);
            dup(p1p2[1]);
            close(p1p2[1]);

            execlp("grep", "grep", data, filepath, (char *)0);
            perror("errore execlp grep");
            exit(7);
        }

        if (pipe(p2p3) < 0)
        {
            perror("errore creazione pipe p2p3");
            exit(5);
        }
        pid2 = fork();
        if (pid2 < 0)
        {
            perror("errore fork p2");
            exit(2);
        }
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

            execlp("sort", "sort", "-n", (char *)NULL);
            perror("errore execlp sort ");
            exit(8);
        }

        close(p1p2[0]);
        close(p1p2[1]);

        pid3 = fork();
        if (pid3 < 0)
        {
            perror("errore fork p3");
            exit(3);
        }
        if (pid3 == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p2p3[1]);

            close(0);
            dup(p2p3[0]);
            close(p2p3[0]);

            execlp("head", "head", "-n", argv[2], (char *)0);
            perror("execlp head");
            exit(9);
        }

        close(p2p3[0]);
        close(p2p3[1]);

        wait(NULL);
        wait(NULL);
        wait(NULL);

        count++;
    }
}