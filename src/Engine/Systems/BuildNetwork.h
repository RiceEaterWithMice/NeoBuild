/**
 * @file BuildNetwork.h
 * @brief Defines the network operations available to engine and game modules.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <vector>

/**
 * @brief Stores the build network packet data used by this part of NeoBuild.
 */
struct BuildNetworkPacket
{
    std::uint32_t peer = 0;
    std::vector<std::uint8_t> payload;
};

/**
 * @brief Defines the network operations available to engine and game modules.
 */
class BUILD_ENGINE_API BuildNetwork : public BuildModule
{
public:
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override
    {
        Close();
        BuildModule::Shutdown();
    }

    /**
     * @brief Handles open for this object.
     * @param localPort The local port value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Open(std::uint16_t localPort) = 0;
    /**
     * @brief Handles close for this object.
     */
    virtual void Close() noexcept = 0;
    /**
     * @brief Handles send for this object.
     * @param peer The peer value used by this operation.
     * @param payload The payload value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Send(std::uint32_t peer, const std::vector<std::uint8_t> &payload) = 0;
    /**
     * @brief Handles receive for this object.
     * @param packet Network packet to send or receive.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Receive(BuildNetworkPacket &packet) = 0;
};
