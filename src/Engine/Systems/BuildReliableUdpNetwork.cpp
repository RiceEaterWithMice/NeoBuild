/**
 * @file BuildReliableUdpNetwork.cpp
 * @brief Sends and receives reliable messages over UDP.
 */
#include "BuildReliableUdpNetwork.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#undef min
#undef max
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

/**
 * @brief Stores or manages the build reliable udp network data used by this part of the project.
 */
class BuildReliableUdpNetwork::State
{
public:
#if defined(_WIN32)
    using Socket = SOCKET;
    using SocketLength = int;
    static constexpr Socket InvalidSocket = INVALID_SOCKET;
#else
    using Socket = int;
    using SocketLength = socklen_t;
    static constexpr Socket InvalidSocket = -1;
#endif

    using Clock = std::chrono::steady_clock;

    /**
     * @brief Stores or manages the address data used by this part of the project.
     */
    struct Address
    {
        sockaddr_storage storage{};
        SocketLength length = 0;
        bool valid = false;
    };

    /**
     * @brief Stores or manages the outgoing packet data used by this part of the project.
     */
    struct OutgoingPacket
    {
        std::uint8_t sequence = 0;
        std::vector<std::uint8_t> payload;
        bool transmitted = false;
    };

    /**
     * @brief Stores or manages the peer state data used by this part of the project.
     */
    struct PeerState
    {
        Address address;
        std::deque<OutgoingPacket> outgoing;
        std::uint8_t nextOutgoingSequence = 0;
        std::uint8_t nextIncomingSequence = 0;
        std::uint8_t errorReceived = 0;
        std::uint8_t errorFixed = 0;
        std::uint8_t errorResend = 0;
        Clock::time_point lastTransmit{};
        Clock::time_point lastReceive{};
    };

    Socket socket = InvalidSocket;
    bool winsockStarted = false;
    std::array<PeerState, BuildReliableUdpNetwork::MaximumPlayers> peers{};
    std::deque<BuildNetworkPacket> incoming;
    std::uint32_t localPlayer = 0;
    std::uint32_t playerCount = 1;
    std::chrono::milliseconds resendInterval{250};
    std::chrono::milliseconds peerTimeout{5000};
    std::array<std::uint16_t, 256> crcTable{};

    State()
    {
        InitializeCrcTable();
    }

    ~State()
    {
        CloseSocket();
    }

    void InitializeCrcTable() noexcept
    {
        for (std::uint32_t value = 0; value < 256; ++value)
        {
            std::uint32_t k = value << 8u;
            std::uint32_t accumulator = 0;
            for (int bit = 7; bit >= 0; --bit)
            {
                if (((k ^ accumulator) & 0x8000u) != 0)
                    accumulator = ((accumulator << 1u) & 0xffffu) ^ 0x1021u;
                else
                    accumulator = (accumulator << 1u) & 0xffffu;
                k = (k << 1u) & 0xffffu;
            }
            crcTable[value] = static_cast<std::uint16_t>(accumulator);
        }
    }

    std::uint16_t CalculateCrc(const std::uint8_t *data, std::size_t size) const noexcept
    {
        std::uint32_t crc = 0;
        for (std::size_t index = size; index > 0; --index)
        {
            const std::uint8_t value = data[index - 1];
            const std::uint8_t tableIndex = static_cast<std::uint8_t>(((crc >> 8u) & 0xffu) ^ value);
            crc = ((crc << 8u) & 0xffffu) ^ crcTable[tableIndex];
        }
        return static_cast<std::uint16_t>(crc & 0xffffu);
    }

    bool StartWinsock() noexcept
    {
#if defined(_WIN32)
        if (winsockStarted) return true;
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
        winsockStarted = true;
#endif
        return true;
    }

    static void CloseSocketHandle(Socket handle) noexcept
    {
#if defined(_WIN32)
        if (handle != InvalidSocket) closesocket(handle);
#else
        if (handle != InvalidSocket) close(handle);
#endif
    }

    void CloseSocket() noexcept
    {
        if (socket != InvalidSocket)
        {
            CloseSocketHandle(socket);
            socket = InvalidSocket;
        }
#if defined(_WIN32)
        if (winsockStarted)
        {
            WSACleanup();
            winsockStarted = false;
        }
#endif
    }

