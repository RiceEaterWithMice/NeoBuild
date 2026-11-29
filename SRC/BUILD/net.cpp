//
// BUILD/net.cpp
// Split out of the original BUILD.CPP: net responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

// -----------------------------------------------------------------------------
// Modern UDP multiplayer transport. The old DOS commit-driver packet reliability
// layer is preserved, but packets are carried by UDP sockets. Configure with:
//   BUILDGL_NET_PLAYERS=N
//   BUILDGL_NET_INDEX=0-based local player index
//   BUILDGL_NET_PORT=local UDP port
//   BUILDGL_NET_PEERS=host:port,host:port,-,host:port  (one slot per player)
// You may also call setplayeraddress(player, host, port) from game code.
// -----------------------------------------------------------------------------
#define BUILDNET_MAXPLAYERS 16
#define BUILDNET_BAKSIZ 16384
#define BUILDNET_MAXPACKETSIZE 2048
#define buildnet_updatecrc16(crc,dat) crc = (((crc << 8) & 65535) ^ crctable[((((unsigned short)crc) >> 8) & 65535) ^ (unsigned char)(dat)])

long crctable[256] = {};
short myconnectindex = 0, numplayers = 1;
short connecthead = 0;
short connectpoint2[BUILDNET_MAXPLAYERS] = { -1 };
char syncstate = 0;

namespace buildnet
{
#if defined(_WIN32)
    using socket_t = SOCKET;
    static constexpr socket_t invalid_socket_value = INVALID_SOCKET;
    static void closesocket_compat(socket_t s) { if (s != invalid_socket_value) closesocket(s); }
    using socklen_type = int;
#else
    using socket_t = int;
    static constexpr socket_t invalid_socket_value = -1;
    static void closesocket_compat(socket_t s) { if (s != invalid_socket_value) close(s); }
    using socklen_type = socklen_t;
#endif

    struct Peer
    {
        sockaddr_storage addr{};
        socklen_type addrlen = 0;
        bool valid = false;
    };
    struct RawPacket
    {
        short from = -1;
        long len = 0;
        char data[BUILDNET_MAXPACKETSIZE]{};
    };

    static socket_t sock = invalid_socket_value;
    static bool socketStarted = false;
    static Peer peers[BUILDNET_MAXPLAYERS];
    static std::deque<RawPacket> queue;

    static void startup()
    {
#if defined(_WIN32)
        if (!socketStarted)
        {
            WSADATA wsa{};
            WSAStartup(MAKEWORD(2, 2), &wsa);
            socketStarted = true;
        }
#endif
    }

    static bool setNonBlocking(socket_t s)
    {
#if defined(_WIN32)
        u_long mode = 1;
        return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
        int flags = fcntl(s, F_GETFL, 0);
        if (flags < 0) return false;
        return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
    }

