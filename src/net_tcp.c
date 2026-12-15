/* Cross-platform TCP transport (direct IP play and local testing). Messages are framed: u32 length + payload. */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define SOCK_BAD INVALID_SOCKET
#define closesock closesocket
static int sockWouldBlock(void) { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS; }
static void sockNonBlock(sock_t s) { u_long one = 1; ioctlsocket(s, FIONBIO, &one); }
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
typedef int sock_t;
#define SOCK_BAD (-1)
#define closesock close
static int sockWouldBlock(void) { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS; }
static void sockNonBlock(sock_t s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif

#define TCP_MAXC 16
#define TCP_PORT 27015
typedef struct { sock_t s; int used; uint8_t *rbuf; int rlen, rcap; uint8_t *wbuf; int wlen, wcap; } TcpConn;
static TcpConn TC[TCP_MAXC];
static sock_t tcpListen = SOCK_BAD;
static int tcpInited = 0;
#include <stdint.h>

static void tcpInit(void) {
    if (tcpInited) return;
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
    for (int i = 0; i < TCP_MAXC; i++) TC[i].s = SOCK_BAD;
    tcpInited = 1;
}
static int tcpAdd(sock_t s) {
    for (int i = 0; i < TCP_MAXC; i++) if (!TC[i].used) {
        TC[i].s = s; TC[i].used = 1; TC[i].rlen = 0; TC[i].wlen = 0;
        int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
        sockNonBlock(s); return i;
    }
    closesock(s); return -1;
}
static void tcp_close(int c) {
    if (c < 0 || c >= TCP_MAXC || !TC[c].used) return;
    closesock(TC[c].s); TC[c].s = SOCK_BAD; TC[c].used = 0; TC[c].rlen = TC[c].wlen = 0;
}
static int tcp_host_start(int port) {
    tcpInit();
    if (tcpListen != SOCK_BAD) return 1;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == SOCK_BAD) return 0;
    int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (struct sockaddr *)&a, sizeof a) != 0 || listen(s, 8) != 0) { closesock(s); return 0; }
    sockNonBlock(s); tcpListen = s; return 1;
}
static int tcp_connect(const char *host, int port) {
    tcpInit();
    struct addrinfo hints, *res = 0; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    char ps[16]; snprintf(ps, sizeof ps, "%d", port);
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) return -1;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == SOCK_BAD) { freeaddrinfo(res); return -1; }
    sockNonBlock(s);
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen); freeaddrinfo(res);
    if (r != 0 && !sockWouldBlock()) { closesock(s); return -1; }
    fd_set wf; FD_ZERO(&wf); FD_SET(s, &wf); struct timeval tv = {4, 0};
    if (select((int)s + 1, 0, &wf, 0, &tv) <= 0) { closesock(s); return -1; }
    int err = 0; socklen_t el = sizeof err; getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &el);
    if (err) { closesock(s); return -1; }
    return tcpAdd(s);
}
static int tcpFlush(int c) {
    TcpConn *t = &TC[c];
    while (t->wlen > 0) {
        int n = (int)send(t->s, (const char *)t->wbuf, t->wlen, 0);
        if (n <= 0) { if (n < 0 && sockWouldBlock()) return 1; return 0; }
        memmove(t->wbuf, t->wbuf + n, t->wlen - n); t->wlen -= n;
    }
    return 1;
}
static int tcp_send(int c, const void *d, int n) {
    if (c < 0 || c >= TCP_MAXC || !TC[c].used) return 0;
    TcpConn *t = &TC[c];
    if (t->wlen + n + 4 > t->wcap) {
        int cap = t->wcap ? t->wcap : 65536; while (cap < t->wlen + n + 4) cap *= 2;
        if (cap > 64 * 1024 * 1024) return 0;
        t->wbuf = realloc(t->wbuf, cap); t->wcap = cap;
    }
    uint32_t L = (uint32_t)n; memcpy(t->wbuf + t->wlen, &L, 4); memcpy(t->wbuf + t->wlen + 4, d, n); t->wlen += n + 4;
    return tcpFlush(c);
}
/* returns: >0 message length in buf (from conn *c), 0 nothing, -1 connection *c closed, -2 new connection *c */
static int tcp_poll(int *c, uint8_t *buf, int max) {
    if (!tcpInited) return 0;
    if (tcpListen != SOCK_BAD) {
        struct sockaddr_in a; socklen_t al = sizeof a;
        sock_t s = accept(tcpListen, (struct sockaddr *)&a, &al);
        if (s != SOCK_BAD) { int k = tcpAdd(s); if (k >= 0) { *c = k; return -2; } }
    }
    for (int i = 0; i < TCP_MAXC; i++) {
        TcpConn *t = &TC[i]; if (!t->used) continue;
        if (!tcpFlush(i)) { tcp_close(i); *c = i; return -1; }
        for (;;) {
            if (t->rlen >= 4) {
                uint32_t L; memcpy(&L, t->rbuf, 4);
                if (L > 64 * 1024 * 1024) { tcp_close(i); *c = i; return -1; }
                if (t->rlen >= (int)L + 4) {
                    if ((int)L > max) { tcp_close(i); *c = i; return -1; }
                    memcpy(buf, t->rbuf + 4, L); memmove(t->rbuf, t->rbuf + 4 + L, t->rlen - 4 - L); t->rlen -= 4 + L;
                    *c = i; return (int)L;
                }
            }
            if (t->rcap - t->rlen < 65536) { t->rcap = t->rcap ? t->rcap * 2 : 262144; t->rbuf = realloc(t->rbuf, t->rcap); }
            int n = (int)recv(t->s, (char *)t->rbuf + t->rlen, t->rcap - t->rlen, 0);
            if (n > 0) { t->rlen += n; continue; }
            if (n < 0 && sockWouldBlock()) break;
            tcp_close(i); *c = i; return -1;
        }
    }
    return 0;
}
static void tcp_drain(int ms) {   /* give queued messages a moment to leave before closing */
    for (int k = 0; k < ms / 10; k++) {
        int pending = 0; for (int i = 0; i < TCP_MAXC; i++) if (TC[i].used && TC[i].wlen > 0) { tcpFlush(i); pending |= TC[i].wlen > 0; }
        if (!pending) return;
#ifdef _WIN32
        Sleep(10);
#else
        struct timespec ts = {0, 10000000}; nanosleep(&ts, 0);
#endif
    }
}
static void tcp_shutdown(void) {
    for (int i = 0; i < TCP_MAXC; i++) tcp_close(i);
    if (tcpListen != SOCK_BAD) { closesock(tcpListen); tcpListen = SOCK_BAD; }
}