    bool SetNonBlocking(Socket handle) noexcept
    {
#if defined(_WIN32)
        u_long enabled = 1;
        return ioctlsocket(handle, FIONBIO, &enabled) == 0;
#else
        const int flags = fcntl(handle, F_GETFL, 0);
        return flags >= 0 && fcntl(handle, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
    }

    bool OpenSocket(std::uint16_t port)
    {
        if (!StartWinsock()) return false;
        CloseSocket();
        if (!StartWinsock()) return false;

        socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (socket == InvalidSocket) return false;

        int reuse = 1;
        setsockopt(socket, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char *>(&reuse), sizeof(reuse));

        sockaddr_in local{};
        local.sin_family = AF_INET;
        local.sin_addr.s_addr = htonl(INADDR_ANY);
        local.sin_port = htons(port);
        if (::bind(socket, reinterpret_cast<const sockaddr *>(&local), sizeof(local)) != 0 ||
            !SetNonBlocking(socket))
        {
            CloseSocketHandle(socket);
            socket = InvalidSocket;
            return false;
        }
        ResetReliability();
        const auto now = Clock::now();
        for (std::uint32_t index = 0; index < playerCount && index < peers.size(); ++index)
            if (index != localPlayer && peers[index].address.valid)
                peers[index].lastReceive = now;
        return true;
    }

    bool ConfigurePeer(std::uint32_t index, const std::string &host, std::uint16_t port)
    {
        if (index >= playerCount || index == localPlayer || host.empty()) return false;
        if (!StartWinsock()) return false;

        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        hints.ai_protocol = IPPROTO_UDP;
        const std::string portText = std::to_string(port);
        addrinfo *result = nullptr;
        if (getaddrinfo(host.c_str(), portText.c_str(), &hints, &result) != 0 || !result)
            return false;

        Address address;
        if (result->ai_addrlen <= sizeof(address.storage))
        {
            std::memcpy(&address.storage, result->ai_addr, result->ai_addrlen);
            address.length = static_cast<SocketLength>(result->ai_addrlen);
            address.valid = true;
        }
        freeaddrinfo(result);
        if (!address.valid) return false;
        peers[index].address = address;
        peers[index].lastReceive = Clock::now();
        return true;
    }

    static bool SameAddress(const Address &a, const sockaddr_storage &b,
                            SocketLength bLength) noexcept
    {
        if (!a.valid || a.storage.ss_family != b.ss_family) return false;
        if (a.storage.ss_family == AF_INET &&
            a.length >= static_cast<SocketLength>(sizeof(sockaddr_in)) &&
            bLength >= static_cast<SocketLength>(sizeof(sockaddr_in)))
        {
            const auto *left = reinterpret_cast<const sockaddr_in *>(&a.storage);
            const auto *right = reinterpret_cast<const sockaddr_in *>(&b);
            return left->sin_port == right->sin_port &&
                left->sin_addr.s_addr == right->sin_addr.s_addr;
        }
        return a.length == bLength &&
            std::memcmp(&a.storage, &b, static_cast<std::size_t>(bLength)) == 0;
    }

    std::int32_t FindPeer(const sockaddr_storage &address, SocketLength length,
                          std::int32_t hinted)
    {
        if (hinted >= 0 && static_cast<std::size_t>(hinted) < playerCount &&
            static_cast<std::uint32_t>(hinted) != localPlayer)
        {
            const PeerState &peer = peers[static_cast<std::size_t>(hinted)];
            if (SameAddress(peer.address, address, length)) return hinted;
        }
        for (std::size_t index = 0; index < playerCount; ++index)
            if (SameAddress(peers[index].address, address, length))
                return static_cast<std::int32_t>(index);
        return -1;
    }

    bool SendRaw(std::uint32_t peerIndex, const std::uint8_t *data, std::size_t size)
    {
        if (socket == InvalidSocket || peerIndex >= peers.size() ||
            peerIndex == localPlayer || !peers[peerIndex].address.valid || !data || size == 0)
            return false;

        std::vector<std::uint8_t> packet;
        packet.reserve(size + 3u);
        packet.push_back('B');
        packet.push_back('N');
        packet.push_back(static_cast<std::uint8_t>(localPlayer & 0xffu));
        packet.insert(packet.end(), data, data + size);

        const Address &address = peers[peerIndex].address;
#if defined(_WIN32)
        const auto sent = sendto(socket, reinterpret_cast<const char *>(packet.data()),
                                static_cast<int>(packet.size()), 0,
                                reinterpret_cast<const sockaddr *>(&address.storage),
                                address.length);
#else
        const auto sent = sendto(socket, packet.data(), packet.size(), 0,
                                reinterpret_cast<const sockaddr *>(&address.storage),
                                address.length);
#endif
        return sent >= 0 && static_cast<std::size_t>(sent) == packet.size();
    }

    void WriteCrc(std::vector<std::uint8_t> &packet) const
    {
        const std::uint16_t crc = CalculateCrc(packet.data(), packet.size());
        packet.push_back(static_cast<std::uint8_t>(crc & 0xffu));
        packet.push_back(static_cast<std::uint8_t>(crc >> 8u));
    }

    bool TransmitBatch(std::uint32_t peerIndex, bool retry)
    {
        if (peerIndex >= peers.size()) return false;
        PeerState &peer = peers[peerIndex];
        if (peer.outgoing.empty()) return false;

        std::size_t firstIndex = 0;
        if (!retry)
        {
            while (firstIndex < peer.outgoing.size() && peer.outgoing[firstIndex].transmitted)
                ++firstIndex;
            if (firstIndex >= peer.outgoing.size()) return false;
        }
        else
        {
            const auto now = Clock::now();
            if (peer.lastTransmit.time_since_epoch().count() != 0 &&
                now - peer.lastTransmit < resendInterval)
                return false;
        }

        const OutgoingPacket &first = peer.outgoing[firstIndex];
        std::vector<std::uint8_t> packet;
        packet.reserve(MaximumPacketSize);
        packet.push_back(first.sequence);

        const bool canBatch = !retry && firstIndex + 1 < peer.outgoing.size() &&
            !peer.outgoing[firstIndex + 1].transmitted &&
            first.payload.size() <= (MaximumPacketSize - 10u) / 2u &&
            first.payload.size() + peer.outgoing[firstIndex + 1].payload.size() <= MaximumPacketSize - 7u;
        const std::uint8_t flags = static_cast<std::uint8_t>(
            (peer.errorReceived & 7u) | ((peer.errorResend & 7u) << 3u));
        packet.push_back(static_cast<std::uint8_t>(flags | (canBatch ? 0x80u : 0u)));
        packet.push_back(peer.nextIncomingSequence);

        if (canBatch)
        {
            const OutgoingPacket &second = peer.outgoing[firstIndex + 1];
            packet.push_back(static_cast<std::uint8_t>(first.payload.size() & 0xffu));
            packet.push_back(static_cast<std::uint8_t>((first.payload.size() >> 8u) & 0xffu));
            packet.insert(packet.end(), first.payload.begin(), first.payload.end());
            packet.insert(packet.end(), second.payload.begin(), second.payload.end());
        }
        else
        {
            packet.insert(packet.end(), first.payload.begin(), first.payload.end());
        }
        WriteCrc(packet);

        if (!SendRaw(peerIndex, packet.data(), packet.size())) return false;
        peer.outgoing[firstIndex].transmitted = true;
        if (canBatch) peer.outgoing[firstIndex + 1].transmitted = true;
        peer.lastTransmit = Clock::now();
        return true;
    }

    void Acknowledge(PeerState &peer, std::uint8_t nextExpected) noexcept
    {
        while (!peer.outgoing.empty())
        {
            const std::uint8_t distance = static_cast<std::uint8_t>(nextExpected - peer.outgoing.front().sequence);
            if (distance == 0 || distance >= 128u) break;
            peer.outgoing.pop_front();
        }
    }

    void ProcessDatagram(const std::uint8_t *data, std::size_t size,
                        const sockaddr_storage &from, SocketLength fromLength)
    {
        if (size < 5u) return;
        std::int32_t hinted = -1;
        std::size_t offset = 0;
        if (size >= 3u && data[0] == 'B' && data[1] == 'N')
        {
            hinted = data[2];
            offset = 3;
        }
        const std::int32_t peerIndex = FindPeer(from, fromLength, hinted);
        if (peerIndex < 0 || static_cast<std::size_t>(peerIndex) >= peers.size() ||
            static_cast<std::uint32_t>(peerIndex) == localPlayer)
            return;

        PeerState &peer = peers[static_cast<std::size_t>(peerIndex)];
        const std::uint8_t *payload = data + offset;
        const std::size_t payloadSize = size - offset;
        if (payloadSize < 5u) return;

        const std::uint16_t receivedCrc = static_cast<std::uint16_t>(payload[payloadSize - 2u]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(payload[payloadSize - 1u]) << 8u);
        if (receivedCrc != CalculateCrc(payload, payloadSize - 2u))
        {
            peer.errorReceived = static_cast<std::uint8_t>((peer.errorFixed + 1u) & 7u);
            return;
        }

        const std::uint8_t flags = payload[1];
        const std::uint8_t remoteErrorFixed = static_cast<std::uint8_t>((flags >> 3u) & 7u);
        while (peer.errorFixed != remoteErrorFixed)
            peer.errorFixed = static_cast<std::uint8_t>((peer.errorFixed + 1u) & 7u);
        if ((flags & 7u) != peer.errorResend)
        {
            peer.errorResend = static_cast<std::uint8_t>((peer.errorResend + 1u) & 7u);
            Acknowledge(peer, payload[2]);
        }
        else
        {
            Acknowledge(peer, payload[2]);
        }

        const std::uint8_t sequence = payload[0];
        if (sequence != peer.nextIncomingSequence)
        {
            const std::uint8_t difference = static_cast<std::uint8_t>(peer.nextIncomingSequence - sequence);
            if (difference > 32u && difference < 224u)
                peer.errorReceived = static_cast<std::uint8_t>((peer.errorFixed + 1u) & 7u);
            return;
        }

        const bool hasSecond = (flags & 0x80u) != 0;
        std::size_t firstLength = payloadSize - 5u;
        std::size_t secondLength = 0;
        std::size_t firstOffset = 3u;
        if (hasSecond)
        {
            if (payloadSize < 7u) return;
            firstLength = static_cast<std::size_t>(payload[3]) |
                (static_cast<std::size_t>(payload[4]) << 8u);
            if (firstLength > payloadSize - 7u) return;
            secondLength = payloadSize - 7u - firstLength;
            firstOffset = 5u;
        }
        if (firstLength == 0) return;

        BuildNetworkPacket first;
        first.peer = static_cast<std::uint32_t>(peerIndex);
        first.payload.assign(payload + firstOffset, payload + firstOffset + firstLength);
        incoming.push_back(std::move(first));

        if (hasSecond && secondLength != 0)
        {
            BuildNetworkPacket second;
            second.peer = static_cast<std::uint32_t>(peerIndex);
            const std::uint8_t *secondStart = payload + firstOffset + firstLength;
            second.payload.assign(secondStart, secondStart + secondLength);
            incoming.push_back(std::move(second));
        }

        peer.nextIncomingSequence = static_cast<std::uint8_t>(
            peer.nextIncomingSequence + (hasSecond ? 2u : 1u));
        peer.lastReceive = Clock::now();
    }

    void Poll()
    {
        if (socket != InvalidSocket) {
            for (;;)
            {
                std::array<std::uint8_t, MaximumPacketSize + 16u> buffer{};
                sockaddr_storage from{};
                SocketLength fromLength = sizeof(from);
                const auto received = recvfrom(socket, reinterpret_cast<char *>(buffer.data()),
                                              static_cast<int>(buffer.size()), 0,
                                              reinterpret_cast<sockaddr *>(&from), &fromLength);
                if (received <= 0) break;
                ProcessDatagram(buffer.data(), static_cast<std::size_t>(received), from, fromLength);
            }
        }

        const auto now = Clock::now();
        for (std::uint32_t index = 0; index < playerCount && index < peers.size(); ++index)
        {
            if (index == localPlayer) continue;
            PeerState &peer = peers[index];
            if (!peer.outgoing.empty() &&
                (peer.lastTransmit.time_since_epoch().count() == 0 ||
                 now - peer.lastTransmit >= resendInterval))
                TransmitBatch(index, true);
        }
    }

    void ResetReliability() noexcept
    {
        incoming.clear();
        for (PeerState &peer : peers)
        {
            peer.outgoing.clear();
            peer.nextOutgoingSequence = 0;
            peer.nextIncomingSequence = 0;
            peer.errorReceived = 0;
            peer.errorFixed = 0;
            peer.errorResend = 0;
            peer.lastTransmit = {};
            peer.lastReceive = {};
        }
    }
};

BuildReliableUdpNetwork::BuildReliableUdpNetwork()
    /**
     * @brief Handles state_ for this part of NeoBuild.
     * @return The state_ value.
     */
    : state_(std::make_unique<State>())
{
}

/**
 * @brief Handles ~build reliable udp network for this part of NeoBuild.
 * @return The ~build reliable udp network value.
 */
BuildReliableUdpNetwork::~BuildReliableUdpNetwork()
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    Shutdown();
}

