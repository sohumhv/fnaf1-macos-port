#import "MacMetalContext.h"

#include "SpriteBatch.h"
#include "TextRenderer.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>

static bool CheckTextureUpload(MacMetalContext* context, const char* name,
                               unsigned int width, unsigned int height,
                               unsigned int format, unsigned int bytesPerRow,
                               const unsigned char* input,
                               unsigned int inputSize,
                               MTLPixelFormat expectedFormat,
                               const unsigned char* expected,
                               unsigned int expectedSize)
{
    void* handle = MacMetalCreateTexture(context, width, height, format,
                                         input, inputSize);
    if (!handle) {
        std::fprintf(stderr, "%s texture creation failed\n", name);
        return false;
    }

    id<MTLTexture> texture = (__bridge id<MTLTexture>)handle;
    unsigned char actual[16];
    bool matches = texture.width == width && texture.height == height &&
                   texture.pixelFormat == expectedFormat &&
                   expectedSize <= sizeof(actual);
    if (matches) {
        std::memset(actual, 0, sizeof(actual));
        [texture getBytes:actual
              bytesPerRow:bytesPerRow
               fromRegion:MTLRegionMake2D(0, 0, width, height)
              mipmapLevel:0];
        matches = std::memcmp(actual, expected, expectedSize) == 0;
    }
    MacMetalReleaseTexture(handle);
    if (!matches) std::fprintf(stderr, "%s texture contents or dimensions differ\n", name);
    return matches;
}

static bool CheckMetalTextureUploads(MacMetalContext* context)
{
    const unsigned char rgbaInput[] = {
        255, 0, 0, 255, 0, 255, 0, 128,
        0, 0, 255, 64, 255, 255, 255, 0
    };
    const unsigned char dxt1Pak[] = {
        0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char dxt1Metal[] = {
        0x00, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char dxt5Pak[] = {
        0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char dxt5Metal[] = {
        0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    return CheckTextureUpload(context, "RGBA8", 2, 2, 3, 8,
                              rgbaInput, sizeof(rgbaInput),
                              MTLPixelFormatRGBA8Unorm, rgbaInput,
                              sizeof(rgbaInput)) &&
           CheckTextureUpload(context, "DXT1", 4, 4, 0, 8,
                              dxt1Pak, sizeof(dxt1Pak),
                              MTLPixelFormatBC1_RGBA, dxt1Metal,
                              sizeof(dxt1Metal)) &&
           CheckTextureUpload(context, "DXT5", 4, 4, 2, 16,
                              dxt5Pak, sizeof(dxt5Pak),
                              MTLPixelFormatBC3_RGBA, dxt5Metal,
                              sizeof(dxt5Metal));
}

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Metal sprite-batch test", 640, 360,
                                           SDL_WINDOW_METAL);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    MacMetalContext* context = MacMetalCreateContext(window);
    if (!context) {
        std::fprintf(stderr, "Metal context creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    if (!CheckMetalTextureUploads(context)) {
        MacMetalDestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    fnaf::SpriteBatch batch;
    if (!batch.Init(context)) {
        std::fprintf(stderr, "Metal SpriteBatch initialization failed: %s\n",
                     batch.GetInitError());
        MacMetalDestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    fnaf::TextRenderer text;
    if (!text.Init(context, &batch, 26)) {
        std::fprintf(stderr, "Metal text atlas initialization failed\n");
        batch.Shutdown();
        MacMetalDestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    batch.Begin(0xFF101820u);
    batch.DrawSolid(40.0f, 40.0f, 200.0f, 120.0f, 0xFFE04030u);
    text.DrawText(40, 200, "Metal text atlas: FNAF1", 0xFFFFFFFFu);
    batch.End();
    batch.Present();
    SDL_Delay(50);
    text.Shutdown();
    batch.Shutdown();
    MacMetalDestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::puts("Metal sprite-batch smoke test passed.");
    return 0;
}
