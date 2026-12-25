// TCP Client tictactoe NxN : minimax alpha-beta, estimation, limite de temps


#define _POSIX_C_SOURCE 200809L   

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

// acces aux tableaux 2D dynamiques : t[i][j]
#define elt(t,i,j) (t)[(i)*(N)+(j)]

// une configuration (etat de la grille)
typedef struct tconf {
    char *mat;     // grille NxN
    double score;
    int i,j;       // dernier coup joue
} Conf;

/* Declarations */
void initConf(Conf *c);
void gen_succ(Conf c, char plr, Conf T[], int *n);
double minmax_ab(Conf conf, char mode, int h, double alpha, double beta);
int terminale(Conf c, int *cout);
double estimation(Conf c, char plr);
void machinejoue(char pl, Conf *c);
int isTimeUp(void);

/* Variables globales */
int di[8] = { 0,+1,+1,+1, 0,-1,-1,-1 };
int dj[8] = {+1,+1, 0,-1,-1,-1, 0,+1 };

int tmo = 5;    // temps autorise par coup (envoye par le serveur)
int N = 7;      // taille de la grille
int M = 4;      // longueur de l'alignement gagnant
int HMAX = 20;  // profondeur max (le temps arrete la recherche avant)

struct timespec searchDeadline;  // heure limite de la recherche
int timeLimitReached = 0;

/********************************************************/

int main(int argc, char *argv[])
{
    int client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char ip_serv[40];
    int port_serv = 12345;
    char buf[100];
    char pl_name[40];
    Conf c;
    int i, j, val;
    char pl;   // notre symbole
    char adv;  // symbole adverse

    if (argc > 1)
        HMAX = atoi(argv[1]);
    printf("HMAX = %d\n", HMAX);

    printf("Player name ? : ");
    if (fgets(pl_name, sizeof(pl_name), stdin) == NULL) return 1;
    pl_name[strcspn(pl_name, "\n")] = '\0';

    printf("Server IP addr ? (127.0.0.1) : ");
    if (fgets(ip_serv, sizeof(ip_serv), stdin) == NULL) return 1;
    ip_serv[strcspn(ip_serv, "\n")] = '\0';
    if (strlen(ip_serv) < 7)
        strcpy(ip_serv, "127.0.0.1");

    printf("Server Port Number ? (12345) : ");
    if (fgets(buf, 20, stdin) == NULL) return 1;
    if (strlen(buf) >= 2)
        sscanf(buf, " %d", &port_serv);

    printf("Server : < ip = %s , port = %d > \n\n", ip_serv, port_serv);

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_serv);
    inet_pton(AF_INET, ip_serv, &server_addr.sin_addr);

    client_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (connect(client_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("Connexion au serveur impossible");
        exit(EXIT_FAILURE);
    }

    if (getsockname(client_sock, (struct sockaddr *)&client_addr, &client_addr_len) == -1) {
        perror("getsockname");
        close(client_sock);
        exit(EXIT_FAILURE);
    }
    printf("Client use port number : %d\n", ntohs(client_addr.sin_port));

    send(client_sock, pl_name, strlen(pl_name)+1, 0);
    printf("name sent to server = \"%s\"\n", pl_name);

    // parametres du jeu envoyes par le serveur
    if (recv(client_sock, buf, sizeof(buf), 0) <= 0) return 1;
    sscanf(buf, " %d %d %d %c", &N, &M, &tmo, &pl);
    printf("param received: N=%d, M=%d, tmo=%d, pl=%c\n", N, M, tmo, pl);

    initConf(&c);
    adv = (pl == 'X') ? 'O' : 'X';

    // X commence
    if (pl == 'X') {
        machinejoue(pl, &c);
        sprintf(buf, "%d %d\n", c.i, c.j);
        send(client_sock, buf, strlen(buf)+1, 0);
        printf("my move : %c at %d %d\n", pl, c.i, c.j);
    }

    while (1) {
        // attendre le coup adverse (ou la fin de partie)
        if (recv(client_sock, buf, sizeof(buf), 0) <= 0)
            break;                      // connexion fermee par le serveur

        if (buf[0] == adv) {
            sscanf(buf+5, "%d %d", &i, &j);
            printf("received opponent move: %c at %d %d\n", adv, i, j);
        }
        else {
            sscanf(buf+15, " %d", &val);
            printf("received an end_of_game: gameover cost = %d\n", val);
            break;
        }

        elt(c.mat,i,j) = adv;

        machinejoue(pl, &c);
        if (c.i == -1)
            break;

        sprintf(buf, "%d %d\n", c.i, c.j);
        send(client_sock, buf, strlen(buf)+1, 0);
        printf("my move : %c at %d %d (cost=%5.2f)\n", pl, c.i, c.j, c.score);
    }

    close(client_sock);
    free(c.mat);
    return 0;
}

