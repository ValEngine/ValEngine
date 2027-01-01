#pragma once
#include "game/ui/crosshair.h"
#include <imgui.h>

// Crosshair around a point. The errors already come in pixels.
void drawCrosshair(ImDrawList* dl, const CrosshairLayer& layer, ImVec2 center, float shot, float movement, float minimum, float top,
    bool round);
// The dot of the sniper scope. height: of the screen, in pixels.
void drawScopeDot(ImDrawList* dl, const ScopeCrosshair& scope, ImVec2 center, float height);