bool BuildReliableUdpNetwork::Initialize(const BuildEngineImports &imports)
{
    return BuildModule::Initialize(imports);
}

void BuildReliableUdpNetwork::Shutdown() noexcept
{
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    Close();
    BuildModule::Shutdown();
}

bool BuildReliableUdpNetwork::Open(std::uint16_t localPort)
{
    return state_ && state_->OpenSocket(localPort);
}

void BuildReliableUdpNetwork::Close() noexcept
{
    if (!state_) return;
    /**
     * @brief Handles close socket for this part of NeoBuild.
     * @return The close socket value.
     */
    state_->CloseSocket();
    /**
     * @brief Handles reset reliability for this part of NeoBuild.
     * @return The reset reliability value.
     */
    state_->ResetReliability();
    for (State::PeerState &peer : state_->peers)
        peer.address = {};
}

bool BuildReliableUdpNetwork::Send(std::uint32_t peerIndex,
                                   const std::vector<std::uint8_t> &payload)
{
    if (!state_ || peerIndex >= state_->peers.size() || peerIndex == state_->localPlayer ||
        state_->socket == State::InvalidSocket || payload.empty() ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        payload.size() > MaximumPayloadSize)
        return false;

    State::PeerState &peer = state_->peers[peerIndex];
    // Sequence numbers are eight bits. Keep the outstanding window below half
    // the sequence space so wrapped acknowledgements remain unambiguous.
    if (!peer.address.valid || peer.outgoing.size() >= 127u) return false;

    State::OutgoingPacket packet;
    packet.sequence = peer.nextOutgoingSequence++;
    packet.payload = payload;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    peer.outgoing.push_back(std::move(packet));
    /**
     * @brief Handles transmit batch for this part of NeoBuild.
     * @param peerIndex The peer index value used by this operation.
     * @param false The false value used by this operation.
     * @return The transmit batch value.
     */
    state_->TransmitBatch(peerIndex, false);
    return true;
}