/* ============================================================
   FONCTION D'EVALUATION
   score positif = bon pour X, score negatif = bon pour O
   ============================================================ */

// note d'une fenetre de M cases
static double evaluateWindow(Conf c, int i, int j, int dr, int dc)
{
    int countX = 0, countO = 0, k, count;
    double weight = 1.0;

    for (k = 0; k < M; k++) {
        char cell = elt(c.mat, i + k*dr, j + k*dc);
        if (cell == 'X') countX++;
        else if (cell == 'O') countO++;
    }

    // fenetre vide ou bloquee
    if ((countX == 0 && countO == 0) || (countX > 0 && countO > 0))
        return 0.0;

    // poids exponentiel : 1, 3, 9, ...
    count = countX + countO;
    for (k = 1; k < count && weight < 1000000.0; k++)
        weight *= 3.0;

    // bonus si la case avant la fenetre est libre
    int r = i - dr, col = j - dc;
    if (r >= 0 && r < N && col >= 0 && col < N && elt(c.mat, r, col) == ' ')
        weight *= 1.5;

    // bonus si la case apres la fenetre est libre
    r = i + M*dr;
    col = j + M*dc;
    if (r >= 0 && r < N && col >= 0 && col < N && elt(c.mat, r, col) == ' ')
        weight *= 1.5;

    return (countX > 0) ? weight : -weight;
}

// note de la grille, toujours strictement entre -1 et 1
double estimation(Conf c, char plr)
{
    int dr[4] = {0, 1, 1, 1};
    int dc[4] = {1, 0, 1, -1};
    double total = 0.0;
    int i, j, d;

    (void)plr;  // evaluation toujours du point de vue de X

    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++)
            for (d = 0; d < 4; d++) {
                int endRow = i + (M-1)*dr[d];
                int endCol = j + (M-1)*dc[d];
                if (endRow >= 0 && endRow < N && endCol >= 0 && endCol < N)
                    total += evaluateWindow(c, i, j, dr[d], dc[d]);
            }

    if (total >= 0.0)
        return total / (1000.0 + total);
    return total / (1000.0 - total);
}

// la partie est-elle finie ? cout = 1 (X gagne), -1 (O gagne), 0 (nul)
int terminale(Conf c, int *cout)
{
    int i, j, a, b, r, k;
    int matchNul = 1;

    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++) {
            if (elt(c.mat,i,j) == ' ') {
                matchNul = 0;
                continue;
            }
            for (k = 0; k < 4; k++) {
                a = i + di[k];
                b = j + dj[k];
                r = 1;
                while (r < M && a >= 0 && a < N && b >= 0 && b < N &&
                       elt(c.mat,a,b) == elt(c.mat,i,j)) {
                    a += di[k];
                    b += dj[k];
                    r++;
                }
                if (r == M) {
                    *cout = (elt(c.mat,i,j) == 'X') ? 1 : -1;
                    return 1;
                }
            }
        }

    if (matchNul) {
        *cout = 0;
        return 1;
    }
    return 0;
}

// le temps de recherche est-il ecoule ?
int isTimeUp(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    if (now.tv_sec > searchDeadline.tv_sec ||
        (now.tv_sec == searchDeadline.tv_sec &&
         now.tv_nsec >= searchDeadline.tv_nsec)) {
        timeLimitReached = 1;
        return 1;
    }
    return 0;
}

