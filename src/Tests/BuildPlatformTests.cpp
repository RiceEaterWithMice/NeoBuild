/**
 * @file BuildPlatformTests.cpp
 * @brief Tests platform services and their reported capabilities.
 */
#include <Platform/BuildPlatform.h>

#include <cstdint>
#include <iostream>

/**
 * @brief Runs the run build platform tests test and checks its expected result.
 */
int RunBuildPlatformTests()
{
    const BuildPlatformArchitecture architecture = BuildPlatform::GetArchitecture();
    const BuildPlatformOperatingSystem operatingSystem = BuildPlatform::GetOperatingSystem();
    const std::uint32_t pointerWidth = BuildPlatform::GetPointerWidth();

    if (architecture == BuildPlatformArchitecture::Unknown ||
        operatingSystem == BuildPlatformOperatingSystem::Unknown)
    {
        std::cerr << "BuildPlatform could not identify the target operating system or architecture\n";
        return 1;
    }

    if (pointerWidth != 32u && pointerWidth != 64u)
    {
        std::cerr << "Unsupported pointer width: " << pointerWidth << '\n';
        return 2;
    }

    if ((architecture == BuildPlatformArchitecture::X86 ||
         architecture == BuildPlatformArchitecture::Arm32) && pointerWidth != 32u)
    {
        std::cerr << "32-bit CPU target reported a " << pointerWidth << "-bit pointer width\n";
        return 3;
    }

    if ((architecture == BuildPlatformArchitecture::X64 ||
         architecture == BuildPlatformArchitecture::Arm64) && pointerWidth != 64u)
    {
        std::cerr << "64-bit CPU target reported a " << pointerWidth << "-bit pointer width\n";
        return 4;
    }

    std::cout << BuildPlatform::GetOperatingSystemName() << " "
              << BuildPlatform::GetArchitectureName() << " ("
              << pointerWidth << "-bit)\n";
    return 0;
}
