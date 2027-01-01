// The open place of the rhythm mode: a night sky with a galaxy, the platform where the player stands and the orbs, all made by
// the video card from formulas. The sky is painted once; each frame only reads it.
#pragma once
#include "engine/render/renderer.h"
#include "game/maps/level.h"
#include "game/rhythm/spectrum.h"
#include <vector>

class SpaceScene {
public:
    // How one orb looks at this instant.
    struct Ball {
        Vec3 center;
        float radius = 0;
        bool isHold = false, isHeld = false, isCovered = false, isMissed = false;
        float opacity = 1;
        float ring = -1;  // timing ring: 1 when the orb appears, 0 at its timing; negative: none
        float left = 1;  // how much of the hold is left, 0 to 1
        float brokenFor = -1;  // seconds; negative: whole
    };
    static constexpr size_t kMaxBalls = 24;
    static constexpr float kBreakLasts = .6f;  // seconds

    bool init(Renderer& renderer, const WallScreen& wall, std::string& error);
    // music: how strong the sound is now, for the equalizer on the horizon
    void drawPlace(Renderer& renderer, const Camera& view, float exposure, double time, const Spectrum::Levels& music);
    void drawBalls(Renderer& renderer, const Camera& view, float exposure, double time, const std::vector<Ball>& balls);  // the last on top
    // The place seen straight ahead, cut exactly where the orbs can be: the background of the editor. Painted the first time.
    ID3D11ShaderResourceView* still(ID3D11DeviceContext* ctx);

private:
    template <class T> using P = Microsoft::WRL::ComPtr<T>;

    struct Program {
        P<ID3D11VertexShader> vs;
        P<ID3D11PixelShader> ps;
    };
    struct Constants;

    void paintSky(ID3D11DeviceContext* x);
    Constants constantsFor(const Camera& view, float aspect, float exposure, double time) const;
    void bind(ID3D11DeviceContext* x, const Constants& c);
    void place(ID3D11DeviceContext* x);
    void run(ID3D11DeviceContext* x, const Program& p, ID3D11DepthStencilState* depth, bool blends, UINT vertices, UINT instances = 1);

    WallScreen wall_;
    Program paint_, sky_, music_, floor_, walls_, rocks_, balls_, pieces_, still_;
    P<ID3D11Buffer> cb_;
    P<ID3D11Texture2D> cube_;
    P<ID3D11ShaderResourceView> srvCube_, srvStill_;
    P<ID3D11SamplerState> sa_;
    P<ID3D11BlendState> blend_;
    P<ID3D11DepthStencilState> writes_, reads_, ignores_;
    P<ID3D11RasterizerState> rs_;
};
