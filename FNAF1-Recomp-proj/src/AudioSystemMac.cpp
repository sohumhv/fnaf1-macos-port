/**
 * AudioSystemMac.cpp: SDL3 playback backend for the native macOS target.
 */

#include "AudioSystem.h"
#include "PakLoader.h"
#include <SDL3/SDL.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>

namespace fnaf {

static const int MAX_VOICES = 16;

static PakLoadedSound* FindSoundCompat(PakLoader* pak, const char* name)
{
    PakLoadedSound* snd = pak->FindSound(name);
    if (snd || strncmp(name, "snd_", 4) == 0) return snd;
    if (strlen(name) > 59) return 0;
    char full[64];
    memcpy(full, "snd_", 4);
    strcpy(full + 4, name);
    return pak->FindSound(full);
}

static bool SoundNameMatches(const char* canonical, const char* requested)
{
    if (strcmp(canonical, requested) == 0) return true;
    return strncmp(canonical, "snd_", 4) == 0 &&
           strncmp(requested, "snd_", 4) != 0 &&
           strcmp(canonical + 4, requested) == 0;
}

AudioSystem::AudioSystem()
    : m_deviceId(0)
    , m_outputFormat(0)
    , m_outputChannels(0)
    , m_outputSampleRate(0)
    , m_slotCount(MAX_VOICES)
    , m_ok(false)
{
    for (int i = 0; i < 32; ++i) m_channelVolumeDb[i] = 0.0f;
    for (int i = 0; i < 32; ++i) m_channelPan[i] = 0.0f;
    for (int i = 0; i < MAX_VOICES; ++i) {
        m_slots[i].voice = 0;
        m_slots[i].name[0] = '\0';
        m_slots[i].channel = -1;
        m_slots[i].pan = 0.0f;
        m_slots[i].sourceChannels = 1;
        ResetDecodedAudio(m_slots[i].decoded);
        m_slots[i].audioData = 0;
        m_slots[i].audioSize = 0;
        m_slots[i].looping = false;
        m_slots[i].inUse = false;
    }
}

AudioSystem::~AudioSystem()
{
    Shutdown();
}

bool AudioSystem::Init()
{
    if (m_ok) return true;

    SDL_AudioSpec desired;
    SDL_zero(desired);
    desired.format = SDL_AUDIO_F32;
    desired.channels = 2;
    desired.freq = 48000;

    const SDL_AudioDeviceID device =
        SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &desired);
    if (device == 0) {
        std::printf("AudioSystem: SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_AudioSpec actual;
    if (!SDL_GetAudioDeviceFormat(device, &actual, 0)) {
        std::printf("AudioSystem: SDL_GetAudioDeviceFormat failed: %s\n",
                    SDL_GetError());
        SDL_CloseAudioDevice(device);
        return false;
    }

    m_deviceId = (u32)device;
    m_outputFormat = (u32)actual.format;
    m_outputChannels = (u32)actual.channels;
    m_outputSampleRate = (u32)actual.freq;
    if (!SDL_ResumeAudioDevice(device)) {
        std::printf("AudioSystem: SDL_ResumeAudioDevice failed: %s\n",
                    SDL_GetError());
        SDL_CloseAudioDevice(device);
        m_deviceId = 0;
        m_outputFormat = m_outputChannels = m_outputSampleRate = 0;
        return false;
    }

    m_ok = true;
    std::printf("AudioSystem: SDL3 audio ready (%d Hz, %d channels)\n",
                actual.freq, actual.channels);
    return true;
}

void AudioSystem::FreeSlot(int idx)
{
    if (idx < 0 || idx >= m_slotCount) return;
    VoiceSlot& slot = m_slots[idx];
    if (slot.voice) {
        SDL_AudioStream* stream = (SDL_AudioStream*)slot.voice;
        SDL_UnbindAudioStream(stream);
        SDL_DestroyAudioStream(stream);
        slot.voice = 0;
    }
    slot.name[0] = '\0';
    slot.channel = -1;
    slot.pan = 0.0f;
    slot.sourceChannels = 1;
    slot.audioData = 0;
    slot.audioSize = 0;
    slot.looping = false;
    FreeDecodedAudio(slot.decoded);
    slot.inUse = false;
}

void AudioSystem::Shutdown()
{
    if (!m_ok) return;
    for (int i = 0; i < m_slotCount; ++i) FreeSlot(i);
    if (m_deviceId) SDL_CloseAudioDevice((SDL_AudioDeviceID)m_deviceId);
    m_deviceId = 0;
    m_outputFormat = m_outputChannels = m_outputSampleRate = 0;
    m_ok = false;
}

void AudioSystem::Tick()
{
    if (!m_ok) return;
    for (int i = 0; i < m_slotCount; ++i) {
        VoiceSlot& slot = m_slots[i];
        if (!slot.inUse || !slot.voice) continue;

        SDL_AudioStream* stream = (SDL_AudioStream*)slot.voice;
        const int queued = SDL_GetAudioStreamQueued(stream);
        if (queued < 0) {
            std::printf("AudioSystem: SDL_GetAudioStreamQueued failed: %s\n",
                        SDL_GetError());
            FreeSlot(i);
            continue;
        }
        if (!slot.looping) {
            if (queued == 0) FreeSlot(i);
            continue;
        }

        const u32 refillThreshold = slot.audioSize / 2u;
        if ((u32)queued < refillThreshold &&
            !SDL_PutAudioStreamData(stream, slot.audioData, (int)slot.audioSize)) {
            std::printf("AudioSystem: loop refill failed: %s\n", SDL_GetError());
            FreeSlot(i);
        }
    }
}

bool AudioSystem::PlayInternal(PakLoader* pak, const char* sndName, bool loop,
                               float volume, int channel)
{
    if (!m_ok || !pak || !sndName || !sndName[0]) return false;

    PakLoadedSound* sound = FindSoundCompat(pak, sndName);
    if (!sound) {
        std::printf("AudioSystem: sound not found: %s\n", sndName);
        return false;
    }
    if (!sound->data || sound->dataSize == 0) return false;

    const u8* audioData = sound->data;
    u32 audioSize = sound->dataSize;
    u32 sampleRate = sound->sampleRate ? sound->sampleRate : 22050;
    u32 channels = sound->channels ? sound->channels : 1;
    DecodedAudio decoded;
    ResetDecodedAudio(decoded);

    if (sound->format != 0 && sound->pakFmt == 0) {
        std::printf("AudioSystem: %s is not playable PCM\n", sndName);
        return false;
    }
    if (sound->format != 0) {
        if (!DecodeAudioMemory(sound->data, sound->dataSize, decoded)) {
            std::printf("AudioSystem: cannot decode %s (pak fmt=%u)\n",
                        sndName, sound->pakFmt);
            return false;
        }
        audioData = decoded.data;
        audioSize = decoded.dataSize;
        sampleRate = decoded.sampleRate;
        channels = decoded.channels;
    }

    if (audioSize > 0x7FFFFFFFu || channels == 0 || channels > 2 ||
        sampleRate == 0 || sampleRate > 0x7FFFFFFFu) {
        FreeDecodedAudio(decoded);
        std::printf("AudioSystem: unsupported PCM format for %s\n", sndName);
        return false;
    }

    int slotIndex = -1;
    for (int i = 0; i < m_slotCount; ++i) {
        if (!m_slots[i].inUse) {
            slotIndex = i;
            break;
        }
    }
    if (slotIndex < 0) {
        slotIndex = 0;
        FreeSlot(slotIndex);
    }

    SDL_AudioSpec sourceSpec;
    SDL_zero(sourceSpec);
    sourceSpec.format = SDL_AUDIO_S16;
    sourceSpec.channels = (int)channels;
    sourceSpec.freq = (int)sampleRate;

    SDL_AudioSpec outputSpec;
    SDL_zero(outputSpec);
    outputSpec.format = (SDL_AudioFormat)m_outputFormat;
    outputSpec.channels = (int)m_outputChannels;
    outputSpec.freq = (int)m_outputSampleRate;

    SDL_AudioStream* stream = SDL_CreateAudioStream(&sourceSpec, &outputSpec);
    if (!stream) {
        std::printf("AudioSystem: SDL_CreateAudioStream failed: %s\n",
                    SDL_GetError());
        FreeDecodedAudio(decoded);
        return false;
    }
    if (!SDL_BindAudioStream((SDL_AudioDeviceID)m_deviceId, stream)) {
        std::printf("AudioSystem: SDL_BindAudioStream failed: %s\n",
                    SDL_GetError());
        SDL_DestroyAudioStream(stream);
        FreeDecodedAudio(decoded);
        return false;
    }

    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    if (!SDL_SetAudioStreamGain(stream, volume) ||
        !SDL_PutAudioStreamData(stream, audioData, (int)audioSize) ||
        (!loop && !SDL_FlushAudioStream(stream))) {
        std::printf("AudioSystem: queueing %s failed: %s\n",
                    sndName, SDL_GetError());
        SDL_UnbindAudioStream(stream);
        SDL_DestroyAudioStream(stream);
        FreeDecodedAudio(decoded);
        return false;
    }

    static const bool trace = std::getenv("FNAF_PLAYTEST") != 0;
    if (trace)
        std::printf("[pt] audio play %s ch=%d loop=%d gain=%.2f bytes=%u\n",
                    sound->name, channel, loop ? 1 : 0, volume, audioSize);

    VoiceSlot& slot = m_slots[slotIndex];
    slot.voice = stream;
    slot.inUse = true;
    slot.channel = channel;
    slot.pan = (channel >= 0 && channel < 32) ? m_channelPan[channel] : 0.0f;
    slot.sourceChannels = channels;
    slot.audioData = audioData;
    slot.audioSize = audioSize;
    slot.looping = loop;
    slot.decoded = decoded;
    ResetDecodedAudio(decoded);
    strncpy(slot.name, sound->name, sizeof(slot.name) - 1);
    slot.name[sizeof(slot.name) - 1] = '\0';
    return true;
}

bool AudioSystem::Play(PakLoader* pak, const char* sndName, bool loop,
                       float volume)
{
    return PlayInternal(pak, sndName, loop, volume, -1);
}

bool AudioSystem::PlayOnChannel(PakLoader* pak, const char* sndName, bool loop,
                                int channel)
{
    if (channel >= 0) {
        for (int i = 0; i < m_slotCount; ++i) {
            if (m_slots[i].inUse && m_slots[i].channel == channel) FreeSlot(i);
        }
    }
    return PlayInternal(pak, sndName, loop,
                        DbToAmplitude(GetChannelVolume(channel)), channel);
}

void AudioSystem::SetChannelVolume(int channel, float volumeDb)
{
    if (channel < 0 || channel >= 32) return;
    if (volumeDb < -100.0f) volumeDb = -100.0f;
    if (volumeDb > 0.0f) volumeDb = 0.0f;
    m_channelVolumeDb[channel] = volumeDb;
    const float gain = DbToAmplitude(volumeDb);
    for (int i = 0; i < m_slotCount; ++i) {
        VoiceSlot& slot = m_slots[i];
        if (slot.inUse && slot.channel == channel && slot.voice &&
            !SDL_SetAudioStreamGain((SDL_AudioStream*)slot.voice, gain)) {
            std::printf("AudioSystem: channel gain update failed: %s\n",
                        SDL_GetError());
        }
    }
}

float AudioSystem::GetChannelVolume(int channel) const
{
    if (channel < 0 || channel >= 32) return 0.0f;
    return m_channelVolumeDb[channel];
}

void AudioSystem::SetChannelPan(int channel, float pan)
{
    if (channel < 0 || channel >= 32) return;
    if (pan < -1.0f) pan = -1.0f;
    if (pan > 1.0f) pan = 1.0f;
    m_channelPan[channel] = pan;
    if (pan != 0.0f)
        std::printf("AudioSystem: channel panning is not used by the macOS FNAF1 target\n");
}

float AudioSystem::GetChannelPan(int channel) const
{
    if (channel < 0 || channel >= 32) return 0.0f;
    return m_channelPan[channel];
}

void AudioSystem::Stop(const char* sndName)
{
    if (!m_ok || !sndName) return;
    for (int i = 0; i < m_slotCount; ++i) {
        if (m_slots[i].inUse && SoundNameMatches(m_slots[i].name, sndName))
            FreeSlot(i);
    }
}

void AudioSystem::StopAll()
{
    for (int i = 0; i < m_slotCount; ++i) FreeSlot(i);
}

bool AudioSystem::IsPlaying(const char* sndName) const
{
    if (!m_ok || !sndName) return false;
    for (int i = 0; i < m_slotCount; ++i) {
        if (m_slots[i].inUse && SoundNameMatches(m_slots[i].name, sndName))
            return true;
    }
    return false;
}

} // namespace fnaf
