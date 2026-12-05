# Build digest

commit: 00e915f002f4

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
warnings: 49 in 3 kinds

### errors


### failure context


### warning kinds

- [40x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\istream(936): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(407): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(824): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [5x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5310): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5264): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-arm32-release

status: success

errors: 0
warnings: 49 in 3 kinds

### errors


### failure context


### warning kinds

- [40x] C4530
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\vector(1224): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(551): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildConsole.cpp(407): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(781): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay\Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\istream(936): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Gameplay/Duke3DDataFile.h(30): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\__msvc_ostream.hpp(824): warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc
- [5x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5310): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.44.35207\include\xutility(5264): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-arm64-debug

status: success

errors: 0
warnings: 9 in 2 kinds

### errors


### failure context


### warning kinds

- [5x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5631): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5574): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-arm64-release

status: success

errors: 0
warnings: 9 in 2 kinds

### errors


### failure context


### warning kinds

- [5x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [4x] C4244
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5631): warning C4244: '=': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\MSVC\14.52.37025\include\xutility(5574): warning C4244: 'initializing': conversion from 'const _Ty' to 'unsigned char', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data

## windows-x64-debug

status: success

errors: 5
warnings: 548 in 83 kinds

### errors

6: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
6: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Exception thrown in fluid_dls_font constructor
6: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(716): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4456
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(739): warning C4456: declaration of 'drawableWidth' hides previous local declaration
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(740): warning C4456: declaration of 'drawableHeight' hides previous local declaration
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x64-release

status: success

errors: 5
warnings: 548 in 83 kinds

### errors

6: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
6: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Exception thrown in fluid_dls_font constructor
6: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(716): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4456
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(739): warning C4456: declaration of 'drawableWidth' hides previous local declaration
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(740): warning C4456: declaration of 'drawableHeight' hides previous local declaration
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-debug

status: success

errors: 5
warnings: 548 in 83 kinds

### errors

6: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
6: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Exception thrown in fluid_dls_font constructor
6: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(716): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4456
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(739): warning C4456: declaration of 'drawableWidth' hides previous local declaration
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(740): warning C4456: declaration of 'drawableHeight' hides previous local declaration
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

## windows-x86-release

status: success

errors: 5
warnings: 548 in 83 kinds

### errors

6: fluidsynth: error: fluid_sfloader_load(): Failed to open '/nonexistent/none.sf2': File does not exist.
6: fluidsynth: error: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Exception thrown in fluid_dls_font constructor
6: fluidsynth: error: exc: Unable to open file '/nonexistent/none.sf2'
6: fluidsynth: error: Failed to load SoundFont "/nonexistent/none.sf2"

### failure context


### warning kinds

- [402x] No preset found on channel 0 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=0]
- [13x] No preset found on channel 0 [bank=0 prog=100]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=100]
- [7x] No preset found on channel 0 [bank=0 prog=37]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=37]
- [7x] No preset found on channel 0 [bank=0 prog=110]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=110]
- [6x] C4996
  - D:\a\NeoBuild\NeoBuild\src\Engine\Systems\BuildDebugOverlay.cpp(716): warning C4996: 'strncpy': This function or variable may be unsafe. Consider using strncpy_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Engine\Audio\BuildMusic.cpp(122): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(151): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorDataDiscovery.cpp(138): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(73): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorGameFolderPicker.cpp(76): warning C4996: 'getenv': This function or variable may be unsafe. Consider using _dupenv_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
- [6x] No preset found on channel 0 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=32]
- [5x] No preset found on channel 0 [bank=0 prog=21]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=21]
- [3x] No preset found on channel 0 [bank=0 prog=125]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=125]
- [3x] No preset found on channel 0 [bank=0 prog=3]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=3]
- [3x] No preset found on channel 0 [bank=0 prog=53]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=53]
- [3x] No preset found on channel 0 [bank=0 prog=118]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=118]
- [3x] No preset found on channel 0 [bank=0 prog=111]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=111]
- [3x] No preset found on channel 0 [bank=0 prog=30]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=30]
- [2x] C4456
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(739): warning C4456: declaration of 'drawableWidth' hides previous local declaration
  - D:\a\NeoBuild\NeoBuild\src\Editor\EditorMain.cpp(740): warning C4456: declaration of 'drawableHeight' hides previous local declaration
- [2x] C4244
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'uint8_t', possible loss of data
  - D:\a\NeoBuild\NeoBuild\src\Games\Duke3D\Tests\Duke3DModuleSmokeTests.cpp(78): warning C4244: 'initializing': conversion from 'const _Elem' to 'const uint8_t', possible loss of data