    static bool bindPort(unsigned short port)
    {
        startup();
        if (sock != invalid_socket_value) closesocket_compat(sock);
        sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sock == invalid_socket_value) return false;

        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons(port);
        if (::bind(sock, reinterpret_cast<sockaddr*>(&a), sizeof(a)) != 0)
        {
            closesocket_compat(sock);
            sock = invalid_socket_value;
            return false;
        }
        setNonBlocking(sock);
        return true;
    }

    static bool setPeer(short player, const char* host, unsigned short port)
    {
        if (player < 0 || player >= BUILDNET_MAXPLAYERS || !host || !host[0]) return false;
        startup();

        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        char portbuf[16];
        std::snprintf(portbuf, sizeof(portbuf), "%u", static_cast<unsigned>(port));
        addrinfo* res = nullptr;
        if (getaddrinfo(host, portbuf, &hints, &res) != 0 || !res) return false;

        std::memset(&peers[player], 0, sizeof(peers[player]));
        std::memcpy(&peers[player].addr, res->ai_addr, static_cast<size_t>(res->ai_addrlen));
        peers[player].addrlen = static_cast<socklen_type>(res->ai_addrlen);
        peers[player].valid = true;
        freeaddrinfo(res);
        return true;
    }

    static void parsePeersEnv()
    {
        const char* peersEnv = std::getenv("BUILDGL_NET_PEERS");
        if (!peersEnv || !peersEnv[0]) return;
        std::string s(peersEnv);
        size_t start = 0;
        int player = 0;
        while (start <= s.size() && player < BUILDNET_MAXPLAYERS)
        {
            size_t comma = s.find(',', start);
            std::string tok = s.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            while (!tok.empty() && std::isspace(static_cast<unsigned char>(tok.front()))) tok.erase(tok.begin());
            while (!tok.empty() && std::isspace(static_cast<unsigned char>(tok.back()))) tok.pop_back();
            if (!tok.empty() && tok != "-")
            {
                size_t colon = tok.rfind(':');
                if (colon != std::string::npos)
                {
                    std::string host = tok.substr(0, colon);
                    unsigned short port = static_cast<unsigned short>(std::strtoul(tok.c_str() + colon + 1, nullptr, 10));
                    setPeer(static_cast<short>(player), host.c_str(), port);
                }
            }
            if (comma == std::string::npos) break;
            start = comma + 1;
            ++player;
        }
    }

    static bool sameAddress(const sockaddr_storage& a, socklen_type alen, const sockaddr_storage& b, socklen_type blen)
    {
        if (alen != blen || a.ss_family != b.ss_family) return false;
        return std::memcmp(&a, &b, static_cast<size_t>(alen)) == 0;
    }

    static short peerFromAddress(const sockaddr_storage& from, socklen_type fromlen, short hinted)
    {
        if (hinted >= 0 && hinted < BUILDNET_MAXPLAYERS)
        {
            if (!peers[hinted].valid)
            {
                peers[hinted].addr = from;
                peers[hinted].addrlen = fromlen;
                peers[hinted].valid = true;
                return hinted;
            }
            if (sameAddress(from, fromlen, peers[hinted].addr, peers[hinted].addrlen)) return hinted;
        }
        for (short i = 0; i < BUILDNET_MAXPLAYERS; ++i)
            if (peers[i].valid && sameAddress(from, fromlen, peers[i].addr, peers[i].addrlen)) return i;
        return hinted;
    }

    static bool rawSend(short player, const char* data, long len)
    {
        if (player < 0 || player >= BUILDNET_MAXPLAYERS || player == myconnectindex) return false;
        if (sock == invalid_socket_value || !peers[player].valid || !data || len <= 0) return false;
        if (len > BUILDNET_MAXPACKETSIZE - 4) len = BUILDNET_MAXPACKETSIZE - 4;
        char out[BUILDNET_MAXPACKETSIZE + 4];
        out[0] = 'B'; out[1] = 'N'; out[2] = static_cast<char>(myconnectindex & 255);
        std::memcpy(out + 3, data, static_cast<size_t>(len));
        int sent = sendto(sock, out, static_cast<int>(len + 3), 0, reinterpret_cast<sockaddr*>(&peers[player].addr), peers[player].addrlen);
        return sent == len + 3;
    }

    static bool rawRecv(RawPacket& out)
    {
        if (!queue.empty()) { out = queue.front(); queue.pop_front(); return true; }
        if (sock == invalid_socket_value) return false;

        for (;;)
        {
            char buf[BUILDNET_MAXPACKETSIZE + 8];
            sockaddr_storage from{};
            socklen_type fromlen = sizeof(from);
            int got = recvfrom(sock, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&from), &fromlen);
            if (got <= 0) return false;

            short hinted = -1;
            long offs = 0;
            if (got >= 3 && buf[0] == 'B' && buf[1] == 'N')
            {
                hinted = static_cast<unsigned char>(buf[2]);
                offs = 3;
            }
            short fromPlayer = peerFromAddress(from, fromlen, hinted);
            if (fromPlayer < 0 || fromPlayer >= BUILDNET_MAXPLAYERS) continue;
            out.from = fromPlayer;
            out.len = min<long>(got - offs, BUILDNET_MAXPACKETSIZE);
            std::memcpy(out.data, buf + offs, static_cast<size_t>(out.len));
            return true;
        }
    }

    static void closeAll()
    {
        if (sock != invalid_socket_value)
        {
            closesocket_compat(sock);
            sock = invalid_socket_value;
        }
        queue.clear();
    }
}

