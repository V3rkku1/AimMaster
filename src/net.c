// The network under server.h: one UDP socket, plus UPnP (IGD) port mapping so friends can join over the internet.
// Own file because winsock/windows headers clash with raylib names. No library: SSDP + SOAP by hand. Also the system media lookup (bottom).
#ifdef _WIN32
#define _WIN32_WINNT 0x0601 // inet_ntop
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <urlmon.h>
#include <direct.h>
typedef int socklen_t;
#define CLOSESOCK closesocket
static void nap(int ms) { Sleep(ms); }
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <unistd.h>
#define CLOSESOCK close
static void nap(int ms) { usleep(ms * 1000); }
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

int file_swap(const char *from, const char *to) { // `from` takes the place of `to` in one step: there is never a moment without the file
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING);
#else
    return !rename(from, to);
#endif
}
static int us = -1, started;

static void timeouts(int s, int ms) {
#ifdef _WIN32
    DWORD t = ms;
#else
    struct timeval t = {ms / 1000, ms % 1000 * 1000};
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&t, sizeof t), setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&t, sizeof t);
}
static void startup(void) {
#ifdef _WIN32
    if (!started) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); }
#endif
    started = 1;
}
static int resolve(const char *host, int port, struct sockaddr_in *out) {
    struct addrinfo hints = {0}, *r;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host, NULL, &hints, &r)) return -1;
    *out = *(struct sockaddr_in *)r->ai_addr, out->sin_port = htons((unsigned short)port);
    freeaddrinfo(r);
    return 0;
}

// One UDP socket for everything: hosting (port 27015) or playing and looking for servers (port 0: any). 0 on success. Addresses: IPv4 in network order.
int net_open(int port) {
    startup();
    if (us >= 0) CLOSESOCK(us);
    us = (int)socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET, a.sin_port = htons((unsigned short)port), a.sin_addr.s_addr = INADDR_ANY;
    int yes = 1;
    if (us < 0 || bind(us, (struct sockaddr *)&a, sizeof a)) { if (us >= 0) CLOSESOCK(us); us = -1; return -1; }
    setsockopt(us, SOL_SOCKET, SO_BROADCAST, (const char *)&yes, sizeof yes);
#ifdef _WIN32
    u_long nb = 1;
    DWORD off = 0, got;
    ioctlsocket(us, FIONBIO, &nb);
    WSAIoctl(us, 0x9800000C, &off, sizeof off, NULL, 0, &got, NULL, NULL); // SIO_UDP_CONNRESET off: a player who quit must not make recvfrom fail
#else
    fcntl(us, F_SETFL, O_NONBLOCK);
#endif
    return 0;
}
int net_resolve(const char *addr, int port, unsigned *ip, int *oport) { // "ip", "name" or either with ":port"
    char h[128];
    struct sockaddr_in a;
    startup();
    snprintf(h, sizeof h, "%s", addr);
    char *c = strchr(h, ':');
    int p = c ? atoi(c + 1) : port;
    if (c) *c = 0;
    if (!h[0] || resolve(h, port, &a)) return -1;
    *ip = a.sin_addr.s_addr, *oport = p > 0 && p < 65536 ? p : port;
    return 0;
}
void net_send(const void *b, int n, unsigned ip, int port) {
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET, a.sin_port = htons((unsigned short)port), a.sin_addr.s_addr = ip;
    if (us >= 0) sendto(us, (const char *)b, n, 0, (struct sockaddr *)&a, sizeof a);
}
int net_recv(void *b, int n, unsigned *ip, int *port) { // never waits; length, or 0 when nothing is there
    struct sockaddr_in f;
    socklen_t l = sizeof f;
    int r = us < 0 ? 0 : (int)recvfrom(us, (char *)b, n, 0, (struct sockaddr *)&f, &l);
    if (r <= 0) return 0;
    *ip = f.sin_addr.s_addr, *port = ntohs(f.sin_port);
    return r;
}
int net_port(void) { struct sockaddr_in a; socklen_t l = sizeof a; return us >= 0 && !getsockname(us, (struct sockaddr *)&a, &l) ? ntohs(a.sin_port) : 0; } // the one the system gave us
void net_close(void) { if (us >= 0) CLOSESOCK(us); us = -1; }
const char *net_lan_ip(void) { // address other machines on the LAN reach us at (UDP connect sends nothing)
    static char ip[32];
    startup();
    int s = (int)socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = {0}, me;
    socklen_t l = sizeof me;
    a.sin_family = AF_INET, a.sin_port = htons(53), a.sin_addr.s_addr = inet_addr("8.8.8.8");
    strcpy(ip, "127.0.0.1");
    if (s >= 0 && !connect(s, (struct sockaddr *)&a, sizeof a) && !getsockname(s, (struct sockaddr *)&me, &l)) inet_ntop(AF_INET, &me.sin_addr, ip, sizeof ip);
    if (s >= 0) CLOSESOCK(s);
    return ip;
}

