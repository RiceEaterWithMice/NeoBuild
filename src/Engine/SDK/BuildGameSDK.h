/**
 * @file BuildGameSDK.h
 * @brief Collects the public headers and types used to build a game module.
 */
#pragma once

// Convenience include for game-module developers. These are engine-owned
// services exposed through BuildGameImports; a game DLL does not instantiate
// or statically compile another copy of the engine runtime.
#include "BuildGame.h"
#include "../Core/BuildWorld.h"
#include "../Resources/BuildFileSystem.h"
#include "../Resources/BuildCompression.h"
#include "../Assets/BuildAssetManager.h"
#include "../Assets/BuildArtManager.h"
#include "../Assets/BuildMapManager.h"
#include "../Assets/BuildPaletteManager.h"
#include "../Geometry/BuildGeometry.h"
#include "../Geometry/BuildPortalVisibility.h"
#include "../Geometry/BuildSpriteSystem.h"
#include "../Core/BuildGameInterfaces.h"
#include "../Systems/BuildCache.h"
#include "../Systems/BuildTimer.h"
#include "../Systems/BuildInputSystem.h"
#include "../Systems/BuildNetwork.h"
#include "../Core/BuildMirrorSystem.h"
#include "../Systems/BuildVoxelSystem.h"
#include "../Systems/BuildAnmPlayer.h"