static long buildnet_incnt[BUILDNET_MAXPLAYERS] = {};
static long buildnet_outcntplc[BUILDNET_MAXPLAYERS] = {};
static long buildnet_outcntend[BUILDNET_MAXPLAYERS] = {};
static char buildnet_errorgotnum[BUILDNET_MAXPLAYERS] = {};
static char buildnet_errorfixnum[BUILDNET_MAXPLAYERS] = {};
static char buildnet_errorresendnum[BUILDNET_MAXPLAYERS] = {};
static char buildnet_lastpacket[BUILDNET_MAXPACKETSIZE] = {};
static char buildnet_inlastpacket = 0;
static short buildnet_lastpacketfrom = -1, buildnet_lastpacketleng = 0;
static long buildnet_timeoutcount = 60, buildnet_resendagaincount = 4, buildnet_lastsendtime[BUILDNET_MAXPLAYERS] = {};
static short buildnet_bakpacketptr[BUILDNET_MAXPLAYERS][256] = {};
static short buildnet_bakpacketlen[BUILDNET_MAXPLAYERS][256] = {};
static char buildnet_bakpacketbuf[BUILDNET_BAKSIZ] = {};
static long buildnet_bakpacketplc = 0;

extern "C" void initcrc()
{
    long i, j, k, a;
    for (j = 0; j < 256; ++j)
    {
        k = (j << 8); a = 0;
        for (i = 7; i >= 0; --i)
        {
            if (((k ^ a) & 0x8000) > 0) a = ((a << 1) & 65535) ^ 0x1021;
            else a = ((a << 1) & 65535);
            k = ((k << 1) & 65535);
        }
        crctable[j] = (a & 65535);
    }
}

extern "C" long getcrc(char* buffer, short bufleng)
{
    long crc = 0;
    if (!buffer || bufleng <= 0) return 0;
    for (long i = bufleng - 1; i >= 0; --i) buildnet_updatecrc16(crc, buffer[i]);
    return crc & 65535;
}

static void buildnet_resetReliable()
{
    std::memset(buildnet_incnt, 0, sizeof(buildnet_incnt));
    std::memset(buildnet_outcntplc, 0, sizeof(buildnet_outcntplc));
    std::memset(buildnet_outcntend, 0, sizeof(buildnet_outcntend));
    std::memset(buildnet_errorgotnum, 0, sizeof(buildnet_errorgotnum));
    std::memset(buildnet_errorfixnum, 0, sizeof(buildnet_errorfixnum));
    std::memset(buildnet_errorresendnum, 0, sizeof(buildnet_errorresendnum));
    std::memset(buildnet_bakpacketlen, 0, sizeof(buildnet_bakpacketlen));
    for (int i = 0; i < BUILDNET_MAXPLAYERS; ++i)
    {
        buildnet_bakpacketlen[i][255] = -1;
        buildnet_lastsendtime[i] = totalclock;
    }
    buildnet_bakpacketplc = 0;
    buildnet_inlastpacket = 0;
}

extern "C" void setpackettimeout(long datimeoutcount, long daresendagaincount)
{
    buildnet_timeoutcount = datimeoutcount;
    buildnet_resendagaincount = daresendagaincount;
    for (int i = 0; i < BUILDNET_MAXPLAYERS; ++i) buildnet_lastsendtime[i] = totalclock;
}

