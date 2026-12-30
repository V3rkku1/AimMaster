// Playing over the internet without touching the router: the host stays in touch with a small service (service/worker.js), friends join with a six-letter party code
// and both sides open their routers toward each other. The game itself runs directly between the players. Included by server.h.
// Skipped: a relay. Two players behind routers that change the port for every address (some mobile networks) can not reach each other; then somebody else hosts.
#define HUB_HOST "" // host name of the service once it is online. Empty: codes are addresses again and the list shows your own network
static char hubHost[80], stunHost[80];
static struct { char code[8], join[8]; unsigned stunIp, ip; int stunPort, port, np, asked; float stunT, askT, listT; struct { unsigned ip; int port; float t; } to[8]; } hub; // code: ours. join: the one we want in. ip, port: how the internet sees our socket. to: who we try to reach
#define ONHUB (*hubHost)
int hub_ask(int i, const char *host, const char *path), hub_answer(int i, char *out, int cap);

static void hub_init(void) { // AIM_HUB: "service address of the internet's view", for tests and your own service
    const char *e = getenv("AIM_HUB");
    if (!e || sscanf(e, "%79s %79s", hubHost, stunHost) < 1) snprintf(hubHost, sizeof hubHost, "%s", HUB_HOST);
    if (!*stunHost) strcpy(stunHost, "stun.cloudflare.com:3478");
}
static int room_code(const char *s, char out[8]) { // a party code somewhere in the text: six letters or digits, the last one checks the others
    for (int n; *s; s += n) {
        char c[8] = "";
        int k = 0, digit = 0;
        unsigned v = 0;
        n = (int)strcspn(s, " \t\r\n:,.!");
        for (int i = 0; i < n && k < 7; i++) {
            if (s[i] == '-') continue;
            int a = toupper((unsigned char)s[i]);
            const char *p = strchr(B32, a == 'O' ? '0' : a == 'I' || a == 'L' ? '1' : a);
            if (!p) { k = 7; break; }
            c[k++] = *p, digit |= p - B32 < 10, v = v << 5 | (unsigned)(p - B32);
        }
        if (k == 6 && digit) { unsigned h = v >> 5; if (((h ^ h >> 5 ^ h >> 10 ^ h >> 15 ^ h >> 20) & 31) == (v & 31)) return strcpy(out, c), 1; }
        n += !n;
    }
    return 0;
}
static int stun_read(const unsigned char *b, int n) { // the answer to stun_ask: the address and port our packets come from
    static const unsigned char K[4] = {0x21, 0x12, 0xA4, 0x42};
    if (n < 20 || b[0] != 1 || b[1] != 1 || memcmp(b + 4, K, 4)) return 0;
    for (int i = 20; i + 4 <= n; i += 4 + ((b[i + 2] << 8 | b[i + 3]) + 3) / 4 * 4) {
        if (b[i] || b[i + 1] != 0x20 || i + 12 > n || b[i + 5] != 1) continue;
        unsigned char a[4];
        for (int k = 0; k < 4; k++) a[k] = b[i + 8 + k] ^ K[k];
        return memcpy(&hub.ip, a, 4), hub.port = (b[i + 6] << 8 | b[i + 7]) ^ 0x2112, 1;
    }
    return 0;
}
static void hub_to(const char *l, float now) { // "J 1.2.3.4 5000" or "H 1.2.3.4 5000"
    char a[32];
    int port, k = 0;
    unsigned ip;
    if (sscanf(l + 1, "%31s %d", a, &port) != 2 || strspn(a, "0123456789.") != strlen(a) || port < 1 || port > 65535 || net_resolve(a, port, &ip, &port)) return;
    while (k < hub.np && (hub.to[k].ip != ip || hub.to[k].port != port)) k++;
    if (k == hub.np) k < 8 ? hub.np++ : (k = (int)(now * 60) % 8);
    hub.to[k].ip = ip, hub.to[k].port = port, hub.to[k].t = now;
}
static void hub_list(const char *t, float now) { // the parties open to everybody
    for (; *t; t += strcspn(t, "\n"), t += *t == '\n') {
        Info p = {MAGIC, 'I'};
        char code[8], c2[8];
        int v[9], at = 0, k = 0;
        if (*t != 'S' || sscanf(t, "S %7s %d %d %d %d %d %d %d %d %d %n", code, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, &at) < 10 || !at || !room_code(code, c2)) continue;
        if (v[0] > 1 || v[1] >= NKIND || v[2] > DUEL || v[4] > NPL || !strcmp(c2, hub.code)) continue;
        p.style = v[0], p.kind = v[1], p.map = v[2], p.n = v[3], p.max = v[4], p.size[0] = v[5], p.size[1] = v[6], p.lock = v[7], p.phase = v[8];
        snprintf(p.name, sizeof p.name, "%.*s", (int)strcspn(t + at, "\n"), t + at), clean(p.name, sizeof p.name);
        while (k < nsrv && strcmp(srvs[k].code, c2)) k++;
        if (k == nsrv && nsrv < 32) memset(&srvs[nsrv++], 0, sizeof *srvs);
        if (k < nsrv) strcpy(srvs[k].code, c2), srvs[k].seen = now + 5, srvs[k].i = p;
    }
}
static void hub_look(float now) { if (ONHUB && now > hub.listT && hub_ask(1, hubHost, "/list")) hub.listT = now + 5; }
static const char *hub_tick(float now) { // every frame. Returns why joining failed
    char b[4096], q[512], lan[40];
    int r;
    if (!ONHUB) return NULL;
    if ((r = hub_answer(1, b, sizeof b)) && !(netOn && !netHost)) { if (r > 0) hub_list(b, now); }
    else if (r > 0 && *hub.join) {
        if (*b == 'N') return "Nobody has a party with that code right now";
        for (char *l = b; *l; l += strcspn(l, "\n"), l += *l == '\n') if (*l == 'H') hub_to(l, now + 99);
    } else if (r < 0 && *hub.join) hub.asked = 0;
    if ((r = hub_answer(0, b, sizeof b)) && netOn && netHost) {
        if (r < 0) *hub.code = 0, hub.askT = now + 5; // not there: codes are addresses until it is back
        else if (*b == 'X') S.key[0] = 0, hub.askT = now;
        else for (char *l = b; *l; l += strcspn(l, "\n"), l += *l == '\n') if (*l == 'C') room_code(l + 1, hub.code); else if (*l == 'J') hub_to(l, now);
    }
    if (hub_answer(2, b, sizeof b) > 0) net_resolve(b, 3478, &hub.stunIp, &hub.stunPort);
    if (!netOn || (!netHost && !*hub.join)) return NULL;
    if (now > hub.stunT) { // also keeps our side of the router open
        static const unsigned char Q[20] = {0, 1, 0, 0, 0x21, 0x12, 0xA4, 0x42, 'A', 'i', 'm', 'M', 'a', 's', 't', 'e', 'r'};
        hub.stunT = now + (hub.port ? 15 : 0.5f);
        if (hub.stunIp) net_send(Q, sizeof Q, hub.stunIp, hub.stunPort); else hub_ask(2, stunHost, "");
    }
    int known = hub.port || now - net.openT > 2;
    snprintf(lan, sizeof lan, "%s", net_lan_ip());
    if (netHost && known && now >= hub.askT) {
        if (!S.key[0]) S.key[0] = GetRandomValue(1, 0x7ffffffe), S.key[1] = GetRandomValue(1, 0x7ffffffe) ^ (int)time(NULL), save_settings();
        int n = snprintf(q, sizeof q, "/host?k=%08x%08x&p=%d&u=%d&l=%s:%d&o=%d&style=%d&kind=%d&map=%d&n=%d&max=%d&a=%d&b=%d&lock=%d&phase=%d&name=", (unsigned)S.key[0], (unsigned)S.key[1], hub.port, *upnp_ip() != 0, lan, NET_PORT, S.srvOpen, S.style, net.kind, S.siteMap, net_count(), net.max, net.size[0], net.size[1], !!net.pass, net.phase);
        for (const char *c = net.name; *c; c++) n += snprintf(q + n, sizeof q - n, isalnum((unsigned char)*c) ? "%c" : "%%%02X", (unsigned char)*c);
        hub_ask(0, hubHost, q); // it answers when somebody wants in, or after ten seconds
    }
    if (!netHost && !hub.asked && known) hub.asked = hub_ask(1, hubHost, TextFormat("/join?c=%s&p=%d&l=%s:%d", hub.join, hub.port, lan, net_port()));
    return NULL;
}
static void hub_knock(float now) { // toward everybody we were told about: opens our router for them
    static float t;
    if (now < t || net.ip) return;
    t = now + 0.12f;
    for (int i = 0; i < hub.np; i++) {
        if (now - hub.to[i].t > 8) continue;
        Info q = {MAGIC, 'Q', .t = now};
        Note n = {MAGIC, 'P', 0};
        netHost ? net_send(&n, sizeof n, hub.to[i].ip, hub.to[i].port) : net_send(&q, sizeof q, hub.to[i].ip, hub.to[i].port);
    }
}
