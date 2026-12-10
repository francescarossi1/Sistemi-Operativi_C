#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#define DIM_SALA 128
#define DIM_PATH 256
#define DIM_GIORNO 16

static volatile sig_atomic_t count = 0;

void handler(int s)
{

    printf("Ricevuto interrupt da tastiera; servite %d richieste...\n", count);

    exit(0);
}

int main(int argc, char *argv[])
{
    int fd, pid, p1p2[2], p2p3[2], p3p0[2];

    char sala[DIM_SALA], path[DIM_PATH], giorno[DIM_GIORNO], buffer;

    if (argc != 2)
    {
        printf("errore num argomenti \n");
        exit(1);
    }

    if (argv[1][0] == '/')
    {
        printf("errore deve essere un path relativo \n");
        exit(2);
    }

    signal(SIGINT, handler);

    while (1)
    {
        printf("Inserire il giorno di interesse (MMDD)\n");
        scanf("%s", giorno);

        sprintf(path, "%s/%s.spt", argv[1], giorno);
        fd = open(path, O_RDONLY);
        if (fd < 0)
        {
            printf("errore fd");
            continue;
        }
        close(fd);

        printf("inserisci la sala di interesse");
        scanf("%s", sala);

        if (pipe(p1p2) < 0)
        {
            perror("errore pipe p1p2");
            exit(3);
        }
        pid = fork();

        if (pid < 0)
        {
            perror("errore fork p1");
            exit(5);
        }

        if (pid == 0)
        {
            signal(SIGINT, SIG_DFL);

            close(p1p2[0]);

            close(1);
            dup(p1p2[1]);
            close(p1p2[1]);

            execlp("grep", "grep", sala, path, (char *)0);
            perror("execlp");
            exit(6);
        }

        if (pipe(p2p3) < 0)
        {
            perror("errore pipe p2p3");
            exit(7);
        }
        pid = fork();
        if (pid < 0)
        {
            perror("errore creazione p2 fork");
            exit(8);
        }
        if (pid == 0)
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

            execlp("sort", "sort", "-nr", (char *)0);
            perror("errore execlp sort");
            exit(9);
        }

        close(p1p2[0]);
        close(p1p2[1]);

        if (pipe(p3p0) < 0)
        {
            perror("errore pipe p3p0");
            exit(10);
        }
        pid = fork();
        if (pid < 0)
        {
            perror("errore fork p3");
            exit(11);
        }
       if (pid == 0)
        {
            signal(SIGINT, SIG_DFL);
            close(p2p3[1]);

            close(0);
            dup(p2p3[0]); // CORRETTO: era p2p3[1]
            close(p2p3[0]);

            close(p3p0[0]);

            close(1);
            dup(p3p0[1]);
            close(p3p0[1]);

            execlp("cut", "cut", "-d,", "-f1,2,3", (char *)0); // CORRETTO: aggiunto (char *)0
            perror("execlp cut");
            exit(12);
        }

        close(p2p3[0]);
        close(p2p3[1]);

        close(p3p0[1]);

        while (read(p3p0[0], &buffer, 1) > 0)
        {
            write(1, &buffer, 1);
        }

        wait(NULL);
        wait(NULL);
        wait(NULL);

        count++;
    }
}