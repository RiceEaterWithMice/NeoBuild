# Build digest

commit: e3bbc785ccc2

- windows-arm32-debug: success
- windows-arm32-release: success
- windows-arm64-debug: success
- windows-arm64-release: success
- windows-x64-debug: success
- windows-x64-release: success
- windows-x86-debug: success
- windows-x86-release: success

## windows-arm32-debug

status: success

errors: 0
warnings: 45 in 3 kinds

### errors


### failure context


### warning kinds

- [38x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xstring(3410): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(407): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(824): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5310): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5264): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [3x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm32-release

status: success

errors: 0
warnings: 45 in 3 kinds

### errors


### failure context


### warning kinds

- [38x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xstring(3410): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(407): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(824): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5310): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5264): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [3x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm64-debug

status: success

errors: 0
warnings: 7 in 2 kinds

### errors


### failure context


### warning kinds

- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5631): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5574): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [3x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-arm64-release

status: success

errors: 0
warnings: 7 in 2 kinds

### errors


### failure context


### warning kinds

- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5631): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5574): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [3x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.

## windows-x64-debug

status: success

errors: 5
warnings: 544 in 82 kinds

### errors

13: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
13: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Exception thrown in fluid_dls_font constructor
13: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [4x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(511): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x64-release

status: success

errors: 5
warnings: 544 in 82 kinds

### errors

13: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
13: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Exception thrown in fluid_dls_font constructor
13: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [4x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(511): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-debug

status: success

errors: 5
warnings: 544 in 82 kinds

### errors

13: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
13: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Exception thrown in fluid_dls_font constructor
13: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [4x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(511): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-release

status: success

errors: 5
warnings: 544 in 82 kinds

### errors

13: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
13: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Exception thrown in fluid_dls_font constructor
13: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
13: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [4x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(511): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(134): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(121): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 13: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 13: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 13: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

