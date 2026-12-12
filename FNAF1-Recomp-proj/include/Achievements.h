/**
 * Five Nights at Freddy's — native macOS port
 * Achievements.h: the ten achievements, kept locally.
 *
 *   * a fixed table of 10 achievements (ids 1..10);
 *   * an unlock bitmask persisted by Progress (fnaf_ach.ini). The mask is
 *     "bit (id-1)", so the ids stay the contiguous range 1..10;
 *   * a transient on-screen "Achievement Unlocked" toast and a title-menu
 *     achievements screen, both drawn by GameRender.
 *
 * This class owns state and logic; rendering lives in GameRender.
 */

#ifndef FNAF_ACHIEVEMENTS_H
#define FNAF_ACHIEVEMENTS_H

#include "Types.h"

namespace fnaf {

enum {
    ACHIEVEMENT_ONE_NIGHT_AT_FREDDYS    = 1,
    ACHIEVEMENT_TWO_NIGHTS_AT_FREDDYS   = 2,
    ACHIEVEMENT_THREE_NIGHTS_AT_FREDDYS = 3,
    ACHIEVEMENT_FOUR_NIGHTS_AT_FREDDYS  = 4,
    ACHIEVEMENT_FIVE_NIGHTS_AT_FREDDYS  = 5,
    ACHIEVEMENT_OVERTIME                = 6,
    ACHIEVEMENT_NO_TAMPERING            = 7,
    ACHIEVEMENT_NO_RUNNING              = 8,
    ACHIEVEMENT_NO_LAUGHING             = 9,
    ACHIEVEMENT_NO_HIDING               = 10
};

struct AchievementDef {
    int  id;              // ACHIEVEMENT_* (1..10)
    const char* name;
    const char* description;
    const char* icon;     // file under achievements_pics\ (informational)
    bool secret;          // shown as a locked mystery until earned
};

class Achievements {
public:
    enum { COUNT = 10 };

    Achievements();

    // Load the saved unlock bitmask. Call AFTER Progress::Load at boot.
    void Init();

    // Hook the on-screen debug console (main's g_debugConsole). Optional.
    void SetDebugConsole(class DebugConsole* c) { m_console = c; }

    bool IsUnlocked(int id) const;

    // Night-scoped "prevent X" tracking, reset at the start of each night.
    void BeginNight(int night);
    void OnFoxyRan();
    void OnFreddyEast();

    // Unlock everything a completed night can earn (ids 1..9).
    void OnNightComplete(int night, bool perfect);
    // "No Hiding" (id 10) — caught by an animatronic.
    void OnJumpscare();

    void Unlock(int id);   // idempotent: mark + save + toast

    // DEV: unlock/clear the whole set (no toast spam)
    void UnlockAll();
    void ClearAll();

    // ---- UI access ----
    const AchievementDef& Get(int i) const;   // 0..9
    int  UnlockedCount() const;

    // ---- toast (drawn by GameRender) ----
    void Tick(float dt);
    bool        HasToast() const       { return m_toastId >= 0; }
    const char* ToastName() const;

private:
    u32   m_unlocked;     // bit (id-1) set = achievement id unlocked
    class DebugConsole* m_console;
    bool  m_foxyRan;      // this night
    bool  m_freddyEast;   // this night
    int   m_night;
    int   m_toastId;      // -1 = none
    float m_toastTime;

    void Save();
};

} // namespace fnaf

#endif // FNAF_ACHIEVEMENTS_H
