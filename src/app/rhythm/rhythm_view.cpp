#include "app/rhythm/rhythm_view.h"
#include "app/hud_style.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
    constexpr double kFadeIn = .3, kFadeOut = .18, kPointsLast = .75;  // seconds
    constexpr float kFarRing = 2.6f;  // the timing ring starts this many times larger than the orb

    ImU32 white(float alpha) { return IM_COL32(255, 255, 255, int(255 * std::clamp(alpha, 0.f, 1.f))); }

    // A line that can be seen over a white video too.
    void ring(ImDrawList* dl, ImVec2 c, float r, float thickness, float alpha) {
        dl->AddCircle(c, r, IM_COL32(0, 0, 0, int(90 * alpha)), 0, thickness * 2);
        dl->AddCircle(c, r, white(alpha), 0, thickness);
    }
}

void drawPoints(ImDrawList* dl, const VideoArea& area, const Orb& o, const OrbState& s, double time) {
    const float f = float((time - s.doneAt) / kPointsLast), height = area.size.y;
    if (s.result == Judgement::None || s.result == Judgement::Miss || f < 0 || f > 1) return;
    char b[16];
    std::snprintf(b, sizeof b, "%d", s.points);
    const int alpha = int(255 * std::min(1.f, (1 - f) * 2.5f));
    const ImU32 color = s.result == Judgement::Perfect ? (hud::kGold & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, alpha) : IM_COL32(255, 255, 255, alpha);
    const ImVec2 c = area.at(o.x, o.y);
    hud::draw(hud::Font::Number, {c.x, c.y - height * .025f * f}, height * .07f, color, b, dl);
}

ImVec2 videoCut(const VideoPlayer& video) {
    const float wide = video.aspect() / kVideoAspect;
    return {wide > 1 ? (1 - 1 / wide) / 2 : 0, wide < 1 ? (1 - wide) / 2 : 0};
}

void drawVideo(ImDrawList* dl, const VideoArea& area, const VideoPlayer& video) {
    const ImVec2 end = area.at(1, 1);
    if (!video.image()) {
        dl->AddRectFilled(area.pos, end, IM_COL32(12, 12, 16, 255));
        return;
    }
    const ImVec2 cut = videoCut(video);
    dl->AddImage(ImTextureID(reinterpret_cast<intptr_t>(video.image())), area.pos, end, cut, {1 - cut.x, 1 - cut.y});
}

bool isVisible(const Beatmap& map, const Orb& o, double time) {
    return time >= o.time - map.approach / 1000 && time <= o.end() + kFadeOut;
}

namespace {
    void drawOrb(ImDrawList* dl, const VideoArea& area, const Beatmap& map, const Orb& o, double time) {
        const double approach = map.approach / 1000, appears = o.time - approach;
        const ImVec2 c = area.at(o.x, o.y);
        const float height = area.size.y, r = map.size * height, line = std::max(1.5f, height * .0042f);
        const bool isHold = o.type == OrbType::Hold, holding = isHold && time >= o.time && time <= o.end();
        float alpha = float(std::clamp((time - appears) / std::min(kFadeIn, approach * .5), 0., 1.));
        if (time > o.end()) alpha = float(1 - (time - o.end()) / kFadeOut);
        if (alpha <= 0) return;
        dl->AddCircleFilled(c, r, IM_COL32(0, 0, 0, int(70 * alpha)));
        ring(dl, c, r, line, alpha);
        if (isHold) {
            ring(dl, c, r * .72f, line * .6f, alpha * .8f);
            if (holding) {
                const float done = float(std::clamp((time - o.time) / (o.hold / 1000), 0., 1.));
                dl->AddCircleFilled(c, r * .72f, white(.35f));
                dl->PathArcTo(c, r * .86f, -1.5707963f, -1.5707963f + 6.2831853f * done, 64);
                dl->PathStroke(IM_COL32(255, 214, 92, 255), r * .2f);
            }
        }
        if (time < o.time) {
            const float left = float((o.time - time) / approach);
            ring(dl, c, r * (1 + (kFarRing - 1) * left), line * .8f, alpha * .9f);
        }
    }
}

void drawOrbs(ImDrawList* dl, const VideoArea& area, const Beatmap& map, double time) {
    // the next one to shoot stays on top
    for (size_t i = map.orbs.size(); i-- > 0;)
        if (isVisible(map, map.orbs[i], time)) drawOrb(dl, area, map, map.orbs[i], time);
}
