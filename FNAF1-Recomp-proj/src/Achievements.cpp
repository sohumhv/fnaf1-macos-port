/**
 * Five Nights at Freddy's — native macOS port
 * Achievements.cpp: the ten achievements, kept locally (see Achievements.h).
 */

#include "Achievements.h"
#include "Progress.h"
#include "DebugConsole.h"
#include <cstdio>

namespace fnaf {

static const float kToastSeconds = 4.0f;

// The ids MUST stay the contiguous range 1..COUNT — the fnaf_ach.ini
// bitmask persists "bit (id-1) set = achievement id earned".
static const AchievementDef kAchievements[Achievements::COUNT] = {
    { ACHIEVEMENT_ONE_NIGHT_AT_FREDDYS, "One Night at Freddy's",   "Survive your first night on the job.",               "ach_night1.png",    false },
    { ACHIEVEMENT_TWO_NIGHTS_AT_FREDDYS, "Two Nights at Freddy's",  "Survive a second night.",                            "ach_night2.png",    false },
    { ACHIEVEMENT_THREE_NIGHTS_AT_FREDDYS, "Three Nights at Freddy's","Survive a third night.",                             "ach_night3.png",    false },
    { ACHIEVEMENT_FOUR_NIGHTS_AT_FREDDYS, "Four Nights at Freddy's", "Survive a fourth night.",                            "ach_night4.png",    false },
    { ACHIEVEMENT_FIVE_NIGHTS_AT_FREDDYS, "Five Nights at Freddy's", "Survive all five nights.",                           "ach_night5.png",    false },
    { ACHIEVEMENT_OVERTIME, "Overtime",                "Survive the sixth night.",                           "ach_night6.png",    true  },
    { ACHIEVEMENT_NO_TAMPERING, "No Tampering",            "Complete Custom Night with AI set to 20/20/20/20.",  "ach_420.png",       true  },
    { ACHIEVEMENT_NO_RUNNING, "No Running",              "Prevent Foxy from leaving Pirate Cove on Night 4.",  "ach_foxy.png",      false },
    { ACHIEVEMENT_NO_LAUGHING, "No Laughing",             "Keep Freddy from reaching the East Hall on Night 5.","ach_freddy.png",    false },
    { ACHIEVEMENT_NO_HIDING, "No Hiding",               "Get caught by an animatronic.",                      "ach_jumpscare.png", true  }
};

Achievements::Achievements()
    : m_unlocked(0)
    , m_console(0)
    , m_foxyRan(false)
    , m_freddyEast(false)
    , m_night(0)
    , m_toastId(-1)
    , m_toastTime(0.0f)
{
}

void Achievements::Init() {
    u32 bits = 0;
    if (Progress::LoadAchieve(&bits)) m_unlocked = bits;
    printf("Achievements: unlocked=0x%03X\n", (unsigned)m_unlocked);
    if (m_console) m_console->Print("Achievements: unlocked=0x%03X", (unsigned)m_unlocked);
}

bool Achievements::IsUnlocked(int id) const {
    if (id < 1 || id > COUNT) return false;
    return (m_unlocked & (1u << (id - 1))) != 0;
}

void Achievements::BeginNight(int night) {
    m_night = night;
    m_foxyRan = false;
    m_freddyEast = false;
}

void Achievements::OnFoxyRan()    { m_foxyRan = true; }
void Achievements::OnFreddyEast() { m_freddyEast = true; }

void Achievements::OnNightComplete(int night, bool perfect) {
    // Nights 1..5 map to ACHIEVEMENT_*_NIGHT(S)_AT_FREDDYS in order. The
    // official ids happen to be contiguous — say it with the table, not math.
    static const int kNightAch[5] = {
        ACHIEVEMENT_ONE_NIGHT_AT_FREDDYS,   ACHIEVEMENT_TWO_NIGHTS_AT_FREDDYS,
        ACHIEVEMENT_THREE_NIGHTS_AT_FREDDYS, ACHIEVEMENT_FOUR_NIGHTS_AT_FREDDYS,
        ACHIEVEMENT_FIVE_NIGHTS_AT_FREDDYS
    };
    if (night >= 1 && night <= 5) {
        Unlock(kNightAch[night - 1]);
    } else if (night == 6) {
        Unlock(ACHIEVEMENT_OVERTIME);         // survive the sixth night
    } else if (night == 7 && perfect) {
        Unlock(ACHIEVEMENT_NO_TAMPERING);     // Custom Night 20/20/20/20
    }
    if (night == 4 && !m_foxyRan)    Unlock(ACHIEVEMENT_NO_RUNNING);
    if (night == 5 && !m_freddyEast) Unlock(ACHIEVEMENT_NO_LAUGHING);
}

void Achievements::OnJumpscare() {
    Unlock(ACHIEVEMENT_NO_HIDING);
}

// v2.17 DEV helpers. v2.48: UnlockAll ALSO writes the whole set to the
// profile in one batch — the Guide list then visibly populates, which is the
// one-glance check that the embedded SPA was picked up.
void Achievements::UnlockAll() {
    m_unlocked = 0;
    for (int i = 0; i < COUNT; ++i) m_unlocked |= (1u << i);
    Save();
    m_toastId = -1;
    m_toastTime = 0.0f;
}

void Achievements::ClearAll() {
    m_unlocked = 0;
    Save();
    m_toastId = -1;
    m_toastTime = 0.0f;
}

void Achievements::Unlock(int id) {
    if (id < 1 || id > COUNT) return;
    if (IsUnlocked(id)) return;               // already earned: no rewrite/toast
    m_unlocked |= (1u << (id - 1));
    Save();
    m_toastId = id;
    m_toastTime = kToastSeconds;
}

const AchievementDef& Achievements::Get(int i) const {
    if (i < 0) i = 0;
    if (i >= COUNT) i = COUNT - 1;
    return kAchievements[i];
}

int Achievements::UnlockedCount() const {
    int n = 0;
    for (int i = 0; i < COUNT; ++i) if (IsUnlocked(i + 1)) ++n;
    return n;
}

void Achievements::Tick(float dt) {
    if (m_toastId >= 0) {
        m_toastTime -= dt;
        if (m_toastTime <= 0.0f) {
            m_toastId = -1;
            m_toastTime = 0.0f;
        }
    }
}

const char* Achievements::ToastName() const {
    if (m_toastId < 1 || m_toastId > COUNT) return "";
    return kAchievements[m_toastId - 1].name;
}

void Achievements::Save() {
    if (!Progress::SaveAchieve(m_unlocked)) {
        printf("ACH save FAILED\n");
        if (m_console) m_console->Print("ACH save FAILED");
    }
}

} // namespace fnaf