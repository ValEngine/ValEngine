// The icons of keys and of the mouse of the game (Shared_Keyboard_Prompt and Shared_Mouse_Prompt, in the white look of the replays).
#pragma once
#include "app/game_hud/hud_art.h"

namespace keyIcon {
    inline constexpr float kHeight = 32;
    float width(const HudArt& art, int key);  // key: as in keys.h
    // the one of the prompts in the world (KeyboardKeyBTN), as wide as tall. grown: times its size
    void boxed(HudArt& art, int key, ImVec2 at, float grown);
    void draw(HudArt& art, int key, ImVec2 at, float alpha = 1);  // at: top left corner
}
