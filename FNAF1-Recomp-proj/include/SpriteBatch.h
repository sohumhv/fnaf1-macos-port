/**
 * Five Nights at Freddy's 1 — Recompilation
 * SpriteBatch.h: 2D sprite batch for macOS Metal
 *
 * Shaders are compiled at runtime from embedded source (Metal Shading
 * Language), so no external shader files are needed.
 */

#ifndef FNAF_SPRITE_BATCH_H
#define FNAF_SPRITE_BATCH_H

#include "Types.h"


namespace fnaf {

#define MAX_SPRITES_PER_BATCH 2048

// Screen-space quad vertex: ortho matrix applied in the vertex shader.
struct SpriteVertex {
    float x, y, z, w;   // screen-space position (z=0, w=1)
    u32   color;        // D3DCOLOR ARGB
    float u, v;
};

class SpriteBatch {
public:
    SpriteBatch();
    ~SpriteBatch();

    bool Init(void* device);
    void Shutdown();

    // Diagnostics: human-readable reason of the last Init() failure
    // (empty when ready). main.cpp shows it on screen via XShowMessageBoxUI.
    const char* GetInitError() const { return m_initError; }
    bool IsReady() const { return m_ready; }

    void Begin();
    // Metal-only clear-color overload; clears the drawable to the given color.
    void Begin(u32 clearColor);
    void Draw(void* tex, float x, float y, float w, float h,
              float u0, float v0, float u1, float v1,
              u32 color);
    // Draw with default UVs 0,0,1,1
    void Draw(void* tex, float x, float y, float w, float h, u32 color);

    // v2.57: POINT-sampled draw (nearest neighbour) — the title/camera static
    // keeps its coarse 1024px grain when stretched to 1280 (the original's
    // Clickteam default is point sampling; linear blurs the noise soft).
    void DrawPoint(void* tex, float x, float y, float w, float h,
                   float u0, float v0, float u1, float v1,
                   u32 color);

    // Source-alpha additive blending (Clickteam ink effect 9) for the quads
    // drawn until it is switched off again.
    void SetAdditive(bool on);

    // v2.76: a texture-less SOLID rectangle in screen space (the colour is
    // used verbatim: the PS is tex2D(white) * colour = colour). The frame
    // fades (CFT's STDT/FADE) are black overlays that must not depend on
    // any pak asset — F1's fade used to borrow img_23, which only exists in
    // the F1 pak. Colour is 0xAARRGGBB (alpha in the top byte, NOT
    // premultiplied), so black at alpha a is (a<<24).
    void DrawSolid(float x, float y, float w, float h, u32 argb);

    // General-purpose explicit triangle list in screen space (same vertex
    // layout as the quad path).
    // Flushes any queued quads first, so paint order stays exact.
    // (No longer used by the Perspective path -- v2.8 replaced the bent mesh
    // with the render-target + parabola shader.)
    void DrawTriangles(void* tex, const SpriteVertex* verts, int vertexCount);

    // v2.8 clean-room Perspective shader (see GameRender.cpp / RPanorama.fx).
    // The original HWA "Perspective" extension grabs the ALREADY DRAWN flat
    // layer 0 off the screen and re-projects it through a ps_2_0 parabola
    // pixel shader. We mirror that with a 1280x720 render-target capture:
    //   BeginSceneCapture -> (draw layer 0) -> EndSceneCapture (resolves the
    //   off-screen capture into a sampleable texture) -> DrawPerspective (full-
    //   screen parabola pass). Layers 2/3 are drawn flat afterwards.
    bool PerspectiveReady() const { return m_panReady; }
    // v2.66: the perspective geometry is PER GAME (the FNAF1 office object
    // is 1324x754 @(-22,-22) over 1280x720; other games set their own
    // serialized-object size/origin/window before DrawPerspective).
    struct PerspGeom {
        float objW, objH;    // the serialized object size (the capture space)
        float orgX, orgY;    // the object origin vs the window
        float winW, winH;    // the visible window
    };
    void SetPerspectiveGeometry(const PerspGeom& g);
    void BeginSceneCapture(u32 clearColor);
    void EndSceneCapture();
    void DrawPerspective(float zoom, float centerY, float curve);

    // Scott Vision (Experimental): resolve the COMPLETE back buffer and draw
    // it through the Deuteranomaly matrix. 0 bypasses the pass; 100 is full.
    void ApplyDeuteranomaly(int percent);

    // Render resolution (the scene is letterboxed onto the window), sample
    // count (1 = off, 4 = MSAA) and v-sync. Call between frames.
    bool ApplyGraphics(int width, int height, int samples, bool vsync);
    int  RenderWidth() const;
    int  RenderSamples() const;

    void End();
    // macOS ends the frame after optional post-processing and presents the
    // SDL-owned Metal drawable here.
    void Present();

private:
    void SetupRenderState();
    void Flush();

    void* m_device;
    void* m_vertices;                 // SpriteVertex[MAX_SPRITES_PER_BATCH*4]
    int   m_vertexCount;
    void* m_currentTexture;
    void* m_vertexShader;
    void* m_pixelShader;
    void* m_vertexDecl;
    void* m_panRT;
    void* m_panTex;
    void* m_panPS;
    void* m_deuteranomalyPS;
    void* m_backRT;
    void* m_whiteTex;
    bool  m_panReady;
    PerspGeom m_perspGeom;   // v2.66: per-game perspective geometry
    bool  m_ready;
    bool  m_capturing;
    bool  m_pointSampling;
    bool  m_additive;
    char  m_initError[192];
};

} // namespace fnaf

#endif // FNAF_SPRITE_BATCH_H