// ---------- UPnP ----------
static volatile int upState; // 0 off, 1 working, 2 mapped, 3 failed, 4 removed
static char upMsg[160], extIp[64], ctlHost[64], ctlPath[256], svc[96], lanIp[32];
static int ctlPort, upPort;

static int parse_url(const char *u, char *host, int *port, char *path) { // http://host[:port]/path
    if (strncasecmp(u, "http://", 7)) return -1;
    u += 7;
    int n = (int)strcspn(u, ":/");
    if (n <= 0 || n > 63) return -1;
    memcpy(host, u, n), host[n] = 0, u += n, *port = 80;
    if (*u == ':') *port = atoi(u + 1), u += strcspn(u, "/");
    snprintf(path, 256, "%s", *u ? u : "/");
    return 0;
}
static int http(const char *host, int port, const char *req, char *out, int cap, int ms, char *lan) { // one request, whole reply; returns length or -1. ms: patience. lan: gets our own address on that way
    struct sockaddr_in a;
    if (resolve(host, port, &a)) return -1;
    int s = (int)socket(AF_INET, SOCK_STREAM, 0), n = 0, r;
    if (s < 0) return -1;
    timeouts(s, ms);
    if (connect(s, (struct sockaddr *)&a, sizeof a) || send(s, req, (int)strlen(req), 0) <= 0) { CLOSESOCK(s); return -1; }
    struct sockaddr_in me;
    socklen_t l = sizeof me;
    if (lan && !getsockname(s, (struct sockaddr *)&me, &l)) inet_ntop(AF_INET, &me.sin_addr, lan, sizeof lanIp);
    while (n < cap - 1 && (r = (int)recv(s, out + n, cap - 1 - n, 0)) > 0) n += r;
    out[n] = 0;
    CLOSESOCK(s);
    return n;
}
static int soap(const char *action, const char *args, char *out, int cap) { // returns HTTP status
    char body[1024], req[2048];
    snprintf(body, sizeof body, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
             "<s:Body><u:%s xmlns:u=\"%s\">%s</u:%s></s:Body></s:Envelope>", action, svc, args, action);
    snprintf(req, sizeof req, "POST %s HTTP/1.1\r\nHost: %s:%d\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"%s#%s\"\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
             ctlPath, ctlHost, ctlPort, svc, action, (int)strlen(body), body);
    if (http(ctlHost, ctlPort, req, out, cap, 2500, lanIp) < 12) return 0;
    return atoi(out + 9); // "HTTP/1.1 200"
}
static int tag(const char *xml, const char *name, char *out, int cap) { // text of <name>...</name> (any namespace prefix skipped)
    char o[64];
    snprintf(o, sizeof o, "%s>", name);
    const char *p = strstr(xml, o);
    if (!p) return -1;
    p += strlen(o);
    int n = (int)strcspn(p, "<");
    if (n >= cap) return -1;
    memcpy(out, p, n), out[n] = 0;
    return 0;
}
static int map_port(int lease) {
    char args[512], r[2048];
    snprintf(args, sizeof args, "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>%d</NewInternalPort>"
             "<NewInternalClient>%s</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>AimMaster</NewPortMappingDescription><NewLeaseDuration>%d</NewLeaseDuration>",
             upPort, upPort, lanIp, lease);
    return soap("AddPortMapping", args, r, sizeof r) == 200;
}
static void upnp_run(void) {
    char buf[16384], loc[256] = "", host[64], path[256];
    int s = (int)socket(AF_INET, SOCK_DGRAM, 0), port;
    struct sockaddr_in g = {0};
    g.sin_family = AF_INET, g.sin_port = htons(1900), g.sin_addr.s_addr = inet_addr("239.255.255.250");
    const char *ms = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n";
    timeouts(s, 2500);
    for (int t = 0; t < 2 && !loc[0]; t++) { // discovery: the router answers with the URL of its device description
        sendto(s, ms, (int)strlen(ms), 0, (struct sockaddr *)&g, sizeof g);
        int n;
        while (!loc[0] && (n = (int)recv(s, buf, sizeof buf - 1, 0)) > 0) {
            buf[n] = 0;
            for (char *p = buf; *p; p++)
                if (!strncasecmp(p, "\nLOCATION:", 10)) {
                    p += 10, p += strspn(p, " ");
                    int k = (int)strcspn(p, "\r\n");
                    if (k < (int)sizeof loc) memcpy(loc, p, k), loc[k] = 0;
                    break;
                }
        }
    }
    CLOSESOCK(s);
    if (!loc[0] || parse_url(loc, host, &port, path)) { snprintf(upMsg, sizeof upMsg, "LAN only: no router answered (UPnP). For the internet forward UDP %d", upPort), upState = 3; return; }
    char req[512];
    snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n\r\n", path, host, port);
    if (http(host, port, req, buf, sizeof buf, 2500, lanIp) <= 0) { snprintf(upMsg, sizeof upMsg, "LAN only: the router did not reply (UPnP)"), upState = 3; return; }
    const char *sv = strstr(buf, "urn:schemas-upnp-org:service:WANIPConnection:");
    if (!sv) sv = strstr(buf, "urn:schemas-upnp-org:service:WANPPPConnection:");
    char cu[256];
    if (!sv || tag(sv, "controlURL", cu, sizeof cu)) { snprintf(upMsg, sizeof upMsg, "LAN only: the router has no port mapping (UPnP)"), upState = 3; return; }
    int k = (int)strcspn(sv, "<");
    snprintf(svc, sizeof svc, "%.*s", k < 95 ? k : 95, sv);
    if (parse_url(cu, ctlHost, &ctlPort, ctlPath)) snprintf(ctlHost, sizeof ctlHost, "%s", host), ctlPort = port, snprintf(ctlPath, sizeof ctlPath, "%s%.250s", cu[0] == '/' ? "" : "/", cu);
    if (!map_port(3600) && !map_port(0)) { snprintf(upMsg, sizeof upMsg, "LAN only: the router refused (UPnP). For the internet forward UDP %d", upPort), upState = 3; return; } // lease first: expires by itself if we crash
    if (soap("GetExternalIPAddress", "", buf, sizeof buf) == 200) tag(buf, "NewExternalIPAddress", extIp, sizeof extIp);
    snprintf(upMsg, sizeof upMsg, "Open to the internet"), upState = 2;
}
#ifdef _WIN32
static DWORD WINAPI upnp_thread(LPVOID a) { (void)a; upnp_run(); return 0; }
#else
static void *upnp_thread(void *a) { (void)a; upnp_run(); return NULL; }
#endif
void upnp_start(int port) {
    if (upState == 1 || upState == 2) return;
    startup();
    upPort = port, upState = 1;
    snprintf(upMsg, sizeof upMsg, "Asking the router to open the port...");
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, upnp_thread, NULL, 0, NULL);
    if (h) CloseHandle(h);
    else upState = 3;