extern "C" void setsocket(short newsocket)
{
    unsigned short port = static_cast<unsigned short>(newsocket ? newsocket : (23513 + myconnectindex));
    buildnet::bindPort(port);
}

extern "C" int setplayeraddress(short player, char* host, short port)
{
    return buildnet::setPeer(player, host, static_cast<unsigned short>(port)) ? 0 : -1;
}

extern "C" void initmultiplayers(char damultioption, char dacomrateoption, char dapriority)
{
    (void)dacomrateoption; (void)dapriority;
    initcrc();
    faketimerhandler();
    buildnet_resetReliable();

    numplayers = 1;
    myconnectindex = 0;
    const char* envPlayers = std::getenv("BUILDGL_NET_PLAYERS");
    const char* envIndex = std::getenv("BUILDGL_NET_INDEX");
    if (envPlayers && envPlayers[0]) numplayers = static_cast<short>(std::atoi(envPlayers));
    else if (static_cast<unsigned char>(damultioption) > 1) numplayers = static_cast<short>(static_cast<unsigned char>(damultioption));
    if (envIndex && envIndex[0]) myconnectindex = static_cast<short>(std::atoi(envIndex));
    numplayers = min<short>(max<short>(numplayers, 1), BUILDNET_MAXPLAYERS);
    if (myconnectindex < 0 || myconnectindex >= numplayers) myconnectindex = 0;

    connecthead = 0;
    for (short i = 0; i < numplayers - 1; ++i) connectpoint2[i] = i + 1;
    connectpoint2[numplayers - 1] = -1;

    if (numplayers > 1)
    {
        unsigned short port = static_cast<unsigned short>(23513 + myconnectindex);
        const char* envPort = std::getenv("BUILDGL_NET_PORT");
        if (envPort && envPort[0]) port = static_cast<unsigned short>(std::strtoul(envPort, nullptr, 10));
        buildnet::bindPort(port);
        buildnet::parsePeersEnv();
    }
}

extern "C" void uninitmultiplayers()
{
    buildnet::closeAll();
#if defined(_WIN32)
    if (buildnet::socketStarted)
    {
        WSACleanup();
        buildnet::socketStarted = false;
    }
#endif
}

static void buildnet_dosendpackets(long other)
{
    if (numplayers < 2 || other < 0 || other >= BUILDNET_MAXPLAYERS) return;
    if (buildnet_outcntplc[other] == buildnet_outcntend[other]) return;

    char out[BUILDNET_MAXPACKETSIZE] = {};
    long k = 0;
    if (buildnet_outcntplc[other] + 1 == buildnet_outcntend[other])
    {
        out[k++] = static_cast<char>(buildnet_outcntplc[other] & 255);
        out[k++] = static_cast<char>((buildnet_errorgotnum[other] & 7) + ((buildnet_errorresendnum[other] & 7) << 3));
        out[k++] = static_cast<char>(buildnet_incnt[other] & 255);
        long j = buildnet_bakpacketptr[other][buildnet_outcntplc[other] & 255];
        long messleng = buildnet_bakpacketlen[other][buildnet_outcntplc[other] & 255];
        messleng = min<long>(messleng, BUILDNET_MAXPACKETSIZE - 8);
        for (long i = 0; i < messleng; ++i) out[k++] = buildnet_bakpacketbuf[(i + j) & (BUILDNET_BAKSIZ - 1)];
        buildnet_outcntplc[other]++;
    }
    else
    {
        out[k++] = static_cast<char>(buildnet_outcntplc[other] & 255);
        out[k++] = static_cast<char>((buildnet_errorgotnum[other] & 7) + ((buildnet_errorresendnum[other] & 7) << 3) + 128);
        out[k++] = static_cast<char>(buildnet_incnt[other] & 255);
        long j = buildnet_bakpacketptr[other][buildnet_outcntplc[other] & 255];
        long messleng = buildnet_bakpacketlen[other][buildnet_outcntplc[other] & 255];
        messleng = min<long>(messleng, (BUILDNET_MAXPACKETSIZE - 10) / 2);
        out[k++] = static_cast<char>(messleng & 255);
        out[k++] = static_cast<char>((messleng >> 8) & 255);
        for (long i = 0; i < messleng; ++i) out[k++] = buildnet_bakpacketbuf[(i + j) & (BUILDNET_BAKSIZ - 1)];
        buildnet_outcntplc[other]++;
        j = buildnet_bakpacketptr[other][buildnet_outcntplc[other] & 255];
        messleng = buildnet_bakpacketlen[other][buildnet_outcntplc[other] & 255];
        messleng = min<long>(messleng, BUILDNET_MAXPACKETSIZE - k - 2);
        for (long i = 0; i < messleng; ++i) out[k++] = buildnet_bakpacketbuf[(i + j) & (BUILDNET_BAKSIZ - 1)];
        buildnet_outcntplc[other]++;
    }
    unsigned short crc = static_cast<unsigned short>(getcrc(out, static_cast<short>(k)));
    out[k++] = static_cast<char>(crc & 255);
    out[k++] = static_cast<char>((crc >> 8) & 255);
    buildnet::rawSend(static_cast<short>(other), out, k);
}

