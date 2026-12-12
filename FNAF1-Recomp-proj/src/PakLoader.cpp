/**
 * PakLoader.cpp: Xbox 360 .pak loader
 */

#include "PakLoader.h"
#include <cstdio>
#include <cstring>
#include <new>          // std::nothrow — the loader NEVER throws: the project
                        // builds without /EHsc, so a throwing new here would
                        // take the whole process down (the v2.92 console
                        // crash was exactly that). Every allocation below is
                        // nothrow and checked.

#include "MacMetalContext.h"
#include <pthread.h>

typedef pthread_mutex_t CRITICAL_SECTION;
typedef void* HANDLE;

static void DeleteCriticalSection(CRITICAL_SECTION* lock)
{
    pthread_mutex_destroy(lock);
}

static void EnterCriticalSection(CRITICAL_SECTION* lock)
{
    pthread_mutex_lock(lock);
}

static void LeaveCriticalSection(CRITICAL_SECTION* lock)
{
    pthread_mutex_unlock(lock);
}

static int SetEvent(HANDLE)
{
    return 0;
}

namespace fnaf {


PakLoader::PakLoader()
    : m_device(0)
    , m_textures(0)
    , m_numTextures(0)
    , m_texHash(0)          // v2.102: name -> index hash
    , m_texHashMask(-1)
    , m_sounds(0)
    , m_numSounds(0)
    , m_pakData(0)
    , m_pakSize(0)
    , m_pakVersion(1)  // default to v1 for backward compat
    , m_owned(0)
    , m_sndRiff(0)
    , m_sndSwapped(0)
    , m_snd8bit(0)
    , m_file(0)            // v2.29 streaming state
    , m_streaming(false)
    , m_swapAll(false)
    , m_voteCount(0)
    , m_thread(0)
    , m_wakeEvent(0)
    , m_cs(0)
    , m_loadCs(0)   // v2.81
    , m_qHead(0)
    , m_qTail(0)
    , m_sQHead(0)
    , m_sQTail(0)
    , m_quit(false)
{
}

// =====================================================================
//  v2.6 sound normalization
//  -------------------------------------------------------------------
//  The pak container is big-endian by convention: the header fields are
//  BE32 (see LoadBE32) and the texture blobs are stored with byte-swapped
//  DXT words (converted back at upload, see ConvertDxtPakToGpu above).
//  Depending on which tool wrote a given fnaf1.pak, the sound payloads
//  inside it may be:
//
//    1) headerless LITTLE-endian PCM16  (what AudioSystem expects)
//    2) headerless BIG-endian PCM16     (played as LE = pure noise!)
//    3) a complete RIFF/WAVE file       (44..172 byte headers: some of the
//                                       original WAVs carry LIST/INFO
//                                       chunks before 'data')
//    4) a RIFF file with byte-swapped payloads
//    5) 8-bit PCM (XSCREAM) presented as 16-bit (noise again)
//
//  NormalizeSounds() runs once at Load() and turns every entry into
//  case 1, so AudioSystem can stay dumb:
//    * SndRiffParse() walks the chunk list when the blob begins with
//      'RIFF'....'WAVE' (chunk sizes may be LE or BE) and re-points the
//      entry at the 'data' payload with the real rate/channels/bits;
//    * 16-bit payloads are byte-order tested by comparing the mean
//      |amplitude| of the stream read BOTH ways (the wrong order moves
//      the near-uniform low bytes into the high position and inflates
//      the amplitude several-fold; measured margin on the real bank is
//      3.1x..88x for 50/51 sounds). The pak votes as a WHOLE so a single
//      loud edge-case sound cannot flip the decision, and the literal
//      white-noise loops (static/static2) do not vote;
//    * 8-bit payloads are expanded to 16-bit into owned buffers
//      (XAudio2 2.x on the 360 has no 8-bit sample format).
// =====================================================================

static u32 SndRdLE32(const u8* p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static u16 SndRdLE16(const u8* p) {
    return (u16)((u32)p[0] | ((u32)p[1] << 8));
}
static u32 SndRdBE32(const u8* p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

struct SndRiffInfo {
    u32 tag;        // 1 = PCM
    u32 channels;
    u32 rate;
    u32 bits;
    u32 dataOff;    // payload offset inside the blob
    u32 dataSize;   // payload size
};

// Walk a RIFF/WAVE chunk list. Tolerates byte-swapped (BE) size fields:
// the first size that fits inside the blob wins.
static bool SndRiffParse(const u8* p, u32 size, SndRiffInfo& out) {
    // A canonical RIFF/WAVE is 44 bytes of header + the payload, and the
    // FNAF paks now carry the COMPLETE WAV blob (the header holds the
    // original rate/channels/bit depth — the same parameters FNAF1 always
    // read from the fmt chunk). 64 used to reject tiny-but-valid sounds.
    if (size < 44) return false;
    if (p[0] != 'R' || p[1] != 'I' || p[2] != 'F' || p[3] != 'F') return false;
    if (p[8] != 'W' || p[9] != 'A' || p[10] != 'V' || p[11] != 'E') return false;

    SndRiffInfo r;
    r.tag = 1; r.channels = 0; r.rate = 0; r.bits = 0;
    r.dataOff = 0; r.dataSize = 0;
    bool gotFmt = false, gotData = false;

    u32 pos = 12;
    while (pos + 8 <= size) {
        const u8* id = p + pos;
        const u32 maxSz = size - pos - 8;
        u32 sz = SndRdLE32(p + pos + 4);
        if (sz > maxSz) {
            // try big-endian size before giving up
            const u32 szBE = SndRdBE32(p + pos + 4);
            if (szBE <= maxSz) sz = szBE;
            else return false;
        }
        if (id[0] == 'f' && id[1] == 'm' && id[2] == 't' && id[3] == ' ' && sz >= 16) {
            const u8* f = p + pos + 8;
            r.tag      = SndRdLE16(f + 0);
            r.channels = SndRdLE16(f + 2);
            r.rate     = SndRdLE32(f + 4);
            r.bits     = SndRdLE16(f + 14);
            gotFmt = true;
            // WAVE_FORMAT_EXTENSIBLE: the real tag hides in SubFormat GUID
            if (r.tag == 0xFFFE && sz >= 40) r.tag = SndRdLE16(f + 24);
        } else if (id[0] == 'd' && id[1] == 'a' && id[2] == 't' && id[3] == 'a') {
            r.dataOff = pos + 8;
            r.dataSize = sz <= (size - r.dataOff) ? sz : (size - r.dataOff);
            gotData = true;
            break;
        }
        pos += 8 + sz + (sz & 1);
    }
    if (!gotFmt || !gotData || r.dataSize == 0) return false;
    if (r.tag != 1) return false;                 // PCM only
    if (r.channels == 0 || r.channels > 2) return false;
    if (r.rate < 3000 || r.rate > 96000) return false;
    if (r.bits != 8 && r.bits != 16) return false;
    out = r;
    return true;
}

// Byte-order probe.
//
// Real audio stores the waveform COARSE value in the high byte and fine
// detail in the low byte. Reading the stream in the wrong order moves the
// (near-uniform, large) low bytes into the high position, which always
// inflates the mean amplitude several-fold. We therefore read the mean
// |sample| BOTH ways; the smaller reading is the true one.
//
// Measured on the real FNaF1 bank (52 sounds, see tools/fix_pak_sounds.py
// report): 50/51 sounds separate by 3.1x..88x. The only near-tie is
// XSCREAM2 (0.97x, a near-full-scale scream) — it abstains here and is
// covered by the pak-wide majority vote instead of its own probe.
//   returns  1 = looks BIG-endian,  0 = looks little-endian,
//           -1 = abstain (silence or ambiguous)
static int SndPcmByteOrderVote(const u8* p, u32 bytes, u32 bits) {
    if (bits == 8) {
        // 8-bit unsigned PCM: values are 0..255, center at 128
        // For unsigned 8-bit, silence is around 128
        const u32 n = bytes;
        if (n < 512) return -1;
        // Actually 8-bit doesn't have byte order issues, it's just bytes
        // But we check if it's treated as 16-bit LE vs BE
        // For 8-bit, there's no byte order issue - return -1 (abstain)
        return -1;
    }
    const u32 n = bytes / 2;
    if (n < 512) return -1;                       // too short to judge
    u32 scan = n < 2000000u ? n : 2000000u;       // cap at ~4 MB of work
    u64 sumLE = 0, sumBE = 0;
    for (u32 i = 0; i < scan; ++i) {
        const u32 lo = p[i * 2 + 0];
        const u32 hi = p[i * 2 + 1];
        // |s16| of the LE reading (v = lo | hi<<8)
        const u32 vLE = lo | (hi << 8);
        sumLE += (vLE & 0x8000) ? (65536u - vLE) : vLE;
        // |s16| of the BE reading (v = hi | lo<<8)
        const u32 vBE = hi | (lo << 8);
        sumBE += (vBE & 0x8000) ? (65536u - vBE) : vBE;
    }
    const f64 le = (f64)sumLE / scan;
    const f64 be = (f64)sumBE / scan;
    if (le < 4.0 && be < 4.0) return -1;          // digital silence
    if (be < le * 0.8) return 1;                  // BE reading much quieter -> stored BE
    if (le < be * 0.8) return 0;                  // LE reading much quieter -> stored LE
    return -1;                                    // near-tie: abstain
}

static void SndSwap16InPlace(u8* p, u32 bytes) {
    const u32 n = bytes / 2;
    for (u32 i = 0; i < n; ++i) {
        u8 t = p[i * 2]; p[i * 2] = p[i * 2 + 1]; p[i * 2 + 1] = t;
    }
}

// Literal white-noise loops: they look like noise in both byte orders and
// must not vote (their name always contains "static").
static bool SndIsLiteralNoise(const char* name) {
    for (const char* s = name; *s; ++s) {
        if (s[0] == 's' && s[1] == 't' && s[2] == 'a' && s[3] == 't' &&
            s[4] == 'i' && s[5] == 'c') return true;
    }
    return false;
}

// The original XSCREAM is the ONLY 8-bit sound in the whole bank
// (115316 u8 samples, see the sound dump). When it arrives headerless the
// pak entry cannot express the bit depth, so match it by name+size.
static bool SndIsKnown8bit(const char* name, u32 bytes) {
    const char* x = "XSCREAM";
    // match "snd_XSCREAM" / "XSCREAM" anywhere in the name
    for (const char* s = name; *s; ++s) {
        int i = 0;
        while (x[i] && s[i] == x[i]) ++i;
        if (!x[i]) return bytes == 115316 || bytes == 115360;
        if (!s[i]) break;
    }
    return false;
}

void PakLoader::FreeOwned() {
    OwnedBuf* b = m_owned;
    while (b) {
        OwnedBuf* nx = b->next;
        delete[] b->data;
        delete b;
        b = nx;
    }
    m_owned = 0;
}

void PakLoader::NormalizeSounds() {
    if (!m_sounds || m_numSounds <= 0) return;

    // ---- pass 1: peel RIFF containers --------------------------------
    for (int i = 0; i < m_numSounds; ++i) {
        PakLoadedSound& s = m_sounds[i];
        // NOTE: s.bits is already set from pak v2 loader; don't overwrite with 16
        if (s.pakFmt != 0) continue; // keep compressed/RIFF input whole for dr_libs
        if (!s.data || s.dataSize < 44) continue;
        SndRiffInfo ri;
        if (SndRiffParse(s.data, s.dataSize, ri)) {
            s.data      += ri.dataOff;
            s.dataSize   = ri.dataSize;
            s.sampleRate = ri.rate;
            s.channels   = ri.channels;
            s.bits       = ri.bits;
            ++m_sndRiff;
        }
    }

    // ---- pass 2: pak-wide byte-order vote -----------------------------
    // A pak written by a big-endian tool has ALL payloads of same bit-depth swapped;
    // deciding once avoids mis-flagging one unusual sound in isolation.
    // The probe abstains on silence and near-ties; those are covered by majority.
    int voteSwap = 0, voteNative = 0;
    for (int i = 0; i < m_numSounds; ++i) {
        const PakLoadedSound& s = m_sounds[i];
        if (s.pakFmt != 0) continue; // compressed bytes are not PCM vote samples
        if (s.format != 0 || !s.data) continue;
        if (s.bits == 0) continue; // unknown depth
        if (SndIsLiteralNoise(s.name)) continue;
        if (SndIsKnown8bit(s.name, s.dataSize)) continue;
        const int v = SndPcmByteOrderVote(s.data, s.dataSize, s.bits);
        if (v > 0) ++voteSwap;
        else if (v == 0) ++voteNative;
    }
    const bool swapAll = (voteSwap > voteNative) && voteSwap > 0;

    // ---- pass 3: fix what needs fixing ---------------------------------
    for (int i = 0; i < m_numSounds; ++i) {
        PakLoadedSound& s = m_sounds[i];
        if (!s.data || s.dataSize == 0) { s.format = 1; continue; }

        // fmt = 2 keeps its complete blob and is decoded by AudioSystem;
        // compressed bytes must never reach XAudio2 as raw PCM.
        // (Mirrors the streaming path's NormalizeOne check.)
        if (s.pakFmt != 0) { s.format = 1; continue; }

        if (s.bits == 8 || SndIsKnown8bit(s.name, s.dataSize)) {
            // expand u8 -> s16 into an owned buffer
            const u32 n = s.dataSize;             // one byte per sample
            u8* out = new (std::nothrow) u8[n * 2];
            if (!out) { s.format = 1; continue; }
            for (u32 k = 0; k < n; ++k) {
                const int v = ((int)s.data[k] - 128) * 256;
                out[k * 2 + 0] = (u8)(v & 0xFF);
                out[k * 2 + 1] = (u8)((v >> 8) & 0xFF);
            }
            OwnedBuf* b = new (std::nothrow) OwnedBuf;
            if (!b) { delete[] out; s.format = 1; continue; }
            b->data = out; b->next = m_owned; m_owned = b;
            s.data = out;
            s.dataSize = n * 2;
            s.bits = 16;
            s.format = 0;
            ++m_snd8bit;
            continue;
        }

        if (s.bits != 16) { s.format = 1; continue; }  // unknown depth
        if (swapAll) { SndSwap16InPlace(s.data, s.dataSize); ++m_sndSwapped; }
        s.format = 0;
    }

    const char* sndTarget = "LE(host)";
    printf("PakLoader: sounds normalized (riff=%d swapped=%d 8bit=%d, vote %d/%d, target %s)\n",
           m_sndRiff, m_sndSwapped, m_snd8bit, voteSwap, voteNative, sndTarget);
}

PakLoader::~PakLoader()
{
    Unload();
}

u32 PakLoader::LoadBE32(const u8* p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

void PakLoader::Unload()
{
    // v2.29: stop the streaming preload worker first
    (void)m_thread;
    if (m_cs) { DeleteCriticalSection((CRITICAL_SECTION*)m_cs); delete (CRITICAL_SECTION*)m_cs; m_cs = 0; }
    if (m_loadCs) { DeleteCriticalSection((CRITICAL_SECTION*)m_loadCs); delete (CRITICAL_SECTION*)m_loadCs; m_loadCs = 0; }
    if (m_textures) {
        for (int i = 0; i < m_numTextures; ++i) {
            if (m_textures[i].texture) {
                MacMetalReleaseTexture(m_textures[i].texture);
                m_textures[i].texture = 0;
            }
        }
        delete[] m_textures;
        m_textures = 0;
    }
    delete[] m_texHash;     // v2.102
    m_texHash = 0;
    m_texHashMask = -1;
    if (m_sounds) {
        // data is inside m_pakData, not owned separately
        delete[] m_sounds;
        m_sounds = 0;
    }
    if (m_pakData) {
        // Use XPhysicalAlloc? For now free with delete
        delete[] m_pakData;
        m_pakData = 0;
    }
    FreeOwned();
    m_numTextures = 0;
    m_numSounds = 0;
    m_device = 0;
    m_pakSize = 0;
    m_sndRiff = 0;
    m_sndSwapped = 0;
    m_snd8bit = 0;
    // v2.29 streaming state
    if (m_file) { fclose((FILE*)m_file); m_file = 0; }
    m_streaming = false;
    m_swapAll = false;
    m_voteCount = 0;
    m_qHead = m_qTail = 0;
    m_quit = false;
}

// ---- v2.29: GPU upload for one texture entry, shared by the eager and
// streaming paths. `blob` is the raw pak payload (in-RAM pointer in eager
// mode, staging buffer in streaming mode). ----
void PakLoader::UploadTexture(int idx, const u8* blob)
{
    PakLoadedTexture& t = m_textures[idx];
    MacMetalContext* context = (MacMetalContext*)m_device;
    t.texture = MacMetalCreateTexture(context, t.alignedWidth, t.alignedHeight,
                                      t.format, blob, t.dataSize);
    if (!t.texture)
        printf("PakLoader: Metal upload failed for '%s' (%ux%u format %u, %u bytes)\n",
               t.name, t.alignedWidth, t.alignedHeight, t.format, t.dataSize);
    t.gpuReady = true;
}

bool PakLoader::Load(const char* pakPath, void* device)
{
    if (!pakPath || !device) return false;
    Unload();
    m_device = device;

    // Load file into memory (Xbox: use fopen, for large pak use XPhysicalAlloc)
    FILE* f = fopen(pakPath, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return false; }
    m_pakSize = (u32)sz;
    m_pakData = new (std::nothrow) u8[m_pakSize];
    if (!m_pakData) { fclose(f); return false; }
    if ((long)fread(m_pakData, 1, m_pakSize, f) != sz) { fclose(f); Unload(); return false; }
    fclose(f);

    const u8* p = m_pakData;
    u32 magic = LoadBE32(p); p += 4;
    if (magic != 0x464E4146) { Unload(); return false; } // 'FNAF'
    u32 version = LoadBE32(p); p += 4;
    u32 numTex = LoadBE32(p); p += 4;
    u32 numSnd = LoadBE32(p); p += 4;
    u32 numMus = LoadBE32(p); p += 4;
    u32 numFnt = LoadBE32(p); p += 4;
    u32 stringsOffset = LoadBE32(p); p += 4;
    u32 dataOffset = LoadBE32(p); p += 4;
    (void)numMus; (void)numFnt;
    // v2: the pak version decides the sound-table layout (v2 adds the
    // bit-depth word per sound). Without this the v2 table would be read
    // with a 4-byte-per-entry shift and every sound would be garbage.
    m_pakVersion = version;

    m_numTextures = (int)numTex;
    m_numSounds = (int)numSnd;
    if (m_numTextures > 0) {
        m_textures = new (std::nothrow) PakLoadedTexture[m_numTextures];
        if (!m_textures) { Unload(); return false; }
        memset(m_textures, 0, sizeof(PakLoadedTexture)*m_numTextures);
    }
    if (m_numSounds > 0) {
        m_sounds = new (std::nothrow) PakLoadedSound[m_numSounds];
        if (!m_sounds) { Unload(); return false; }
        memset(m_sounds, 0, sizeof(PakLoadedSound)*m_numSounds);
    }

    // Texture entries: 9 *4 =36 bytes each
    for (int i = 0; i < m_numTextures; ++i) {
        u32 nameOff = LoadBE32(p); p+=4;
        u32 dataOff = LoadBE32(p); p+=4;
        u32 dataSize = LoadBE32(p); p+=4;
        u32 fmt = LoadBE32(p); p+=4;
        u32 origW = LoadBE32(p); p+=4;
        u32 origH = LoadBE32(p); p+=4;
        u32 alignW = LoadBE32(p); p+=4;
        u32 alignH = LoadBE32(p); p+=4;
        u32 mip = LoadBE32(p); p+=4;

        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_textures[i].name, nameStr, 63);
        m_textures[i].name[63] = '\0';
        m_textures[i].origWidth = origW;
        m_textures[i].origHeight = origH;
        m_textures[i].alignedWidth = alignW;
        m_textures[i].alignedHeight = alignH;
        m_textures[i].format = fmt;
        m_textures[i].fileOff = dataOff;      // v2.29 (used by streaming mode)
        m_textures[i].dataSize = dataSize;
        m_textures[i].gpuReady = false;

        UploadTexture(i, m_pakData + dataOff);
        (void)mip;
    }

    BuildTextureHash();     // v2.102: name -> index table (built once)

    // Sound entries: 8*4=32 bytes each
    for (int i = 0; i < m_numSounds; ++i) {
        u32 nameOff = LoadBE32(p); p+=4;
        u32 dataOff = LoadBE32(p); p+=4;
        u32 dataSize = LoadBE32(p); p+=4;
        u32 fmt = LoadBE32(p); p+=4;
        u32 sr = LoadBE32(p); p+=4;
        u32 ch = LoadBE32(p); p+=4;
        u32 bits = 16;
        if (m_pakVersion >= 2) {
            bits = LoadBE32(p); p+=4;  // v2: bit depth
        }
        u32 loopS = LoadBE32(p); p+=4;
        u32 loopE = LoadBE32(p); p+=4;
        (void)loopS; (void)loopE;
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_sounds[i].name, nameStr, 63);
        m_sounds[i].name[63] = '\0';
        m_sounds[i].data = (u8*)(m_pakData + dataOff);
        m_sounds[i].dataSize = dataSize;
        m_sounds[i].format = fmt;
        m_sounds[i].sampleRate = sr;
        m_sounds[i].channels = ch;
        m_sounds[i].bits = bits;  // v2: bit depth from pak
        m_sounds[i].fileOff = dataOff;   // v2.29
        m_sounds[i].resident = true;     // eager mode: blob is inside m_pakData
        m_sounds[i].pakFmt = fmt;
    }

    // v2.6: normalize the sound bank into plain little-endian PCM16
    // (peel RIFF headers, fix byte order, expand 8-bit) so AudioSystem
    // can submit every entry to XAudio2 as-is.
    NormalizeSounds();

    (void)stringsOffset; (void)dataOffset;
    return true;
}

// =====================================================================
//  v2.29 STREAMING MODE ("sliding over the file") — built for SL
//  -------------------------------------------------------------------
//  The games run from HDD (RGH/JTAG) and the 360's CPU and GPU share
//  one 512 MB UMA pool. FNAF1/2/3/4 paks fit and stay on the eager
//  Load(); Sister Location's pak is ~1.5 GB — eager is impossible, so
//  its module will boot through LoadStreaming(): keep only the pak
//  header + tables + name pool resident (a few dozen KB) and read each
//  asset's blob at its table offset on first use:
//    * textures: staged read -> CreateTexture/LockRect upload (the same
//      UploadTexture as eager mode) -> staging freed. gpuReady marks the
//      entry; FindTexture ensures synchronously so a render can never
//      see a half-loaded texture;
//    * sounds: read into an owned buffer on the first FindSound and
//      normalized per-sound (RIFF peel / 8-bit expand / byte order).
//      The pak-wide byte-order verdict cannot use the whole bank, so a
//      MINI-VOTE at load time reads the first 4 KB of a few mid-size
//      16-bit sounds and runs the same SndPcmByteOrderVote;
//    * PreloadAsync(): room/camera switches push a name list to a
//      background worker (XDK) that runs the same ensure steps ahead of
//      the render — HDD seeks happen while the current frame draws.
//  Per the XDK docs: ReadFileScatter/XFileCache/physical sort keys are
//  DVD-only (GDFX) and do NOT apply to HDD/STFS; a plain seek+read over
//  an open file is the correct and sufficient primitive here.
// =====================================================================

bool PakLoader::ReadAt(u32 off, u32 size, u8* dst)
{
    if (!m_file || !dst) return false;
    if (size == 0) return true;
    const bool ok = (fseek((FILE*)m_file, (long)off, SEEK_SET) == 0) &&
                    (fread(dst, 1, size, (FILE*)m_file) == size);
    return ok;
}

// Per-sound normalization after its blob lands in RAM. Same pipeline as
// the eager NormalizeSounds() passes 1/3/4, but per entry, plus: a raw
// passthrough blob stays whole for AudioSystem's dr_mp3/dr_wav adapter.
void PakLoader::NormalizeOne(int idx)
{
    PakLoadedSound& s = m_sounds[idx];
    s.bits = 16;
    // Passthrough input must remain a complete blob: AudioSystem gives MP3
    // to dr_mp3 and RIFF/WAVE to dr_wav. It is never raw PCM for the vote.
    if (s.pakFmt != 0) { s.format = 1; return; }
    if (s.data && s.dataSize >= 44) {
        SndRiffInfo ri;
        if (SndRiffParse(s.data, s.dataSize, ri)) {
            s.data      += ri.dataOff;
            s.dataSize   = ri.dataSize;
            s.sampleRate = ri.rate;
            s.channels   = ri.channels;
            s.bits       = ri.bits;
            ++m_sndRiff;
        }
    }
    // fmt = 2 was returned above with its complete blob preserved for the
    // in-game decoder. Only normalized PCM reaches the byte-order path.
    if (!s.data || s.dataSize == 0)  { s.format = 1; return; }

    if (s.bits == 8 || SndIsKnown8bit(s.name, s.dataSize)) {
        const u32 n = s.dataSize;
        u8* out = new (std::nothrow) u8[n * 2];
        if (!out) { s.format = 1; return; }
        for (u32 k = 0; k < n; ++k) {
            const int v = ((int)s.data[k] - 128) * 256;
            out[k * 2 + 0] = (u8)(v & 0xFF);
            out[k * 2 + 1] = (u8)((v >> 8) & 0xFF);
        }
        OwnedBuf* b = new (std::nothrow) OwnedBuf;
        if (!b) { delete[] out; s.format = 1; return; }
        b->data = out; b->next = m_owned; m_owned = b;
        s.data = out;
        s.dataSize = n * 2;
        s.bits = 16;
        ++m_snd8bit;
    } else if (s.bits != 16) {
        s.format = 1; return;
    } else if (m_swapAll) {
        SndSwap16InPlace(s.data, s.dataSize);
        ++m_sndSwapped;
    }
    s.format = 0;

}

// Choose mid-size 16-bit sounds for the load-time mini-vote.
void PakLoader::PickVoteCandidates()
{
    m_voteCount = 0;
    for (int i = 0; i < m_numSounds && m_voteCount < 8; ++i) {
        const PakLoadedSound& s = m_sounds[i];
        if (s.pakFmt != 0) continue;                          // PCM only
        if (s.bits != 16) continue;                           // vote only on 16-bit sounds
        if (SndIsLiteralNoise(s.name)) continue;              // static loops abstain
        if (SndIsKnown8bit(s.name, s.dataSize)) continue;
        if (s.dataSize < 100000 || s.dataSize > 2000000) continue;
        m_voteIdx[m_voteCount++] = i;
    }
}

void PakLoader::EnsureTextureLoaded(int idx)
{
    if (idx < 0 || idx >= m_numTextures) return;
    PakLoadedTexture& t = m_textures[idx];
    if (t.gpuReady) return;
    if (!t.dataSize || t.dataSize > 64u * 1024u * 1024u) { t.gpuReady = true; return; }
    // v2.81: one blob at a time across BOTH threads — the render thread
    // (FindTexture) and the worker used to be able to load the SAME texture
    // concurrently (double read + an unsynchronized D3D create). The winner
    // loads, the loser re-checks and returns on the retry.
    if (m_loadCs) EnterCriticalSection((CRITICAL_SECTION*)m_loadCs);
    if (t.gpuReady) { if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs); return; }
    u8* staging = new (std::nothrow) u8[t.dataSize];
    if (!staging) {
        t.gpuReady = true;                    // OOM: texture stays 0, draw skips
        printf("PakLoader: tex[%d] '%s' OOM (%u bytes)\n", idx, t.name, t.dataSize);
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
        return;
    }
    if (!ReadAt(t.fileOff, t.dataSize, staging)) {
        delete[] staging;
        t.gpuReady = true;                    // failed: mark done, texture stays 0
        printf("PakLoader: tex[%d] '%s' READ FAILED (off=%u size=%u)\n",
               idx, t.name, t.fileOff, t.dataSize);
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
        return;
    }
    // v2.92: boot timeline — log the first lazy uploads (the streaming hang
    // suspect). Cap the spam: after 12 textures the loader goes quiet.
    {
        static int s_texLogged = 0;
        if (s_texLogged < 12) {
            printf("PakLoader: tex[%d] '%s' %u bytes uploaded\n",
                   idx, t.name, t.dataSize);
            ++s_texLogged;
        }
    }
    UploadTexture(idx, staging);
    delete[] staging;                         // UMA: it is inside the D3D texture now
    if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
}

void PakLoader::EnsureSoundLoaded(int idx)
{
    if (idx < 0 || idx >= m_numSounds) return;
    PakLoadedSound& s = m_sounds[idx];
    if (s.resident) return;
    if (!s.dataSize) { s.resident = true; s.format = 1; return; }
    // v2.81: the same one-blob-at-a-time serialization as the textures.
    if (m_loadCs) EnterCriticalSection((CRITICAL_SECTION*)m_loadCs);
    if (s.resident) { if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs); return; }
    u8* buf = new (std::nothrow) u8[s.dataSize];
    if (!buf) { s.resident = true; s.format = 1; if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs); return; }
    if (!ReadAt(s.fileOff, s.dataSize, buf)) {
        delete[] buf;
        s.resident = true; s.format = 1;
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
        return;
    }
    OwnedBuf* b = new (std::nothrow) OwnedBuf;
    if (!b) {
        delete[] buf;
        s.resident = true;
        s.format = 1;
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
        return;
    }
    b->data = buf; b->next = m_owned; m_owned = b;
    s.data = buf;
    NormalizeOne(idx);
    s.resident = true;
    if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
}