bool BuildReliableUdpNetwork::Receive(BuildNetworkPacket &packet)
{
    if (!state_ || state_->socket == State::InvalidSocket) return false;
    /**
     * @brief Handles poll for this part of NeoBuild.
     * @return The poll value.
     */
    state_->Poll();
    if (state_->incoming.empty()) return false;
    packet = std::move(state_->incoming.front());
    /**
     * @brief Handles pop_front for this part of NeoBuild.
     * @return The pop_front value.
     */
    state_->incoming.pop_front();
    return true;
}

bool BuildReliableUdpNetwork::SetPeer(std::uint32_t peer, const std::string &host,
                                      std::uint16_t port)
{
    return state_ && state_->ConfigurePeer(peer, host, port);
}

void BuildReliableUdpNetwork::ConfigureSession(std::uint32_t playerCount,
                                                std::uint32_t localPlayer) noexcept
{
    if (!state_) return;
    state_->playerCount = std::clamp(playerCount, 1u, MaximumPlayers);
    state_->localPlayer = localPlayer < state_->playerCount ? localPlayer : 0u;
    /**
     * @brief Handles reset reliability for this part of NeoBuild.
     * @return The reset reliability value.
     */
    state_->ResetReliability();
    for (auto &peer : state_->peers) peer.address = {};
}