extern "C" void sendpacket(long other, char* bufptr, long messleng)
{
    if (numplayers < 2 || other < 0 || other >= BUILDNET_MAXPLAYERS || !bufptr || messleng <= 0) return;
    messleng = min<long>(messleng, BUILDNET_MAXPACKETSIZE - 16);
    long i = 0, j = 0;
    if (buildnet_bakpacketlen[other][(buildnet_outcntend[other] - 1) & 255] == messleng)
    {
        j = buildnet_bakpacketptr[other][(buildnet_outcntend[other] - 1) & 255];
        for (i = messleng - 1; i >= 0; --i)
            if (buildnet_bakpacketbuf[(i + j) & (BUILDNET_BAKSIZ - 1)] != bufptr[i]) break;
    }
    buildnet_bakpacketlen[other][buildnet_outcntend[other] & 255] = static_cast<short>(messleng);
    if (i < 0) buildnet_bakpacketptr[other][buildnet_outcntend[other] & 255] = static_cast<short>(j);
    else
    {
        buildnet_bakpacketptr[other][buildnet_outcntend[other] & 255] = static_cast<short>(buildnet_bakpacketplc);
        for (i = 0; i < messleng; ++i) buildnet_bakpacketbuf[(buildnet_bakpacketplc + i) & (BUILDNET_BAKSIZ - 1)] = bufptr[i];
        buildnet_bakpacketplc = ((buildnet_bakpacketplc + messleng) & (BUILDNET_BAKSIZ - 1));
    }
    buildnet_outcntend[other]++;
    buildnet_lastsendtime[other] = totalclock;
    buildnet_dosendpackets(other);
}