/* ---------------- server status query (non-blocking, used by the server list) ---------------- */
typedef struct { int state; sock_t s; double t0; int ver, players, maxp, creative, pvp, ded, day; float ping; char name[32]; uint8_t buf[256]; int blen; } SrvQuery;
static void splitHostPort(const char *in, char *host, int hn, int *port) {
    snprintf(host, hn, "%s", in); *port = TCP_PORT;
    char *c = strrchr(host, ':'); if (c && strchr(host, ':') == c) { *c = 0; int p = atoi(c + 1); if (p > 0 && p < 65536) *port = p; }
    char *e = host + strlen(host); while (e > host && (e[-1] == ' ' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
}
static void query_close(SrvQuery *q) { if (q->s != SOCK_BAD && q->s != 0) closesock(q->s); q->s = SOCK_BAD; }
static void query_start(SrvQuery *q, const char *addr, double now) {
    tcpInit(); query_close(q);
    char host[80]; int port; splitHostPort(addr, host, sizeof host, &port);
    q->state = 4; q->t0 = now; q->blen = 0;
    struct addrinfo hints, *res = 0; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    char ps[16]; snprintf(ps, sizeof ps, "%d", port);
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) return;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == SOCK_BAD) { freeaddrinfo(res); return; }
    sockNonBlock(s);
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen); freeaddrinfo(res);
    if (r != 0 && !sockWouldBlock()) { closesock(s); return; }
    q->s = s; q->state = 1;
}
/* state: 0 idle, 1 connecting, 2 waiting for reply, 3 online, 4 offline */
static void query_poll(SrvQuery *q, double now) {
    if (q->state != 1 && q->state != 2) return;
    if (now - q->t0 > 2.5) { query_close(q); q->state = 4; return; }
    if (q->state == 1) {
        fd_set wf; FD_ZERO(&wf); FD_SET(q->s, &wf); struct timeval tv = {0, 0};
        if (select((int)q->s + 1, 0, &wf, 0, &tv) <= 0) return;
        int err = 0; socklen_t el = sizeof err; getsockopt(q->s, SOL_SOCKET, SO_ERROR, (char *)&err, &el);
        if (err) { query_close(q); q->state = 4; return; }
        uint8_t msg[5] = {1, 0, 0, 0, MSG_PING};
        if (send(q->s, (const char *)msg, 5, 0) != 5) { query_close(q); q->state = 4; return; }
        q->state = 2;
    }
    int n = (int)recv(q->s, (char *)q->buf + q->blen, (int)sizeof q->buf - q->blen, 0);
    if (n > 0) q->blen += n;
    else if (!(n < 0 && sockWouldBlock())) { query_close(q); q->state = 4; return; }
    if (q->blen >= 4) {
        uint32_t L; memcpy(&L, q->buf, 4);
        if (L > 200) { query_close(q); q->state = 4; return; }
        if (q->blen >= (int)L + 4) {
            const uint8_t *p = q->buf + 4;
            if (p[0] == MSG_PONG && L >= 43) {
                q->ver = p[1]; memcpy(q->name, p + 2, 32); q->name[31] = 0;
                q->players = p[34]; q->maxp = p[35]; q->creative = p[36]; q->pvp = p[37]; q->ded = p[38]; memcpy(&q->day, p + 39, 4);
                q->ping = (float)((now - q->t0) * 1000); q->state = 3;
            } else q->state = 4;
            query_close(q);
        }
    }
}
