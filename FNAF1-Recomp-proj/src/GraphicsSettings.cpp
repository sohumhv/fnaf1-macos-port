#include "GraphicsSettings.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace fnaf {

static bool GfxPath(char* path, size_t size)
{
    char* directory = SDL_GetPrefPath("FNAFRecomp", "FNAFRecomp");
    if (!directory) return false;
    snprintf(path, size, "%sfnaf_gfx.ini", directory);
    SDL_free(directory);
    return true;
}

bool GraphicsSettings::Load(GraphicsSettings& out)
{
    out = GraphicsSettings();
    char path[1024];
    if (!GfxPath(path, sizeof(path))) return false;
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        int v = 0;
        if (sscanf(line, "vsync=%d", &v) == 1) out.vsync = v != 0;
        else if (sscanf(line, "resolution=%d", &v) == 1) out.resolution = Clamp(v);
        else if (sscanf(line, "aa=%d", &v) == 1) out.aa = v == 1 ? 1 : 0;
        else if (sscanf(line, "fullscreen=%d", &v) == 1) out.fullscreen = v != 0;
    }
    fclose(f);
    return true;
}

bool GraphicsSettings::Save(const GraphicsSettings& in)
{
    char path[1024];
    if (!GfxPath(path, sizeof(path))) return false;
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "vsync=%d\nresolution=%d\naa=%d\nfullscreen=%d\n",
            in.vsync ? 1 : 0, in.resolution, in.aa, in.fullscreen ? 1 : 0);
    fclose(f);
    return true;
}

} // namespace fnaf
