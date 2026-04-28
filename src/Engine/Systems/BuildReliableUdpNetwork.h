#pragma once

#include "../Core/BuildExport.h"

#include "BuildNetwork.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

// UDP transport for the packet/acknowledgement protocol used by the supplied
// BUILD implementation. The socket and all reliability state belong to this
// object, so independent BuildEngine instances never share network state.
class BUILD_ENGINE_API BuildReliableUdpNetwork final : public BuildNetwork
{
public:
    static constexpr std::uint32_t MaximumPlayers = 16;
    static constexpr std::size_t MaximumPacketSize = 2048;
    static constexpr std::size_t MaximumPayloadSize = MaximumPacketSize - 16;

    BuildReliableUdpNetwork();
    ~BuildReliableUdpNetwork() override;

    BuildReliableUdpNetwork(const BuildReliableUdpNetwork &) = delete;
    BuildReliableUdpNetwork &operator=(const BuildReliableUdpNetwork &) = delete;

    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;

    bool Open(std::uint16_t localPort) override;
    void Close() noexcept override;
    bool Send(std::uint32_t peer, const std::vector<std::uint8_t> &payload) override;
    bool Receive(BuildNetworkPacket &packet) override;

    bool SetPeer(std::uint32_t peer, const std::string &host, std::uint16_t port);
    void ConfigureSession(std::uint32_t playerCount, std::uint32_t localPlayer) noexcept;
    void SetTimeouts(std::chrono::milliseconds resendInterval,
                     std::chrono::milliseconds peerTimeout) noexcept;
    void Flush() noexcept;
    std::size_t GetQueuedPacketCount() const noexcept;
    std::uint32_t GetLocalPlayer() const noexcept;
    std::uint32_t GetPlayerCount() const noexcept;
    bool IsPeerTimedOut(std::uint32_t peer) const noexcept;

private:
    class State;
    std::unique_ptr<State> state_;
};
