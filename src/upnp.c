/* ================= UPnP: open the game port on the home router automatically (6.4.4) =================
   Most home routers accept this; then friends can join with the public IP, no VPN and no router settings. */
static int upnpOK = 0; static char upnpExtIP[64], upnpCtrl[256], upnpSvc[96], upnpHost[64]; static int upnpPort = 0, upnpHostPort = 80;
static void upTimeouts(sock_t s, int ms) {
#ifdef _WIN32
    DWORD to = ms; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&to, sizeof to);
#else
    struct timeval to = {ms / 1000, (ms % 1000) * 1000}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&to, sizeof to);
#endif
}
/* "http://192.168.1.1:5000/rootDesc.xml" -> host, port, path */
static int upParseUrl(const char *url, char *host, int hmax, int *port, char *path, int pmax) {
    if (strncmp(url, "http://", 7)) return 0;
    const char *h = url + 7, *slash = strchr(h, '/'), *colon = strchr(h, ':');
    if (!slash) slash = h + strlen(h);
    int hl = (int)((colon && colon < slash ? colon : slash) - h); if (hl <= 0 || hl >= hmax) return 0;
    memcpy(host, h, hl); host[hl] = 0; *port = colon && colon < slash ? atoi(colon + 1) : 80;
    snprintf(path, pmax, "%s", *slash ? slash : "/"); return 1;
}
static int upHttp(const char *host, int port, const char *req, char *out, int max) {
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &a.sin_addr) != 1) return 0;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == SOCK_BAD) return 0;
    upTimeouts(s, 3000);
    if (connect(s, (struct sockaddr *)&a, sizeof a) != 0) { closesock(s); return 0; }
    send(s, req, (int)strlen(req), 0);
    int n = 0, r; while (n < max - 1 && (r = (int)recv(s, out + n, max - 1 - n, 0)) > 0) n += r;
    out[n] = 0; closesock(s); return n > 0;
}
static int upTag(const char *xml, const char *tag, char *out, int max) {
    char o[64]; snprintf(o, sizeof o, "<%s>", tag); const char *p = strstr(xml, o); if (!p) return 0; p += strlen(o);
    const char *e = strstr(p, "</"); if (!e) return 0; int l = (int)(e - p); if (l >= max) l = max - 1; memcpy(out, p, l); out[l] = 0; return 1;
}
static int upSoap(const char *action, const char *args, char *resp, int rmax) {
    char body[1400], req[2400];
    snprintf(body, sizeof body, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
             "<s:Body><u:%s xmlns:u=\"%s\">%s</u:%s></s:Body></s:Envelope>", action, upnpSvc, args, action);
    snprintf(req, sizeof req, "POST %s HTTP/1.1\r\nHost: %s:%d\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"%s#%s\"\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
             upnpCtrl, upnpHost, upnpHostPort, upnpSvc, action, (int)strlen(body), body);
    if (!upHttp(upnpHost, upnpHostPort, req, resp, rmax)) return 0;
    return strstr(resp, " 200 ") != NULL;
}
/* find the router, ask it to forward the port to this computer; returns 1 when the router agreed */
static int upnpOpen(int port, char *why, int wmax) {
    tcpInit();
    snprintf(why, wmax, "router nie odpowiada na UPnP");
    sock_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s == SOCK_BAD) return 0;
    upTimeouts(s, 1500);
    struct sockaddr_in m; memset(&m, 0, sizeof m); m.sin_family = AF_INET; m.sin_port = htons(1900); inet_pton(AF_INET, "239.255.255.250", &m.sin_addr);
    const char *ST[2] = {"urn:schemas-upnp-org:device:InternetGatewayDevice:1", "urn:schemas-upnp-org:service:WANIPConnection:1"};
    char loc[256] = "";
    for (int tries = 0; tries < 3 && !loc[0]; tries++) {
        char q[300]; snprintf(q, sizeof q, "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: %s\r\n\r\n", ST[tries & 1]);
        sendto(s, q, (int)strlen(q), 0, (struct sockaddr *)&m, sizeof m);
        char buf[1500];
        for (int k = 0; k < 6; k++) {
            int n = (int)recvfrom(s, buf, sizeof buf - 1, 0, NULL, NULL); if (n <= 0) break; buf[n] = 0;
            char *l = strstr(buf, "LOCATION:"); if (!l) l = strstr(buf, "Location:"); if (!l) l = strstr(buf, "location:");
            if (l) { l += 9; while (*l == ' ') l++; int e = (int)strcspn(l, "\r\n"); if (e < (int)sizeof loc) { memcpy(loc, l, e); loc[e] = 0; } break; }
        }
    }
    closesock(s);
    if (!loc[0]) return 0;
    char path[200]; if (!upParseUrl(loc, upnpHost, sizeof upnpHost, &upnpHostPort, path, sizeof path)) return 0;
    static char xml[24000]; char req[400];
    snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n\r\n", path, upnpHost, upnpHostPort);
    if (!upHttp(upnpHost, upnpHostPort, req, xml, sizeof xml)) return 0;
    const char *svc[2] = {"urn:schemas-upnp-org:service:WANIPConnection:1", "urn:schemas-upnp-org:service:WANPPPConnection:1"};
    upnpCtrl[0] = 0;
    for (int k = 0; k < 2 && !upnpCtrl[0]; k++) {
        const char *p = strstr(xml, svc[k]); if (!p) continue;
        snprintf(upnpSvc, sizeof upnpSvc, "%s", svc[k]);
        char c[256]; if (!upTag(p, "controlURL", c, sizeof c)) continue;
        if (!strncmp(c, "http://", 7)) { char h2[64]; int p2; upParseUrl(c, h2, sizeof h2, &p2, upnpCtrl, sizeof upnpCtrl); }
        else snprintf(upnpCtrl, sizeof upnpCtrl, "%s%s", c[0] == '/' ? "" : "/", c);
    }
    if (!upnpCtrl[0]) { snprintf(why, wmax, "router nie obsługuje przekierowań UPnP"); return 0; }
    /* our address on the home network, as the router sees it */
    char me[64] = "";
    { sock_t u = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); struct sockaddr_in r; memset(&r, 0, sizeof r); r.sin_family = AF_INET; r.sin_port = htons((uint16_t)upnpHostPort); inet_pton(AF_INET, upnpHost, &r.sin_addr);
      if (u != SOCK_BAD) { if (connect(u, (struct sockaddr *)&r, sizeof r) == 0) { struct sockaddr_in a; socklen_t al = sizeof a; if (getsockname(u, (struct sockaddr *)&a, &al) == 0) inet_ntop(AF_INET, &a.sin_addr, me, sizeof me); } closesock(u); } }
    if (!me[0]) { snprintf(why, wmax, "nie znam swojego adresu w sieci"); return 0; }
    static char resp[6000]; char args[700];
    snprintf(args, sizeof args, "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>TCP</NewProtocol><NewInternalPort>%d</NewInternalPort>"
             "<NewInternalClient>%s</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Deepwild</NewPortMappingDescription><NewLeaseDuration>0</NewLeaseDuration>", port, port, me);
    if (!upSoap("AddPortMapping", args, resp, sizeof resp)) {
        if (strstr(resp, "718")) snprintf(why, wmax, "port %d jest już zajęty w routerze przez inny komputer", port);
        else snprintf(why, wmax, "router odmówił otwarcia portu (włącz UPnP w ustawieniach routera)");
        return 0;
    }
    upnpPort = port;
    if (upSoap("GetExternalIPAddress", "", resp, sizeof resp)) upTag(resp, "NewExternalIPAddress", upnpExtIP, sizeof upnpExtIP);
    upnpOK = 1; why[0] = 0;
    return 1;
}
static void upnpClose(void) {
    if (!upnpOK) return;
    char args[300], resp[2000]; snprintf(args, sizeof args, "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>TCP</NewProtocol>", upnpPort);
    upSoap("DeletePortMapping", args, resp, sizeof resp); upnpOK = 0;
}
/* a public IP the router reports that differs from what the internet sees means a provider-level NAT (CGNAT) - then nothing on the router helps */
static int upnpCgnat(const char *publicIP) {
    if (!upnpExtIP[0] || !publicIP || !publicIP[0]) return 0;
    if (!strncmp(upnpExtIP, "10.", 3) || !strncmp(upnpExtIP, "100.", 4) || !strncmp(upnpExtIP, "192.168.", 8) || !strncmp(upnpExtIP, "172.", 4)) return 1;
    return strcmp(upnpExtIP, publicIP) != 0;
}
