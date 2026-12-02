# Build digest

commit: 842ab8b73bfd

- windows-arm32-debug: success
- windows-arm32-release: success
- windows-arm64-debug: failure
- windows-arm64-release: failure
- windows-x64-debug: success
- windows-x64-release: success
- windows-x86-debug: success
- windows-x86-release: success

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

status: success

errors: 5
warnings: 542 in 82 kinds

### errors

11: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
11: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Exception thrown in fluid_dls_font constructor
11: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x64-release

status: success

errors: 5
warnings: 542 in 82 kinds

### errors

11: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
11: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Exception thrown in fluid_dls_font constructor
11: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-debug

status: success

errors: 5
warnings: 542 in 82 kinds

### errors

11: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
11: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Exception thrown in fluid_dls_font constructor
11: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-release

status: success

errors: 5
warnings: 542 in 82 kinds

### errors

11: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
11: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Exception thrown in fluid_dls_font constructor
11: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
11: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(391): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(76): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 11: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 11: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 11: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

