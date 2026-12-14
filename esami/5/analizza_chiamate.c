#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

#define DIM_OPERATORE 20
#define DIM_DATA 5
#define DIM_PATH 100
#define DIM_BUF 1024

static volatile sig_atomic_t count = 0;
void handler(int signo)
{
    printf("richieste %d \n", count);
    exit(0);
}

int main(int argc, char **argv)
{
    char operatore[DIM_OPERATORE], data[DIM_DATA], filepath[DIM_PATH];
    int n, pid1, pid2, pid3, fd;
    int p1p2[2], p2p3[2], p3p0[2];
    char str_n[10];
    char buf[DIM_BUF];

    int nread;

    if (argc != 2)
    {
        printf("errore num argomenti");
        exit(10);
    }

    if (argv[1][0] != '/')
    {
        printf("path deve essere assoluto ");
        exit(11);
    }

    fd = open(argv[1], O_DIRECTORY);
    if (fd < 0)
    {
        printf("errore dir ");
        exit(12);
    }
    close(fd);

    signal(SIGINT, handler);

    while (1)
    {
        printf("inserisci id operatore \n");
        scanf("%s", operatore);

        printf("Inserisci giorno MMDD \n");
        scanf("%s", data);

        printf("quante chiamate vuoi visualizzare? \n");
        scanf("%d", &n);

        sprintf(filepath, "%s/%s.log", argv[1], data);

        fd = open(filepath, O_RDONLY);
        if (fd < 0)
        {
            printf("errore filepath");
            exit(13);
        }
        close(fd);

        if (pipe(p1p2) < 0)
        {
            perror("errore pipe");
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

            execlp("grep", "grep", operatore, filepath, (char *)0);
            perror("execlp grep");
            exit(7);
        }

        if (pipe(p2p3) < 0)
        {
            perror("errore pipe");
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

            execlp("sort", "sort", "-t", ",", "-nr", NULL);
            perror("execlp sort");
            exit(8);
        }

        close(p1p2[0]);
        close(p1p2[1]);

        if (pipe(p3p0) < 0)
        {
            perror("errore pipe");
            exit(6);
        }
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

            close(p3p0[0]);

            close(1);
            dup(p3p0[1]);
            close(p3p0[1]);

            sprintf(str_n, "%d", n);
            execlp("head", "head", "-n", str_n, NULL);
            perror("errore execlp head");
            exit(9);
        }
        close(p2p3[1]);
        close(p2p3[0]);

        close(p3p0[1]);

        while ((nread = read(p3p0[0], buf, sizeof(buf))) > 0)
        {
            write(1, buf, nread);
        }
        close(p3p0[0]);

        count++;

        wait(NULL);
        wait(NULL);
        wait(NULL);
        
    }
}