bool PakLoader::LoadStreaming(const char* pakPath, void* device)
{
    (void)pakPath;
    (void)device;
    printf("PakLoader: streaming is unavailable on the macOS FNAF1 target\n");
    return false;
}

// XDK worker: waits on the wake event (or 50 ms), drains the texture ring
// then the sound ring (v2.81) and runs the same ensure path the render
// thread would (serialized by m_loadCs).
unsigned long PakLoader::PreloadThreadStatic(void* param)
{
    (void)param;
    return 0;
}

void PakLoader::PreloadThreadRun()
{
    return;
}

void PakLoader::PreloadAsync(const char* const* texNames, int count)
{
    if (!m_streaming || !texNames || count <= 0) return;
}

// v2.78: bulk preload by table position — the room-sorted SL pak's asset
// mapping ships per-frame index lists (sisterlocation::frameImages), so the
// game module pushes a whole room without any name scans. Same enqueue
// rules as PreloadAsync (dedup happens through gpuReady at drain time).
void PakLoader::PreloadIndices(const int* texIdx, int count)
{
if (!m_streaming || !texIdx || count <= 0) return;
    for (int n = 0; n < count; ++n) {
        const int i = texIdx[n];
        if (i < 0 || i >= m_numTextures) continue;
        if (m_textures[i].gpuReady) continue;          // already there
        if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
        const int tail = m_qTail;
        if (tail - m_qHead < kPreloadQueueCap) {
            m_queue[tail % kPreloadQueueCap] = i; m_qTail = tail + 1;
        }
        if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
        if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
    }
    for (int n = 0; n < count; ++n) {
        const int i = texIdx[n];
        if (i < 0 || i >= m_numTextures) continue;
        EnsureTextureLoaded(i);
    }
}

