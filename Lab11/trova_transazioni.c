#include <stdio.h>
#include <stdlib.h>
#include <sys/fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <string.h>

#define DIM_GIORNO 5
#define DIM_CLIENTE 6
#define DIM_PATH 256

static volatile sig_atomic_t count = 0;

void handler_sigint(int segnale){
    printf("numero di richieste: %d\n", count);
    exit(0);
}

int main(int argc, char *argv[])
{
    int p1p2[2], p2p3[2], pid1, pid2, pid3, n, fd, status;
    char giorno[DIM_GIORNO], path[DIM_PATH], cliente[DIM_CLIENTE], buf;
	DIR* pDir;

    // controllo numero argomenti (2)
    if (argc != 2){
        printf("errore: numero sbagliato di argomenti\n");
        exit(1);
    }

    // controllo che argv[1] sia un path assoluto
    if (argv[1][0] != '/'){
        printf("errore: path assoluto\n");
        exit(2);
    }

    // controllo che argv[1] sia un path esistente
	pDir = opendir(argv[1]);
	if (pDir == NULL){
        printf("errore: path non esistente\n");
        exit(3);
    }
	closedir(pDir);
	
    // imposto gestore SIGINT
    signal(SIGINT, handler_sigint);

    while (1){
        printf("inserire il cliente (XXXXX): ");
        scanf("%s", cliente);

        printf("inserire il giorno (MMDD): ");
        scanf("%s", giorno);

        // controllo che <dir>/<giorno>.tran esista
        sprintf(path, "%s/%s.tran", argv[1], giorno);
		fd = open(path, O_RDONLY);
        if (fd < 0){
            printf("errore: file non esistente\n");
            continue;
        }
		close(fd);

        printf("inserire il numero di risulati da visualizzare: ");
        scanf("%d", &n);

        // creo pipe p1p2
        if (pipe(p1p2) < 0){
            printf("errore: creazione pipe p1p2\n");
            exit(4);
        }

        // creo figlio p1
        pid1 = fork();
        if (pid1 < 0){
            printf("errore: creazione figlio p1\n");
            exit(5);
        }
        if (pid1 == 0){
            // imposto gestore SIGINT di default
            signal(SIGINT, SIG_DFL);

            // chiudo p1p2 in lettura
            close(p1p2[0]);

            // redirezione stdout su pipe p1p2
            close(1);
            dup(p1p2[1]);
            close(p1p2[1]);

            // eseguo comando grep
            execlp("grep", "grep", cliente, path, (char *) 0);
            printf("errore: execlp grep\n");
            exit(6);
        }

        // creo pipe p2p3
        if (pipe(p2p3) < 0){
            printf("errore: creazione pipe p2p3\n");
            exit(7);
        }

        // creo figlio p2
        pid2 = fork();
        if (pid2 < 0){
            printf("errore: creazione figlio p2\n");
            exit(8);
        }
        if (pid2 == 0){
            // imposto gestore SIGINT di default
            signal(SIGINT, SIG_DFL);
			
            // chiudo p1p2 in scrittura
            close(p1p2[1]);

            // redirezione stdin da pipe p1p2
            close(0);
            dup(p1p2[0]);
            close(p1p2[0]);

            // chiudo p2p3 in lettura
            close(p2p3[0]);

            // redirezione stdout su pipe p2p3
            close(1);
            dup(p2p3[1]);
            close(p2p3[1]);

            // eseguo comando sort
            execlp("sort", "sort", "-n", (char *) 0);
            printf("errore: execlp sort\n");
            exit(9);
        }

        // chiusura pipe p1p2
        close(p1p2[0]);
        close(p1p2[1]);

        // creo figlio p3
        pid3 = fork();
        if (pid3 < 0){
            printf("errore: creazione figlio p3\n");
            exit(11);
        }
        if (pid3 == 0){
            char str_n[10];
			
            // imposto gestore SIGINT di default
            signal(SIGINT, SIG_DFL);

            // chiudo p2p3 in scrittura
            close(p2p3[1]);

            // redirezione stdin da pipe p2p3
            close(0);
            dup(p2p3[0]);
            close(p2p3[0]);

            // apro file su cui scrivere
			fd = open("importi_massimi.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
			if (fd < 0){
				printf("errore: impossibile creare file\n");
				exit(12);
			}
			
			// redirezione stdout su file
            close(1);
            dup(fd);
			close(fd);
			
            // eseguo comando tail
            sprintf(str_n, "%d", n);
            execlp("tail", "tail", "-n", str_n, (char *) 0);
            printf("errore: execlp tail\n");
            exit(13);
        }

        // chiusura pipe p2p3
        close(p2p3[0]);
        close(p2p3[1]);

        // attendo figli
        wait(&status);
        wait(&status);
        wait(&status);

        count++;
    }
}