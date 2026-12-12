#include "AudioSystem.h"
#include "PakLoader.h"
#include "PlatformCompat.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <unistd.h>

static void WriteBE32(FILE* file, unsigned int value)
{
    std::fputc((value >> 24) & 0xFF, file);
    std::fputc((value >> 16) & 0xFF, file);
    std::fputc((value >> 8) & 0xFF, file);
    std::fputc(value & 0xFF, file);
}

static bool WriteTestPak(const char* path)
{
    const unsigned int samples = 4800;
    const unsigned int dataSize = samples * 2;
    FILE* file = std::fopen(path, "wb");
    if (!file) return false;

    WriteBE32(file, 0x464E4146u);
    WriteBE32(file, 1);
    WriteBE32(file, 0);
    WriteBE32(file, 1);
    WriteBE32(file, 0);
    WriteBE32(file, 0);
    WriteBE32(file, 64);
    WriteBE32(file, 80);

    WriteBE32(file, 64);
    WriteBE32(file, 80);
    WriteBE32(file, dataSize);
    WriteBE32(file, 0);
    WriteBE32(file, 48000);
    WriteBE32(file, 1);
    WriteBE32(file, 0);
    WriteBE32(file, 0);
    std::fwrite("snd_test", 1, 9, file);
    while (std::ftell(file) < 80) std::fputc(0, file);

    for (unsigned int i = 0; i < samples; ++i) {
        const short sample = ((i / 54) & 1) ? (short)-1000 : (short)1000;
        const unsigned short bits = (unsigned short)sample;
        std::fputc(bits & 0xFF, file);
        std::fputc((bits >> 8) & 0xFF, file);
    }

    const bool okay = std::ferror(file) == 0;
    std::fclose(file);
    return okay;
}

int main()
{
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        std::fprintf(stderr, "SDL audio init failed: %s\n", SDL_GetError());
        return 1;
    }

    char path[128];
    fnaf::Snprintf(path, sizeof(path), "/tmp/fnaf-macos-audio-%ld.pak",
                   (long)getpid());
    if (!WriteTestPak(path)) {
        std::fprintf(stderr, "Could not write synthetic test pak\n");
        SDL_Quit();
        return 1;
    }

    int result = 0;
    {
        fnaf::PakLoader pak;
        fnaf::AudioSystem audio;
        if (!pak.Load(path, (void*)1)) {
            std::fprintf(stderr, "Synthetic pak failed to load\n");
            result = 1;
        } else {
            fnaf::PakLoadedSound* sound = pak.GetSound(0);
            if (!sound || sound->format != 0 ||
                sound->data[0] != 0xE8 || sound->data[1] != 0x03) {
                std::fprintf(stderr, "macOS PCM data is not little-endian PCM16\n");
                result = 1;
            } else if (!audio.Init()) {
                std::fprintf(stderr, "SDL audio backend failed to initialize\n");
                result = 1;
            } else if (!audio.Play(&pak, "snd_test", false, 1.0f)) {
                std::fprintf(stderr, "SDL audio backend could not queue PCM\n");
                result = 1;
            } else {
                SDL_Delay(300);
                audio.Tick();
                if (audio.IsPlaying("snd_test")) {
                    std::fprintf(stderr, "non-looping sound did not finish\n");
                    result = 1;
                }
                if (!audio.PlayOnChannel(&pak, "snd_test", true, 1)) {
                    std::fprintf(stderr, "SDL audio backend could not start loop\n");
                    result = 1;
                } else {
                    SDL_Delay(120);
                    audio.Tick();
                    if (!audio.IsPlaying("snd_test")) {
                        std::fprintf(stderr, "looping sound stopped unexpectedly\n");
                        result = 1;
                    }
                    audio.Stop("snd_test");
                    if (audio.IsPlaying("snd_test")) {
                        std::fprintf(stderr, "stopped sound remained active\n");
                        result = 1;
                    }
                }
            }
        }
        audio.Shutdown();
    }

    std::remove(path);
    SDL_Quit();
    return result;
}
