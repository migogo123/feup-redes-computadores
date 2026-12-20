#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define FTP_PORT    21
#define MAX_LEN     1024

struct url {
    char user[MAX_LEN];
    char password[MAX_LEN];
    char host[MAX_LEN];
    char path[MAX_LEN];
    char filename[MAX_LEN];
    char ip[MAX_LEN];
};

static void fail(const char *phase, const char *msg) {
    fprintf(stderr, "ERRO na fase [%s]: %s\n", phase, msg);
    exit(1);
}


/* parse do URL  */
static void url_decode(char *s) {
    char *out = s;
    while (*s) {
        unsigned int c;
        if (s[0] == '%' && sscanf(s + 1, "%2x", &c) == 1) {
            *out++ = (char) c;
            s += 3;
        } else {
            *out++ = *s++;
        }
    }
    *out = '\0';
}

static int parse_url(const char *input, struct url *u) {
    const char *prefix = "ftp://";
    char buf[MAX_LEN];

    memset(u, 0, sizeof(*u));

    if (strncmp(input, prefix, strlen(prefix)) != 0) return -1;
    if (strlen(input) >= MAX_LEN) return -1;
    strcpy(buf, input + strlen(prefix));

    char *slash = strchr(buf, '/');
    if (slash == NULL || slash[1] == '\0') return -1; 
    *slash = '\0';
    strcpy(u->path, slash + 1);

    char *at = strrchr(buf, '@');
    if (at != NULL) {
        *at = '\0';
        char *colon = strchr(buf, ':');
        if (colon == NULL) return -1;
        *colon = '\0';

        strcpy(u->user, buf);
        strcpy(u->password, colon + 1);
        strcpy(u->host, at + 1);
    } else {

        strcpy(u->user, "anonymous");
        strcpy(u->password, "anonymous");
        strcpy(u->host, buf);
    }
    if (u->host[0] == '\0' || u->user[0] == '\0') return -1;

    url_decode(u->user);
    url_decode(u->password);
    url_decode(u->path);

    char *last = strrchr(u->path, '/');
    strcpy(u->filename, last ? last + 1 : u->path);
    if (u->filename[0] == '\0') return -1;

    return 0;
}


/* DNS (baseado no getIP.c) */
static int get_ip(const char *host, char *ip) {
    struct hostent *h = gethostbyname(host);
    if (h == NULL) return -1;
    strcpy(ip, inet_ntoa(*((struct in_addr *) h->h_addr)));
    return 0;
}


/* abrir uma ligação TCP (baseado no clientTCP.c) */
static int connect_socket(const char *ip, int port) {
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(port);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) return -1;

    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        return -1;
    }
    return sockfd;
}


/* Comunicação na ligação de controlo */
static int read_reply(FILE *ctrl, char *text) {
    char line[MAX_LEN];
    char code[4] = {0};

    do {
        if (fgets(line, sizeof(line), ctrl) == NULL) {
            printf("< [o servidor fechou a ligação de controlo sem responder]\n");
            return -1;
        }
        printf("< %s", line);
        if (code[0] == '\0') strncpy(code, line, 3);
    } while (!(strncmp(line, code, 3) == 0 && line[3] == ' '));

    if (text) strcpy(text, line);
    return atoi(code);
}


static int send_command(int sockfd, FILE *ctrl, const char *cmd, const char *arg, char *text) {
    char msg[MAX_LEN];
    if (arg[0] == '\0')
        snprintf(msg, sizeof(msg), "%s\r\n", cmd);    
    else
        snprintf(msg, sizeof(msg), "%s %s\r\n", cmd, arg);
    printf("> %s %s\n", cmd, strcmp(cmd, "PASS") == 0 ? "****" : arg);

    if (write(sockfd, msg, strlen(msg)) < 0) return -1;
    return read_reply(ctrl, text);
}


/* interpretar o Pasv para ter o ip e a porta */
static int parse_pasv(const char *text, char *ip, int *port) {
    int h1, h2, h3, h4, p1, p2;
    const char *start = strchr(text, '(');
    if (start == NULL) return -1;
    if (sscanf(start, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) return -1;

    sprintf(ip, "%d.%d.%d.%d", h1, h2, h3, h4);
    *port = p1 * 256 + p2;
    return 0;
}


int main(int argc, char *argv[]) {
    struct url u;
    char text[MAX_LEN];
    int code;

    if (argc != 2) {
        fprintf(stderr, "Uso: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return 1;
    }

    /* 1. PARSE */
    if (parse_url(argv[1], &u) != 0)
        fail("parse", "URL inválido. Formato: ftp://[<user>:<password>@]<host>/<url-path>");
    printf("User: %s\nHost: %s\nPath: %s\nFicheiro: %s\n", u.user, u.host, u.path, u.filename);

    /* 2. DNS */
    if (get_ip(u.host, u.ip) != 0)
        fail("dns", "não foi possível resolver o nome do host");
    printf("IP: %s\n\n", u.ip);

    /* 3. CONNECT: ligação de controlo */
    int ctrl_fd = connect_socket(u.ip, FTP_PORT);
    if (ctrl_fd < 0) fail("connect", "não foi possível ligar à porta 21");
    FILE *ctrl = fdopen(ctrl_fd, "r"); 

    if (read_reply(ctrl, text) != 220)
        fail("connect", "o servidor não respondeu 220 (serviço pronto)");

    /* 4. LOGIN */
    code = send_command(ctrl_fd, ctrl, "USER", u.user, text);
    if (code == 331)
        code = send_command(ctrl_fd, ctrl, "PASS", u.password, text);
    if (code < 0)
        fail("login", "o servidor fechou a ligação durante o login");
    if (code != 230)
        fail("login", "utilizador ou password recusados");

    /* 5. PASV */
    if (send_command(ctrl_fd, ctrl, "TYPE", "I", text) != 200)
        fail("pasv", "o servidor recusou o modo binário (TYPE I)");

    if (send_command(ctrl_fd, ctrl, "PASV", "", text) != 227)
        fail("pasv", "o servidor recusou o modo passivo");

    char data_ip[MAX_LEN];
    int data_port;
    if (parse_pasv(text, data_ip, &data_port) != 0)
        fail("pasv", "resposta 227 com formato inesperado");
    printf("Ligação de dados: %s:%d\n", data_ip, data_port);

    /* 6. RETR: ligação de dados*/
    int data_fd = connect_socket(data_ip, data_port);
    if (data_fd < 0) fail("retr", "não foi possível abrir a ligação de dados");

    code = send_command(ctrl_fd, ctrl, "RETR", u.path, text);
    if (code != 150 && code != 125)
        fail("retr", "o servidor recusou o ficheiro (não existe ou sem permissão?)");

    /* 7. transferência: ler o ficheiro até chegar read=0 */
    FILE *out = fopen(u.filename, "wb");
    if (out == NULL) fail("transfer", "não foi possível criar o ficheiro local");

    char buf[MAX_LEN];
    ssize_t n;
    long total = 0;
    while ((n = read(data_fd, buf, sizeof(buf))) > 0) {
        fwrite(buf, 1, n, out);
        total += n;
    }
    fclose(out);
    close(data_fd);
    if (n < 0) fail("transfer", "erro a ler da ligação de dados");

    if (read_reply(ctrl, text) != 226)
        fail("transfer", "o servidor não confirmou o fim da transferência (226)");

    send_command(ctrl_fd, ctrl, "QUIT", "", text);
    fclose(ctrl); 

    printf("\nDownload concluído: %s (%ld bytes)\n", u.filename, total);
    return 0;
}
