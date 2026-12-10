#include "AppRegistry.h"
#include "AppModules.h"

#include <SDL3/SDL.h>
#include <cstdio>

namespace fnaf {

static FNaF1Module s_fnaf1;

i32 AppRegistry_Count() {
    return 1;
}

AppModule* AppRegistry_Get(i32 index) {
    return index == 0 ? &s_fnaf1 : 0;
}

AppModule* AppRegistry_Active() {
    return &s_fnaf1;
}

void AppRegistry_SetActive(i32 index) {
    (void)index;
}

void AppRegistry_ScanPaks(bool* found, i32 maxCount) {
    if (!found || maxCount <= 0) return;
    for (i32 i = 0; i < maxCount; ++i) found[i] = false;

    const char* basePath = SDL_GetBasePath();
    char path[1024];
    std::snprintf(path, sizeof(path), "%s%s",
                  basePath ? basePath : "./", s_fnaf1.PakName());
    path[sizeof(path) - 1] = '\0';
    FILE* pak = std::fopen(path, "rb");
    if (pak) {
        found[0] = true;
        std::fclose(pak);
    }
}

} // namespace fnaf