// v2.81: bulk preload of SOUND blobs by table position — the room-sorted SL
// pak's asset mapping ships per-frame sound index lists
// (sisterlocation::frameSounds), so a room transition pushes its sounds to
// the worker exactly like its textures. The first Play of a room then finds
// the blob resident instead of reading it mid-frame.
void PakLoader::PreloadSoundIndices(const int* sndIdx, int count)
{
    if (!m_streaming || !sndIdx || count <= 0) return;
    for (int n = 0; n < count; ++n) {
        const int i = sndIdx[n];
        if (i < 0 || i >= m_numSounds) continue;
        if (m_sounds[i].resident) continue;            // already there
        if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
        const int tail = m_sQTail;
        if (tail - m_sQHead < kPreloadQueueCap) {
            m_sndQueue[tail % kPreloadQueueCap] = i; m_sQTail = tail + 1;
        }
        if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
        if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
    }
    for (int n = 0; n < count; ++n) {
        const int i = sndIdx[n];
        if (i < 0 || i >= m_numSounds) continue;
        EnsureSoundLoaded(i);
    }
}

int PakLoader::GetTextureCount() const { return m_numTextures; }
PakLoadedTexture* PakLoader::GetTexture(int idx) { if(idx<0||idx>=m_numTextures) return 0; return &m_textures[idx]; }
PakLoadedTexture* PakLoader::FindTexture(const char* name) {
    if(!name) return 0;
    if (m_texHash && m_texHashMask >= 0) {
        // v2.102: O(1) name lookup (the linear scan cost thousands of
        // strcmp calls per visible sprite in FNaF World)
        const u32 h = HashTextureName(name);
        int slot = (int)(h & (u32)m_texHashMask);
        for (int probe = 0; probe <= m_texHashMask; ++probe) {
            const TexHashSlot& s = m_texHash[slot];
            if (s.index < 0) return 0;                  // empty slot: not found
            if (s.hash == h && strcmp(m_textures[s.index].name, name) == 0) {
                if (m_streaming && !m_textures[s.index].gpuReady)
                    EnsureTextureLoaded(s.index);        // v2.29
                return &m_textures[s.index];
            }
            slot = (slot + 1) & m_texHashMask;
        }
        return 0;
    }
    for(int i=0;i<m_numTextures;++i) {
        if(strcmp(m_textures[i].name, name)==0) {
            if (m_streaming && !m_textures[i].gpuReady) EnsureTextureLoaded(i);  // v2.29
            return &m_textures[i];
        }
    }
    return 0;
}