#else
    pthread_t t;
    if (pthread_create(&t, NULL, upnp_thread, NULL)) upState = 3;
    else pthread_detach(t);
#endif
}
// Removes the mapping. Waits up to 6 s for a search still running so it can't map after we leave.
int upnp_stop(void) {
    for (int i = 0; i < 120 && upState == 1; i++) nap(50);
    if (upState != 2) return 0;
    char args[256], r[2048];
    snprintf(args, sizeof args, "<NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>UDP</NewProtocol>", upPort);
    int ok = soap("DeletePortMapping", args, r, sizeof r) == 200;
    upState = 4;
    snprintf(upMsg, sizeof upMsg, ok ? "UPnP: port closed" : "UPnP: could not remove the mapping (expires in 1 h)");
    return ok;
}
const char *upnp_msg(void) { return upState ? upMsg : ""; }
const char *upnp_ip(void) { return upState == 2 ? extIp : ""; } // your address on the internet, once the port is open

// ---------- the meeting place (see hub.h): three lines, each asks one thing at a time on its own thread ----------
static struct { volatile int st; char host[80], path[512], out[4096]; } hub[3]; // st: 0 free, 1 asking, 2 answered, 3 failed
static void hub_run(int i) {
    char req[700], h[80];
    int port = 80, st = 3;
    snprintf(h, sizeof h, "%s", hub[i].host);
    char *c = strchr(h, ':');
    if (c) *c = 0, port = atoi(c + 1);
    if (!*hub[i].path) { // only the address behind a name
        struct sockaddr_in a;
        if (!resolve(h, port, &a) && inet_ntop(AF_INET, &a.sin_addr, hub[i].out, 32)) sprintf(hub[i].out + strlen(hub[i].out), ":%d", port), st = 2;
    } else {
        snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", hub[i].path, hub[i].host);
        int n = http(h, port, req, hub[i].out, sizeof hub[i].out, 15000, NULL);
        char *b = n > 12 && atoi(hub[i].out + 9) == 200 ? strstr(hub[i].out, "\r\n\r\n") : NULL;
        if (b) memmove(hub[i].out, b + 4, strlen(b + 4) + 1), st = 2;
    }
    hub[i].st = st;
}
#ifdef _WIN32
static DWORD WINAPI hub_thread(LPVOID a) { hub_run((int)(size_t)a); return 0; }
#else
static void *hub_thread(void *a) { hub_run((int)(size_t)a); return NULL; }
#endif
int hub_ask(int i, const char *host, const char *path) { // 0 while this line is busy. host: "name" or "name:port"
    if (hub[i].st) return 0;
    startup();
    snprintf(hub[i].host, sizeof hub[i].host, "%s", host), snprintf(hub[i].path, sizeof hub[i].path, "%s", path), hub[i].st = 1;
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, hub_thread, (LPVOID)(size_t)i, 0, NULL);
    if (h) CloseHandle(h);
    else hub[i].st = 3;