void BuildReliableUdpNetwork::SetTimeouts(std::chrono::milliseconds resendInterval,
                                          std::chrono::milliseconds peerTimeout) noexcept
{
    if (!state_) return;
    state_->resendInterval = std::max(resendInterval, std::chrono::milliseconds(1));
    state_->peerTimeout = std::max(peerTimeout, state_->resendInterval);
}

void BuildReliableUdpNetwork::Flush() noexcept
{
    if (state_) state_->ResetReliability();
}

std::size_t BuildReliableUdpNetwork::GetQueuedPacketCount() const noexcept
{
    if (!state_) return 0;
    std::size_t count = state_->incoming.size();
    for (const State::PeerState &peer : state_->peers) count += peer.outgoing.size();
    return count;
}

std::uint32_t BuildReliableUdpNetwork::GetLocalPlayer() const noexcept
{
    return state_ ? state_->localPlayer : 0u;
}

std::uint32_t BuildReliableUdpNetwork::GetPlayerCount() const noexcept
{
    return state_ ? state_->playerCount : 1u;
}

bool BuildReliableUdpNetwork::IsPeerTimedOut(std::uint32_t peer) const noexcept
{
    if (!state_ || peer >= state_->peers.size() || peer == state_->localPlayer) return false;
    const auto lastReceive = state_->peers[peer].lastReceive;
    return lastReceive.time_since_epoch().count() != 0 &&
        State::Clock::now() - lastReceive >= state_->peerTimeout;
}
