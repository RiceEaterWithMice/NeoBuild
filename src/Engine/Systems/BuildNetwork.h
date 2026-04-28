#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <vector>

struct BuildNetworkPacket
{
    std::uint32_t peer = 0;
    std::vector<std::uint8_t> payload;
};

class BUILD_ENGINE_API BuildNetwork : public BuildModule
{
public:
    void Shutdown() noexcept override
    {
        Close();
        BuildModule::Shutdown();
    }

    virtual bool Open(std::uint16_t localPort) = 0;
    virtual void Close() noexcept = 0;
    virtual bool Send(std::uint32_t peer, const std::vector<std::uint8_t> &payload) = 0;
    virtual bool Receive(BuildNetworkPacket &packet) = 0;
};