#else
    pthread_t t;
    if (pthread_create(&t, NULL, hub_thread, (void *)(size_t)i)) hub[i].st = 3;
    else pthread_detach(t);
#endif
    return 1;
}
int hub_answer(int i, char *out, int cap) { // once for every question: 1 with the text, -1 it failed. 0: not yet
    int st = hub[i].st;
    if (st < 2) return 0;
    snprintf(out, cap, "%s", st == 2 ? hub[i].out : ""), hub[i].st = 0;
    return st == 2 ? 1 : -1;
}

// ---------- system media: what another app is playing (Spotify, YouTube in a browser, VLC...), and the media keys ----------
// shortcut: reads window titles, so a browser shows only its active tab and paused players vanish; WinRT media sessions would cover every app, upgrade if titles fall short.
int media_parse(const char *exe, const char *title, char *out, int on, char *app, int an) { // 1 when this window title says something is playing
    static const char *browsers[] = {"chrome.exe", "msedge.exe", "firefox.exe", "brave.exe", "opera.exe", "opera_gx.exe", "vivaldi.exe"};
    static const char *sites[][2] = {{" - YouTube Music", "YouTube Music"}, {" - YouTube", "YouTube"}, {" | Free Listening on SoundCloud", "SoundCloud"}, {" | Spotify", "Spotify"}, {" - Twitch", "Twitch"}};
    char t[256], *cut;
    snprintf(t, sizeof t, "%s", title);
    if (!strcasecmp(exe, "Spotify.exe")) { // idle title is "Spotify", "Spotify Premium" or "Spotify Free"; playing: "Artist - Song"
        if (!strstr(t, " - ")) return 0;
        snprintf(out, on, "%s", t), snprintf(app, an, "Spotify");
        return 1;
    }
    if (!strcasecmp(exe, "vlc.exe") && (cut = strstr(t, " - VLC media player"))) { *cut = 0, snprintf(out, on, "%s", t), snprintf(app, an, "VLC"); return 1; }
    if (!strcasecmp(exe, "foobar2000.exe") && (cut = strstr(t, "  [foobar2000]"))) { *cut = 0, snprintf(out, on, "%s", t), snprintf(app, an, "foobar2000"); return 1; }
    for (unsigned b = 0; b < sizeof browsers / sizeof *browsers; b++)
        if (!strcasecmp(exe, browsers[b]))
            for (unsigned i = 0; i < sizeof sites / sizeof *sites; i++)
                if ((cut = strstr(t, sites[i][0]))) {
                    *cut = 0;
                    char *q = t;
                    if (*q == '(' && strchr(q, ')')) q = strchr(q, ')') + 1, q += *q == ' '; // "(3) Song": notification count
                    snprintf(out, on, "%s", q), snprintf(app, an, "%s", sites[i][1]);
                    return 1;
                }
    return 0;
}
#ifdef _WIN32
static char mTitle[128], mApp[32];
static BOOL CALLBACK media_win(HWND h, LPARAM lp) {
    (void)lp;
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    wchar_t wt[256];
    char t[256], exe[MAX_PATH] = "";
    if (!GetWindowTextW(h, wt, 256) || !WideCharToMultiByte(CP_UTF8, 0, wt, -1, t, sizeof t, NULL, NULL)) return TRUE;
    DWORD pid = 0, n = MAX_PATH;
    GetWindowThreadProcessId(h, &pid);
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (p) QueryFullProcessImageNameA(p, 0, exe, &n), CloseHandle(p);
    const char *e = strrchr(exe, '\\') ? strrchr(exe, '\\') + 1 : exe;
    return !media_parse(e, t, mTitle, sizeof mTitle, mApp, sizeof mApp); // FALSE stops at the first player found
}
int sys_media(char *title, int tn, char *app, int an) { // 1 when another app is playing something; polls window titles
    mTitle[0] = 0;
    EnumWindows(media_win, 0);
    if (!mTitle[0]) return 0;
    snprintf(title, tn, "%s", mTitle), snprintf(app, an, "%s", mApp);
    return 1;
}
void sys_media_key(int k) { // 0 previous, 1 play/pause, 2 next: the same keys as on a media keyboard
    BYTE vk = k == 0 ? VK_MEDIA_PREV_TRACK : k == 1 ? VK_MEDIA_PLAY_PAUSE : VK_MEDIA_NEXT_TRACK;
    keybd_event(vk, 0, KEYEVENTF_EXTENDEDKEY, 0), keybd_event(vk, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
}
#else
int sys_media(char *title, int tn, char *app, int an) { (void)title, (void)tn, (void)app, (void)an; return 0; } // shortcut: Windows only; playerctl/MPRIS on Linux if ever needed
void sys_media_key(int k) { (void)k; }
#endif

// ---------- downloads for the in-game browser: "path=url path=url ..." fetched one by one on a thread ----------
// No HTTP library: Windows' own URLDownloadToFile, curl elsewhere (exec'd without a shell, so catalog text can't inject commands).
volatile int dlBusy, dlDone, dlTotal, dlFail;
static char dlSpec[32768];
static int fetch(const char *url, const char *path) {
    char tmp[512];
    snprintf(tmp, sizeof tmp, "%s.part", path); // half files never look finished
    for (char *c = tmp; (c = strchr(c + 1, '/'));) { // make the folders on the way
        *c = 0;
#ifdef _WIN32
        _mkdir(tmp);
#else
        mkdir(tmp, 0755);
#endif
        *c = '/';
    }
#ifdef _WIN32
    int ok = URLDownloadToFileA(NULL, url, tmp, 0, NULL) == S_OK;
#else
    extern char **environ;
    char *av[] = {"curl", "-sfL", "--max-time", "300", "-o", tmp, (char *)url, NULL};
    pid_t pid;
    int st = 1, ok = !posix_spawnp(&pid, "curl", NULL, NULL, av, environ) && waitpid(pid, &st, 0) > 0 && WIFEXITED(st) && !WEXITSTATUS(st);
#endif
    if (ok && file_swap(tmp, path)) return 1;
    remove(tmp);
    return 0;
}
static void dl_run(void) {
    for (char *t = dlSpec, *e; *t; t = e) {
        e = t + strcspn(t, " ");
        if (*e) *e++ = 0;
        char *eq = strchr(t, '=');
        if (eq) *eq = 0, dlFail += !fetch(eq + 1, t), dlDone++;
    }
    dlBusy = 0;
}
#ifdef _WIN32
static DWORD WINAPI dl_thread(LPVOID a) { (void)a; dl_run(); return 0; }
#else
static void *dl_thread(void *a) { (void)a; dl_run(); return NULL; }
#endif
int dl_start(const char *spec) { // 0 when a download is still running or the list is too long
    if (dlBusy || strlen(spec) >= sizeof dlSpec) return 0;
    snprintf(dlSpec, sizeof dlSpec, "%s", spec), dlDone = dlFail = 0, dlTotal = 0, dlBusy = 1;
    for (const char *c = spec; (c = strchr(c, '=')); c++) dlTotal++;
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, dl_thread, NULL, 0, NULL);
    if (h) CloseHandle(h);
    else dlBusy = 0;
#else
    pthread_t t;
    if (pthread_create(&t, NULL, dl_thread, NULL)) dlBusy = 0;
    else pthread_detach(t);
#endif
    return dlBusy;
}

