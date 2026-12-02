# Build digest

commit: bd65a5034bfd

- windows-arm32-debug: success
- windows-arm32-release: success
- windows-arm64-debug: failure
- windows-arm64-release: failure
- windows-x64-debug: failure
- windows-x64-release: failure
- windows-x86-debug: failure
- windows-x86-release: failure

## windows-arm32-debug

status: success

errors: 0
warnings: 51 in 3 kinds

### errors


### failure context


### warning kinds

- [48x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(145): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xstring(3410): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [1x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm32-release

status: success

errors: 0
warnings: 51 in 3 kinds

### errors


### failure context


### warning kinds

- [48x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(145): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xstring(3410): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [1x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm64-debug

status: failure

errors: 1
warnings: 3 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [1x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm64-release

status: failure

errors: 1
warnings: 3 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [1x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-x64-debug

status: failure

errors: 1
warnings: 4 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-x64-release

status: failure

errors: 1
warnings: 4 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-x86-debug

status: failure

errors: 1
warnings: 4 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-x86-release

status: failure

errors: 1
warnings: 4 in 2 kinds

### errors

The following tests FAILED:

### failure context


### warning kinds

- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

