/**
 * @file NeoBuildTests.cpp
 * @brief Runs the shared NeoBuild regression tests for core engine and resource behavior.
 */
#include <iostream>
#include <string_view>

int RunBuildEngineTests();

int RunBuildAudioTests();

int RunBuildEditorTests();

int RunBuildPlatformTests();

#if defined(NEOBUILD_TESTS_HAS_KENBUILD)

int RunKenBuildGameplayTests();
#endif

#if defined(NEOBUILD_TESTS_HAS_DUKE3D)

int RunDuke3DGameplayTests();

int RunDuke3DModuleSmokeTests(int argc, char **argv);

int RunDuke3DSharewareSmokeTests(int argc, char **argv);
#endif

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::cerr << "Usage: neobuild_tests <suite> [suite arguments]\n"
                  << "Suites: engine, audio, editor, platform";
#if defined(NEOBUILD_TESTS_HAS_KENBUILD)
        std::cerr << ", kenbuild-gameplay";
#endif
#if defined(NEOBUILD_TESTS_HAS_DUKE3D)
        std::cerr << ", duke3d-gameplay, duke3d-module-smoke, duke3d-shareware-smoke";
#endif
        std::cerr << '\n';
        return 2;
    }

    const std::string_view suite(argv[1]);
    if (suite == "engine") return RunBuildEngineTests();
    if (suite == "audio") return RunBuildAudioTests();
    if (suite == "editor") return RunBuildEditorTests();
    if (suite == "platform") return RunBuildPlatformTests();

#if defined(NEOBUILD_TESTS_HAS_KENBUILD)
    if (suite == "kenbuild-gameplay") return RunKenBuildGameplayTests();
#endif

#if defined(NEOBUILD_TESTS_HAS_DUKE3D)
    if (suite == "duke3d-gameplay") return RunDuke3DGameplayTests();
    if (suite == "duke3d-module-smoke")
        return RunDuke3DModuleSmokeTests(argc - 1, argv + 1);
    if (suite == "duke3d-shareware-smoke")
        return RunDuke3DSharewareSmokeTests(argc - 1, argv + 1);
#endif

    std::cerr << "Unknown test suite: " << suite << '\n';
    return 2;
}
