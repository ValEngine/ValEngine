#include "app/crosshair_view.h"
#include <algorithm>
#include <cmath>

void drawCrosshair(ImDrawList* dl, const CrosshairLayer& m, ImVec2 c, float shot, float movement, float minimum, float top,
    bool round) {
    const auto color = [](unsigned rgb, float op) {
        return IM_COL32(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, int(std::clamp(op, 0.f, 1.f) * 255 + .5f));
    };
    const float g = m.outlineThickness;
    const ImU32 edge = color(0, m.outlineOpacity);
    CrosshairLayer only = m;
    if (round) {
        only.inside.shows = only.outside.shows = false;
        const CrosshairLines& l = m.inside;
        const float r = std::max(2.f, shot + movement), e = std::max(1.f, l.thickness);
        if (m.outline) {
            dl->AddCircle(c, r + e / 2 + g / 2, edge, 96, g);
            if (r - e / 2 - g / 2 > 1) dl->AddCircle(c, r - e / 2 - g / 2, edge, 96, g);
        }
        dl->AddCircle(c, r, color(m.finalColor(), l.opacity), 96, e);
    }
    const auto tr = crosshairStrokes(only, c.x, c.y, shot, movement, minimum, top);
    if (m.outline)
        for (const Trace& t : tr) {
            // borders first: one stroke's border does not cover its neighbor
            const ImU32 b = t.top ? color(0, m.outlineOpacity * top) : edge;
            dl->AddRectFilled({t.x0 - g, t.y0 - g}, {t.x1 + g, t.y0}, b);
            dl->AddRectFilled({t.x0 - g, t.y1}, {t.x1 + g, t.y1 + g}, b);
            dl->AddRectFilled({t.x0 - g, t.y0}, {t.x0, t.y1}, b);
            dl->AddRectFilled({t.x1, t.y0}, {t.x1 + g, t.y1}, b);
        }
    for (const Trace& t : tr) dl->AddRectFilled({t.x0, t.y0}, {t.x1, t.y1}, color(m.finalColor(), t.opacity));
}

void drawScopeDot(ImDrawList* dl, const ScopeCrosshair& scope, ImVec2 center, float height) {
    const unsigned c = scope.finalColor();
    dl->AddCircleFilled(center, 2.75f * scope.size * height / 1080,
        IM_COL32(c >> 16 & 255, c >> 8 & 255, c & 255, int(scope.opacity * 255)), 32);
}