// ---------- cover art for the Now Playing card ----------
// Windows: the cover the player itself publishes (media session, what the volume flyout shows), read by a hidden PowerShell.
// Otherwise / no cover there: look the title up on Deezer's public search (sends the song title to Deezer).
volatile int coverDone, coverOk; // request id the last finished job served, and whether it wrote the file
static volatile int coverBusy;
static int coverReq;
static char coverQ[160], coverOut[512];
#ifdef _WIN32
static int smtc_cover(const char *path) {
    char cmd[3072];
    snprintf(cmd, sizeof cmd, "powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \""
        "Add-Type -AssemblyName System.Runtime.WindowsRuntime;"
        "$as=[System.WindowsRuntimeSystemExtensions].GetMethods()|?{$_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'}|select -First 1;"
        "function W($o,$t){$as.MakeGenericMethod($t).Invoke($null,@($o)).Result};"
        "[void][Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager,Windows.Media.Control,ContentType=WindowsRuntime];"
        "$m=W ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager]::RequestAsync()) ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager]);"
        "$s=$m.GetCurrentSession();if(-not $s){exit 1};"
        "$p=W ($s.TryGetMediaPropertiesAsync()) ([Windows.Media.Control.GlobalSystemMediaTransportControlsSessionMediaProperties]);"
        "if(-not $p.Thumbnail){exit 1};"
        "[void][Windows.Storage.Streams.IRandomAccessStreamWithContentType,Windows.Storage.Streams,ContentType=WindowsRuntime];"
        "$r=W ($p.Thumbnail.OpenReadAsync()) ([Windows.Storage.Streams.IRandomAccessStreamWithContentType]);"
        "$i=[System.IO.WindowsRuntimeStreamExtensions]::AsStreamForRead($r);$f=[System.IO.File]::Create('%s.part');$i.CopyTo($f);$f.Close();exit 0\"", path);
    STARTUPINFOA si = {sizeof si};
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return 0;
    DWORD code = 1;
    if (WaitForSingleObject(pi.hProcess, 15000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hProcess), CloseHandle(pi.hThread);
    char tmp[520];
    snprintf(tmp, sizeof tmp, "%s.part", path), remove(path);
    return !code && !rename(tmp, path);
}
#endif
int cover_url(const char *json, char *out, int on) { // Deezer search reply: first "cover_medium", with \/ unescaped
    const char *p = strstr(json, "\"cover_medium\":\"");
    if (!p) return 0;
    int n = 0;
    for (p += 16; *p && *p != '"' && n < on - 1; p++) if (*p != '\\') out[n++] = *p;
    out[n] = 0;
    return !strncmp(out, "https://", 8);
}
static int search_cover(const char *q, const char *path) {
    char url[640] = "https://api.deezer.com/search?limit=1&q=", js[520], img[512];
    int n = (int)strlen(url);
    for (const unsigned char *c = (const unsigned char *)q; *c && n < (int)sizeof url - 4; c++) // URL-encode
        n += isalnum(*c) || strchr("-_.~", *c) ? (url[n] = (char)*c, 1) : snprintf(url + n, 4, "%%%02X", *c);
    url[n] = 0;
    snprintf(js, sizeof js, "%s.json", path);
    if (!fetch(url, js)) return 0;
    FILE *f = fopen(js, "rb");
    char buf[8192] = "";
    if (f) buf[fread(buf, 1, sizeof buf - 1, f)] = 0, fclose(f);
    remove(js);
    return cover_url(buf, img, sizeof img) && fetch(img, path);
}
static void cover_run(void) {
    int ok = 0;
#ifdef _WIN32
    ok = smtc_cover(coverOut);
#endif
    if (!ok) ok = search_cover(coverQ, coverOut);
    coverOk = ok, coverDone = coverReq, coverBusy = 0;
}
#ifdef _WIN32
static DWORD WINAPI cover_thread(LPVOID a) { (void)a; cover_run(); return 0; }
#else
static void *cover_thread(void *a) { (void)a; cover_run(); return NULL; }
#endif
int cover_start(const char *query, const char *path) { // request id, or 0 while one is running
    if (coverBusy) return 0;
    snprintf(coverQ, sizeof coverQ, "%s", query), snprintf(coverOut, sizeof coverOut, "%s", path), coverBusy = 1, coverReq++;
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, cover_thread, NULL, 0, NULL);
    if (!h) return coverBusy = 0;
    CloseHandle(h);
#else
    pthread_t t;
    if (pthread_create(&t, NULL, cover_thread, NULL)) return coverBusy = 0;
    pthread_detach(t);
#endif
    return coverReq;
}