- [2x] No preset found on channel 0 [bank=0 prog=120]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=120]
- [2x] No preset found on channel 13 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=81]
- [2x] No preset found on channel 0 [bank=0 prog=20]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=20]
- [2x] No preset found on channel 0 [bank=0 prog=39]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=39]
- [2x] No preset found on channel 0 [bank=0 prog=16]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=16]
- [2x] No preset found on channel 0 [bank=0 prog=26]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=26]
- [2x] No preset found on channel 0 [bank=0 prog=65]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=65]
- [2x] No preset found on channel 0 [bank=0 prog=10]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=10]
- [2x] No preset found on channel 0 [bank=0 prog=61]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=61]
- [2x] No preset found on channel 0 [bank=0 prog=123]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=123]
- [2x] No preset found on channel 0 [bank=0 prog=54]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=54]
- [2x] No preset found on channel 12 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 12 [bank=0 prog=81]
- [1x] No preset found on channel 9 [bank=128 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 9 [bank=128 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=104]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=104]
- [1x] No preset found on channel 2 [bank=0 prog=51]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=51]
- [1x] No preset found on channel 2 [bank=0 prog=32]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=32]
- [1x] No preset found on channel 0 [bank=0 prog=103]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=103]
- [1x] No preset found on channel 0 [bank=0 prog=113]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=113]
- [1x] No preset found on channel 0 [bank=0 prog=4]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=4]
- [1x] No preset found on channel 0 [bank=0 prog=58]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=58]
- [1x] No preset found on channel 0 [bank=0 prog=70]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=70]
- [1x] No preset found on channel 0 [bank=0 prog=88]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=88]
- [1x] No preset found on channel 0 [bank=0 prog=98]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=98]
- [1x] No preset found on channel 6 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 6 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=64]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=64]
- [1x] No preset found on channel 0 [bank=0 prog=115]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=115]
- [1x] No preset found on channel 0 [bank=0 prog=48]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=48]
- [1x] No preset found on channel 0 [bank=0 prog=18]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=18]
- [1x] No preset found on channel 0 [bank=0 prog=117]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=117]
- [1x] No preset found on channel 0 [bank=0 prog=62]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=62]
- [1x] No preset found on channel 0 [bank=0 prog=60]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=60]
- [1x] No preset found on channel 0 [bank=0 prog=116]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=116]
- [1x] No preset found on channel 0 [bank=0 prog=8]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=8]
- [1x] No preset found on channel 0 [bank=0 prog=17]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=17]
- [1x] No preset found on channel 0 [bank=0 prog=77]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=77]
- [1x] No preset found on channel 0 [bank=0 prog=2]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=2]
- [1x] No preset found on channel 13 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 13 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=59]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=59]
- [1x] No preset found on channel 2 [bank=0 prog=69]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=69]
- [1x] No preset found on channel 0 [bank=0 prog=25]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=25]
- [1x] No preset found on channel 0 [bank=0 prog=90]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=90]
- [1x] No preset found on channel 0 [bank=0 prog=67]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=67]
- [1x] No preset found on channel 0 [bank=0 prog=73]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=73]
- [1x] No preset found on channel 0 [bank=0 prog=82]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=82]
- [1x] No preset found on channel 4 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 4 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=99]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=99]
- [1x] No preset found on channel 0 [bank=0 prog=121]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=121]
- [1x] No preset found on channel 0 [bank=0 prog=14]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=14]
- [1x] No preset found on channel 0 [bank=0 prog=105]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=105]
- [1x] No preset found on channel 0 [bank=0 prog=72]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=72]
- [1x] No preset found on channel 0 [bank=0 prog=45]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=45]
- [1x] No preset found on channel 0 [bank=0 prog=75]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=75]
- [1x] No preset found on channel 0 [bank=0 prog=55]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=55]
- [1x] No preset found on channel 8 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 8 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=101]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=101]
- [1x] No preset found on channel 14 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 14 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=7]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=7]
- [1x] No preset found on channel 0 [bank=0 prog=68]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=68]
- [1x] No preset found on channel 3 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 3 [bank=0 prog=81]
- [1x] No preset found on channel 10 [bank=0 prog=81]
  - 6: fluidsynth: warning: No preset found on channel 10 [bank=0 prog=81]
- [1x] No preset found on channel 0 [bank=0 prog=93]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=93]
- [1x] No preset found on channel 0 [bank=0 prog=42]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=42]
- [1x] No preset found on channel 0 [bank=0 prog=31]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=31]
- [1x] No preset found on channel 0 [bank=0 prog=33]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=33]
- [1x] No preset found on channel 2 [bank=0 prog=0]
  - 6: fluidsynth: warning: No preset found on channel 2 [bank=0 prog=0]
- [1x] No preset found on channel 0 [bank=0 prog=126]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=126]
- [1x] No preset found on channel 0 [bank=0 prog=96]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=96]
- [1x] No preset found on channel 0 [bank=0 prog=76]
  - 6: fluidsynth: warning: No preset found on channel 0 [bank=0 prog=76]

