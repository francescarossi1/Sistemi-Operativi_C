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

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("richieste %d\n", count);
    exit(0);
}

int main(int argc, char **argv)
{
    char nomeTeatro[DIM_NOME], path[DIM_PATH], str_n[10];
    int n, pid1, pid2, pid3;
    int p1p2[2], p2p3[2], p3p0[2];
    int nwrite, nread;
    char buf[1024];

    if (argc != 2)
    {
        printf("errore num argomenti");
        exit(12);
    }

    sprintf(path, "%s.txt", argv[1]);

    signal(SIGINT, handler);
    while (1)
    {
        printf("insersci nome spettacolo\n");
        scanf("%s", nomeTeatro);

        printf("inserisci n \n");
        scanf("%d", &n);

        if (n == 0)
        {
            printf("richieste %d\n", count);
            exit(0);
        }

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

            execlp("grep", "grep", nomeTeatro, path, (char *)0);
            perror("execlp grep");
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

            close(p2p3[0]);

            close(1);
            dup(p2p3[1]);
            close(p2p3[1]);

            execlp("sort", "sort", "-n", (char *)0);
            perror("execlp sort");
            exit(8);
        }

        close(p1p2[0]);
        close(p1p2[1]);

        if (pipe(p3p0) < 0)
        {
            perror("errore creazione pipe p3p0");
            exit(6);
        }
        pid3 = fork();
        if (pid3 < 0)
        {
            perror("fork p3");
            exit(3);
        }
        if (pid3 == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p2p3[1]);

            close(0);
            dup(p2p3[0]);
            close(p2p3[0]);

            sprintf(str_n, "%d", n);
            execlp("head", "head", "-n", str_n, NULL);
            perror("errore head ");
            exit(9);

            close(p3p0[0]);

            close(1);
            dup(p3p0[1]);
            close(p3p0[1]);

            nwrite = write(p3p0[1], buf, strlen(buf) + 1);
            if (nwrite != (int)(strlen(buf) + 1))
            {
                perror("errore write");
                exit(10);
            }
        }
        close(p2p3[0]);
        close(p2p3[1]);

        close(p3p0[1]);

        // non ridirigere
        nread = read(p3p0[0], buf, sizeof(buf) - 1);
        if (nread < 0)
        {
            perror("errore read");
            exit(11);
        }
        buf[nread] = '\0';
        printf("%s", buf);

        close(p3p0[0]);

        wait(NULL);
        wait(NULL);
        wait(NULL);
        count++;
    }
}