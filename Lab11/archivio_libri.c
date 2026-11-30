#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>

static volatile sig_atomic_t count = 0;

void handler_count() {
	printf("handler_count: numero di richieste servite: %d\n", count);
	exit(0);
}

void handler_start() {
	printf("handler_start\n");
}

int main(int argc, char **argv) {
	char cognome[100], genere[100], path[200], nrisstr[100];
	int fd, p1p2[2], pid1, pid2, nris, status;

	if (argc != 2) {
		printf("errore: numero argomenti\n");
		exit(1);
	}
	
	// TODO verificare che la directory sia assoluta 
	// e che sia possibile accedervi

	signal(SIGINT, handler_count);

	while (1) {
		printf("inserire il cognome dell'autore di interesse: \n");
		scanf("%s", cognome);
		if (strcmp(cognome, "fine") == 0) {
			break;
		}

		printf("inserire il genere di interesse: \n");
		scanf("%s", genere);
		if (strcmp(genere, "fine") == 0) {
			break;
		}

		sprintf(path, "%s/%s.txt", argv[1], genere);
		fd = open(path, O_RDONLY);
		if (fd < 0) {
			perror("open");
			continue;
		}
		close(fd);

		printf("inserire il numero di risultati da visualizzare: \n");
		scanf("%d", &nris);
		if (nris <= 0) {
			printf("errore: numero risultati deve essere intero positivo\n");
			continue;
		}

		if (pipe(p1p2) < 0) {
			perror("pipe");
			exit(1);
		}

		pid1 = fork();
		if (pid1 < 0) {
			perror("fork");
			exit(1);
		}
		if (pid1 == 0) {
			signal(SIGINT, SIG_DFL);
			signal(SIGUSR1, handler_start);

			pause();

			close(p1p2[0]);

			close(1);
			dup(p1p2[1]);
			close(p1p2[1]);

			execlp("grep", "grep", cognome, path, NULL);
			perror("execlp");
			exit(2);
		}

		pid2 = fork();
		if (pid2 < 0) {
			perror("fork");
			exit(3);
		}
		if (pid2 == 0) {
			signal(SIGINT, SIG_DFL);

			close(p1p2[1]);

			close(0);
			dup(p1p2[0]);
			close(p1p2[0]);

			sprintf(nrisstr, "%d", nris);
			execlp("head", "head", "-n", nrisstr, NULL);
			perror("execlp");
			exit(4);
		}

		close(p1p2[0]);
		close(p1p2[1]);

		sleep(1); // invocare la kill dopo che P1 ha invocato la pause
		kill(pid1, SIGUSR1);

		wait(&status);
		wait(&status);
		
		count++;
	}

	printf("numero di richieste servite: %d\n", count);
}
