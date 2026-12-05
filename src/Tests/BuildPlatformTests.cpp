#include <Platform/BuildPlatform.h>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <iostream>

int RunBuildPlatformTests()
{
    constexpr const char *environmentName = "NEOBUILD_PLATFORM_TEST_ENV";
    const std::string environmentValue(512, 'n');
#if defined(_WIN32)
    if (_putenv_s(environmentName, environmentValue.c_str()) != 0)
#else
    if (setenv(environmentName, environmentValue.c_str(), 1) != 0)
#endif
    {
        std::cerr << "Could not set the platform environment test value\n";
        return 5;
    }

    if (BuildPlatform::GetEnvironmentVariable(environmentName) != environmentValue)
    {
        std::cerr << "BuildPlatform did not read the environment value correctly\n";
        return 6;
    }

#if defined(_WIN32)
    _putenv_s(environmentName, "");
#else
    unsetenv(environmentName);
#endif
    if (!BuildPlatform::GetEnvironmentVariable(environmentName).empty())
    {
        std::cerr << "BuildPlatform returned a value after the environment variable was removed\n";
        return 7;
    }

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