// ---------- raw mouse counts straight from Windows ----------
// GLFW's raw mode can silently fall back to cursor moves, which Windows' pointer speed and "Enhance pointer precision" slow down.
// So the game window is subclassed and every WM_INPUT mouse count is summed here, exactly what Valorant / CS2 read.
#ifdef _WIN32
static WNDPROC rawOld;
static HWND rawWin;
static long rawX, rawY;
static LRESULT CALLBACK raw_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) {
        RAWINPUT ri;
        UINT sz = sizeof ri;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
            rawX += ri.data.mouse.lLastX, rawY += ri.data.mouse.lLastY;
    }
    return CallWindowProcW(rawOld, h, m, w, l);
}
void raw_mouse_grab(void *hwnd) { // after each cursor lock: GLFW drops the registration whenever it frees the cursor
    if (!rawOld) rawWin = hwnd, rawOld = (WNDPROC)SetWindowLongPtrW(rawWin, GWLP_WNDPROC, (LONG_PTR)raw_proc);
    RAWINPUTDEVICE d = {1, 2, 0, rawWin}; // generic desktop, mouse
    RegisterRawInputDevices(&d, 1, sizeof d);
    rawX = rawY = 0;
}
int raw_mouse_take(float *x, float *y) { // counts since the last call; 0 when not hooked (use GLFW's delta)
    *x = (float)rawX, *y = (float)rawY, rawX = rawY = 0;
    return rawOld != NULL;
}
#else
void raw_mouse_grab(void *hwnd) { (void)hwnd; }
int raw_mouse_take(float *x, float *y) { (void)x, (void)y; return 0; } // X11: GLFW's XInput2 raw motion, measured exact
#endif

