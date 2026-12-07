#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

#define DIM_SPETTACOLO 20
#define DIM_PATH 100

static volatile sig_atomic_t count = 0;

void handler(int signo)
{
    printf("n richieste %d\n", count);
    exit(0);
}

int main(int argc, char *argv[])
{
    char nome_spettacolo[DIM_SPETTACOLO],  filepath[DIM_PATH];
    int n, fd;
    int p1p2[2], p2p3[2], p3p0[2];
    int pid1, pid2, pid3;
    char str_n[10];
    char buf;

    if (argc != 2)
    {
        printf("errore num argomenti\n");
        exit(8);
    }
    
    sprintf(filepath, "%s/%s.txt", getenv("HOME"), argv[1]);
    fd = open(filepath, O_RDONLY);
    if (fd < 0)
    {
        perror("errore apertura file teatro");
        exit(2);
    }
    close(fd);
    

    signal(SIGINT, handler);

    while (1)
    {

        printf("inserisci nome spettacolo\n");
        scanf("%s", nome_spettacolo);
        

        printf("Inserisci num spettacoli da trovate (intero)\n");
        scanf("%d", &n);
        if (n == 0)
        {
            printf("n richieste %d\n", count);
            exit(0); // esce
        }
        if (n < 0)
        {
            printf("errore: inserire un intero positivo\n");
            continue;
        }

        if (pipe(p1p2) < 0)
        {
            perror("errore pipe p1p2");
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

            execlp("grep", "grep", nome_spettacolo, filepath, (char *)0);
            perror("grep");
            exit(5);
        }

        if (pipe(p2p3) < 0)
        {
            perror("errore pipe p2p3");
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

            execlp("sort", "sort", "-n", NULL);
            perror("sort");
            exit(6);
        }
        close(p1p2[0]);
        close(p1p2[1]);

        if (pipe(p3p0) < 0)
        {
            perror("errore pipe p3p0");
            exit(3);
        }

        pid3 = fork();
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
            execlp("head", "head", "-n", str_n, (char *)0);
            perror("head");
            exit(7);
        }
        close(p2p3[0]);
        close(p2p3[1]);

        close(p3p0[1]);
        while (read(p3p0[0], &buf, 1) > 0)
        {
            write(1, &buf, 1);
        }
        close(p3p0[0]);

        wait(NULL);
        wait(NULL);
        wait(NULL);

        count++;
    }
    return 0;
}