// v2.102: FNV-1a over the texture name
u32 PakLoader::HashTextureName(const char* name) {
    u32 h = 2166136261u;
    for (const char* p = name; p && *p; ++p) {
        h ^= (u32)(unsigned char)*p;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

// v2.102: build the name -> index table (open addressing, power-of-two size)
void PakLoader::BuildTextureHash() {
    delete[] m_texHash;
    m_texHash = 0;
    m_texHashMask = -1;
    if (m_numTextures <= 0 || !m_textures) return;
    int cap = 16;
    while (cap < m_numTextures * 2) cap <<= 1;
    m_texHash = new (std::nothrow) TexHashSlot[cap];
    if (!m_texHash) return;                     // the linear scan stays as fallback
    m_texHashMask = cap - 1;
    for (int i = 0; i < cap; ++i) {
        m_texHash[i].hash = 0;
        m_texHash[i].index = -1;
    }
    for (int i = 0; i < m_numTextures; ++i) {
        const u32 h = HashTextureName(m_textures[i].name);
        int slot = (int)(h & (u32)m_texHashMask);
        while (m_texHash[slot].index >= 0) slot = (slot + 1) & m_texHashMask;
        m_texHash[slot].hash = h;
        m_texHash[slot].index = i;
    }
}
int PakLoader::GetSoundCount() const { return m_numSounds; }
PakLoadedSound* PakLoader::GetSound(int idx) { if(idx<0||idx>=m_numSounds) return 0; return &m_sounds[idx]; }
PakLoadedSound* PakLoader::FindSound(const char* name) {
    if(!name) return 0;
    for(int i=0;i<m_numSounds;++i) {
        if(strcmp(m_sounds[i].name, name)==0) {
            if (m_streaming && !m_sounds[i].resident) EnsureSoundLoaded(i);      // v2.29
            return &m_sounds[i];
        }
    }
    return 0;
}

} // namespace fnaf