// ---------- the importer (tools/unreal): a program without a window that we talk to in lines ----------
#ifdef _WIN32
static HANDLE impP, impIn, impOut;
int imp_line(char *s, int cap);
void imp_stop(void) { if (impP) TerminateProcess(impP, 0), CloseHandle(impP), CloseHandle(impIn), CloseHandle(impOut), impP = NULL; }
int imp_start(const char *exe) {
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    STARTUPINFOA si = {sizeof si};
    PROCESS_INFORMATION pi;
    HANDLE r, w;
    char cmd[64];
    imp_stop(), imp_line(NULL, 0);
    if (!CreatePipe(&r, &impIn, &sa, 0)) return 0;
    if (!CreatePipe(&impOut, &w, &sa, 0)) { CloseHandle(r), CloseHandle(impIn); return 0; }
    SetHandleInformation(impIn, HANDLE_FLAG_INHERIT, 0), SetHandleInformation(impOut, HANDLE_FLAG_INHERIT, 0);
    si.dwFlags = STARTF_USESTDHANDLES, si.hStdInput = r, si.hStdOutput = si.hStdError = w;
    snprintf(cmd, sizeof cmd, "%s", exe);
    int ok = CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(r), CloseHandle(w);
    if (ok) impP = pi.hProcess, CloseHandle(pi.hThread);
    else CloseHandle(impIn), CloseHandle(impOut);
    return ok;
}
void imp_say(const char *s) {
    DWORD n;
    if (impP) WriteFile(impIn, s, (DWORD)strlen(s), &n, NULL), WriteFile(impIn, "\n", 1, &n, NULL);
}
int imp_line(char *s, int cap) { // 1: a line, 0: nothing yet, -1: it has ended. s NULL: forget what is left
    static char buf[16384];
    static int n;
    if (!s) return n = 0;
    DWORD more = 0, got = 0;
    int up = impP && PeekNamedPipe(impOut, NULL, 0, NULL, &more, NULL);
    if (up && more && n < (int)sizeof buf && ReadFile(impOut, buf + n, more < sizeof buf - n ? more : (DWORD)sizeof buf - n, &got, NULL)) n += got;
    char *e = memchr(buf, '\n', n);
    if (!e && n < (int)sizeof buf) return up ? 0 : -1;
    int len = e ? (int)(e - buf) : n, eat = len + !!e;
    snprintf(s, cap, "%.*s", len, buf), s[strcspn(s, "\r")] = 0;
    memmove(buf, buf + eat, n - eat), n -= eat;
    return 1;
}
#else // UnrealImport.exe is a Windows program
void imp_stop(void) {}
int imp_start(const char *exe) { (void)exe; return 0; }
void imp_say(const char *s) { (void)s; }
int imp_line(char *s, int cap) { (void)s, (void)cap; return -1; }
#endif