extern "C" short getpacket(short* other, char* bufptr)
{
    if (numplayers < 2 || !other || !bufptr) return 0;
    faketimerhandler();

    for (long i = connecthead; i >= 0; i = connectpoint2[i])
    {
        if (i == myconnectindex) continue;
        if (totalclock < buildnet_lastsendtime[i]) buildnet_lastsendtime[i] = totalclock;
        if (totalclock > buildnet_lastsendtime[i] + buildnet_timeoutcount)
        {
            buildnet_errorgotnum[i] = buildnet_errorfixnum[i] + 1;
            if ((buildnet_outcntplc[i] == buildnet_outcntend[i]) && (buildnet_outcntplc[i] > 0))
            {
                buildnet_outcntplc[i]--;
                buildnet_lastsendtime[i] = totalclock;
            }
            else buildnet_lastsendtime[i] += buildnet_resendagaincount;
            buildnet_dosendpackets(i);
        }
    }

    if (buildnet_inlastpacket)
    {
        buildnet_inlastpacket = 0;
        *other = buildnet_lastpacketfrom;
        std::memcpy(bufptr, buildnet_lastpacket, static_cast<size_t>(buildnet_lastpacketleng));
        return buildnet_lastpacketleng;
    }

    buildnet::RawPacket rp;
    if (!buildnet::rawRecv(rp)) return 0;
    if (rp.len < 5) return 0;
    *other = rp.from;
    auto* b = reinterpret_cast<unsigned char*>(rp.data);
    long messleng = rp.len;
    unsigned short dacrc = static_cast<unsigned short>(b[messleng - 2] | (b[messleng - 1] << 8));
    if (dacrc != static_cast<unsigned short>(getcrc(rp.data, static_cast<short>(messleng - 2))))
    {
        buildnet_errorgotnum[*other] = buildnet_errorfixnum[*other] + 1;
        return 0;
    }

    while ((buildnet_errorfixnum[*other] & 7) != ((b[1] >> 3) & 7)) buildnet_errorfixnum[*other]++;
    if ((b[1] & 7) != (buildnet_errorresendnum[*other] & 7))
    {
        buildnet_errorresendnum[*other]++;
        buildnet_outcntplc[*other] = (buildnet_outcntend[*other] & 0xffffff00) + b[2];
        if (buildnet_outcntplc[*other] > buildnet_outcntend[*other]) buildnet_outcntplc[*other] -= 256;
    }

    if (b[0] != (buildnet_incnt[*other] & 255))
    {
        if (((buildnet_incnt[*other] - b[0]) & 255) > 32) buildnet_errorgotnum[*other] = buildnet_errorfixnum[*other] + 1;
        return 0;
    }

    if ((b[1] & 128) == 0)
    {
        messleng = rp.len - 5;
        if (messleng <= 0) return 0;
        std::memcpy(bufptr, &rp.data[3], static_cast<size_t>(messleng));
        buildnet_incnt[*other]++;
        return static_cast<short>(messleng);
    }

    long firstLen = b[3] | (b[4] << 8);
    if (firstLen < 0 || firstLen > rp.len - 7) return 0;
    buildnet_lastpacketleng = static_cast<short>(rp.len - 7 - firstLen);
    buildnet_lastpacketfrom = *other;
    buildnet_inlastpacket = 1;
    std::memcpy(bufptr, &rp.data[5], static_cast<size_t>(firstLen));
    std::memcpy(buildnet_lastpacket, &rp.data[firstLen + 5], static_cast<size_t>(buildnet_lastpacketleng));
    buildnet_incnt[*other] += 2;
    return static_cast<short>(firstLen);
}

extern "C" void flushpackets()
{
    buildnet_resetReliable();
    buildnet::queue.clear();
}

extern "C" void sendlogon() {}
extern "C" void sendlogoff()
{
    char tempbuf[2];
    tempbuf[0] = static_cast<char>(255);
    tempbuf[1] = static_cast<char>(myconnectindex);
    for (long i = connecthead; i >= 0; i = connectpoint2[i])
        if (i != myconnectindex) sendpacket(i, tempbuf, 2);
}
extern "C" long getoutputcirclesize()
{
    long total = 0;
    for (int i = 0; i < BUILDNET_MAXPLAYERS; ++i) total += buildnet_outcntend[i] - buildnet_outcntplc[i];
    return total;
}
extern "C" void genericmultifunction(long other, char* bufptr, long messleng, long command)
{
    if (numplayers < 2 || !bufptr || messleng <= 0) return;
    char out[BUILDNET_MAXPACKETSIZE] = {};
    out[0] = static_cast<char>(command & 255);
    long n = min<long>(messleng, BUILDNET_MAXPACKETSIZE - 1);
    std::memcpy(out + 1, bufptr, static_cast<size_t>(n));
    buildnet::rawSend(static_cast<short>(other), out, n + 1);
}
extern "C" void callcommit() {}
