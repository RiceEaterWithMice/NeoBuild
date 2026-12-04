/**
 * @file BuildReliableUdpNetwork.h
 * @brief Sends and receives reliable messages over UDP.
 */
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
/**
 * @brief Sends and receives reliable messages over UDP.
 */
class BUILD_ENGINE_API BuildReliableUdpNetwork final : public BuildNetwork
{
public:
    static constexpr std::uint32_t MaximumPlayers = 16;
    static constexpr std::size_t MaximumPacketSize = 2048;
    static constexpr std::size_t MaximumPayloadSize = MaximumPacketSize - 16;

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildReliableUdpNetwork();
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildReliableUdpNetwork() override;

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildReliableUdpNetwork(const BuildReliableUdpNetwork &) = delete;
    BuildReliableUdpNetwork &operator=(const BuildReliableUdpNetwork &) = delete;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Handles open for this object.
     * @param localPort The local port value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Open(std::uint16_t localPort) override;
    /**
     * @brief Handles close for this object.
     */
    void Close() noexcept override;
    /**
     * @brief Handles send for this object.
     * @param peer The peer value used by this operation.
     * @param payload The payload value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Send(std::uint32_t peer, const std::vector<std::uint8_t> &payload) override;
    /**
     * @brief Handles receive for this object.
     * @param packet Network packet to send or receive.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Receive(BuildNetworkPacket &packet) override;

    /**
     * @brief Sets the peer to the value supplied by the caller.
     * @param peer The peer value used by this operation.
     * @param host The host value used by this operation.
     * @param port Network port to use.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetPeer(std::uint32_t peer, const std::string &host, std::uint16_t port);
    /**
     * @brief Handles configure session for this object.
     * @param playerCount The player count value used by this operation.
     * @param localPlayer The local player value used by this operation.
     */
    void ConfigureSession(std::uint32_t playerCount, std::uint32_t localPlayer) noexcept;
    /**
     * @brief Sets the timeouts to the value supplied by the caller.
     * @param resendInterval The resend interval value used by this operation.
     * @param peerTimeout The peer timeout value used by this operation.
     */
    void SetTimeouts(std::chrono::milliseconds resendInterval,
                     std::chrono::milliseconds peerTimeout) noexcept;
    /**
     * @brief Handles flush for this object.
     */
    void Flush() noexcept;
    /**
     * @brief Returns the current queued packet count.
     * @return The queued packet count value.
     */
    std::size_t GetQueuedPacketCount() const noexcept;
    /**
     * @brief Returns the current local player.
     * @return The local player value.
     */
    std::uint32_t GetLocalPlayer() const noexcept;
    /**
     * @brief Returns the current player count.
     * @return The player count value.
     */
    std::uint32_t GetPlayerCount() const noexcept;
    /**
     * @brief Checks whether peer timed out is true.
     * @param peer The peer value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPeerTimedOut(std::uint32_t peer) const noexcept;

private:
    class State;
    std::unique_ptr<State> state_;
};