// minimax avec elagage alpha-beta et limite de temps
double minmax_ab(Conf conf, char mode, int h, double alpha, double beta)
{
    int n, i, cout;
    double score, score2;
    Conf T[N*N];

    if (terminale(conf, &cout))
        return cout;

    if (h == 0 || isTimeUp())
        return estimation(conf, mode);

    gen_succ(conf, mode, T, &n);
    score = (mode == 'X') ? alpha : beta;

    for (i = 0; i < n; i++) {
        if (mode == 'X') {                       // X maximise
            score2 = minmax_ab(T[i], 'O', h-1, score, beta);
            if (timeLimitReached) break;
            if (score2 > score) score = score2;
            if (score >= beta) break;            // coupe beta
        }
        else {                                   // O minimise
            score2 = minmax_ab(T[i], 'X', h-1, alpha, score);
            if (timeLimitReached) break;
            if (score2 < score) score = score2;
            if (score <= alpha) break;           // coupe alpha
        }
    }

    for (i = 0; i < n; i++)
        free(T[i].mat);

    return score;
}

// choisir le meilleur coup (approfondissement iteratif)
void machinejoue(char pl, Conf *c)
{
    int k, n, depth;
    int bestIndex = 0;
    double bestScore = 0.0;
    char adv = (pl == 'X') ? 'O' : 'X';
    double perte = (pl == 'X') ? -1.0 : 1.0;
    Conf T[N*N];
    struct timespec now;

    c->i = -1;
    c->j = -1;

    gen_succ(*c, pl, T, &n);
    if (n == 0)
        return;

    // heure limite = maintenant + tmo - 0.2 s
    double budget = tmo - 0.2;
    if (budget <= 0) budget = 0.01;

    clock_gettime(CLOCK_MONOTONIC, &now);
    searchDeadline.tv_sec = now.tv_sec + (time_t)budget;
    searchDeadline.tv_nsec = now.tv_nsec + (long)((budget - (long)budget) * 1e9);
    if (searchDeadline.tv_nsec >= 1000000000L) {
        searchDeadline.tv_sec++;
        searchDeadline.tv_nsec -= 1000000000L;
    }
    timeLimitReached = 0;

    for (depth = 1; depth <= HMAX && depth <= n; depth++) {
        double alpha = -2.0, beta = 2.0;
        double current = (pl == 'X') ? -2.0 : 2.0;
        int currentIndex = 0;

        for (k = 0; k < n; k++) {
            if (isTimeUp()) break;

            double val = minmax_ab(T[k], adv, depth-1, alpha, beta);
            if (timeLimitReached) break;

            if ((pl == 'X' && val > current) || (pl == 'O' && val < current)) {
                current = val;
                currentIndex = k;
            }
            if (pl == 'X' && val > alpha) alpha = val;
            if (pl == 'O' && val < beta)  beta = val;
        }

        if (timeLimitReached) break;   // profondeur incomplete : ignoree

        if (current == perte) break;   // defaite prevue : garder le coup d'avant

        bestIndex = currentIndex;
        bestScore = current;

        if (current == -perte) break;  // victoire trouvee
    }

    memcpy(c->mat, T[bestIndex].mat, N*N);
    c->i = T[bestIndex].i;
    c->j = T[bestIndex].j;
    c->score = bestScore;

    for (k = 0; k < n; k++)
        free(T[k].mat);
}

void initConf(Conf *c)
{
    c->mat = malloc(N*N);
    memset(c->mat, ' ', N*N);
    c->score = 0;
    c->i = -1;
    c->j = -1;
}

// generer tous les coups possibles du joueur plr
void gen_succ(Conf c, char plr, Conf T[], int *n)
{
    int i, j;

    *n = 0;
    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++)
            if (elt(c.mat,i,j) == ' ') {
                T[*n].mat = malloc(N*N);
                if (T[*n].mat == NULL) continue;
                memcpy(T[*n].mat, c.mat, N*N);
                elt(T[*n].mat,i,j) = plr;
                T[*n].i = i;
                T[*n].j = j;
                T[*n].score = 0;
                (*n)++;
            }
}