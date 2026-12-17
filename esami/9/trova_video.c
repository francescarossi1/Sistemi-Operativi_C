#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

#define DIM_NOME 20
#define DIM_PATH 100
#define DIM_DATA 7

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("richieste %d\n", count);
    exit(0);
}

int main(int argc, char **argv)
{
    char tipoVideo[DIM_NOME], path[DIM_PATH], data[DIM_DATA];
    int pid1, pid2;
    int p1p2[2], p2p0[2];
    int nwrite, nread;
    char buf[1024];

    if (argc != 2)
    {
        printf("errore num argomenti");
        exit(12);
    }

    if (argv[1][0] == '/')
    {
        printf("errore path deve essere relativo");
        exit(13);
    }

    signal(SIGINT, handler);
    while (1)
    {
        printf("insersci nome spettacolo\n");
        scanf("%s", tipoVideo);

        printf("inserisci data YYYYMM\n");
        scanf("%s", data);

        sprintf(path, "%s/%s.txt", argv[1],data);

        if (pipe(p1p2) < 0)
        {
            perror("errore creazione pipe p1p2");
            exit(4);
        }
        pid1 = fork();
        if (pid1 < 0)
        {
            perror("fork p1");
            exit(1);
        }

        if (pid1 == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p1p2[0]);

            close(1);
            dup(p1p2[1]);
            close(p1p2[1]);

            execlp("grep", "grep", tipoVideo, path, (char *)0);
            perror("execlp grep");
            exit(7);
        }
        if (pipe(p2p0) < 0)
        {
            perror("errore creazione pipe p2p3");
            exit(5);
        }
        pid2 = fork();
        if (pid2 < 0)
        {
            perror("fork p2");
            exit(2);
        }
        if (pid2 == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p1p2[1]);

            close(0);
            dup(p1p2[0]);
            close(p1p2[0]);

            close(p2p0[0]);

            close(1);
            dup(p2p0[1]);
            close(p2p0[1]);

            execlp("sort", "sort", "-nr", (char *)0);
            perror("execlp sort");
            exit(8);

            nwrite = write(p2p0[1], buf, strlen(buf) + 1);
            if (nwrite != (int)(strlen(buf) + 1))
            {
                perror("errore write");
                exit(10);
            }
        }

        close(p1p2[0]);
        close(p1p2[1]);

        close(p2p0[1]);

        nread = read(p2p0[0], buf, sizeof(buf) - 1);
        if (nread < 0)
        {
            perror("errore read");
            exit(11);
        }
        buf[nread] = '\0';
        printf("%s", buf);

        close(p2p0[0]);

        wait(NULL);
        wait(NULL);

        count++;
    }
}
