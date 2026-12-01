# Duke3D module licensing record

## Source boundary

The supplied Duke3D v1.5 archive identifies the original game source as GPL
software. Its `README.TXT` says the original game data files remain under
3D Realms' separate terms and must not be redistributed. The source-file
headers in `source/` state GPL version 2 or, at the recipient's choice, any
later version.

This module contains new C++ code written for the BuildGameSDK. No original
Duke3D source file, original game script, map, ART archive, sound, music or
other game data is copied into this directory. The archive was used to confirm
its release terms and to identify the size and broad parts of the porting task;
its game implementation files were not used as a code template.

This record does not certify a formal clean-room process. The same work session
had access to the archive's file inventory and licensing notices. A strict
clean-room process would keep the implementation author away from the original
source and give them only a separately prepared behavior and format
specification. For a commercial release, keep that separation and the review
record documented.

## Dual-licensing requirements

The engine archive contains a GPL version 3 license document at
`.github/LICENSE.md`, but it does not contain a clear root-level licensing
policy or a contributor-rights policy. Confirm the intended scope of that
license before publishing this module.

A separate commercial license can be offered only for code whose copyright
the commercial licensor controls. Before enabling dual licensing:

1. Identify the copyright holder for every project-owned file.
2. Obtain contributor copyright assignments or a signed agreement that gives
the project owner the rights needed to offer a commercial license.
3. Keep third-party code and its required notices under its own license.
4. Keep original Duke3D source and original game data out of this module unless
   you have separate permission and have completed a license review.
5. Publish the exact commercial license terms and a clear per-file license
   notice. Do not use an undefined `LicenseRef` as a substitute for those terms.
6. Have a software licensing lawyer review the final distribution, especially
   the relationship between the game DLL, the GPL-licensed engine and any
   bundled third-party libraries.

The current implementation should be treated as project code under the
project's confirmed license. This file is a licensing record, not a commercial
license grant and not legal advice.
