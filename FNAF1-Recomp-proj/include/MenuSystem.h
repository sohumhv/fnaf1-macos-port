/**
 * Five Nights at Freddy's 1 — Recompilation
 * MenuSystem.h: the title menu (the original's own art)
 *
 * v2.141: the stub screens (the night select and the two "[ZAGLUSHKA]"
 * placeholders) are GONE — they were never used. The title is the
 * original's art only; the hidden dev entry stays (Start+B opens it too).
 *
 * Xbox 360: XInput + D3D9 TextRenderer
 * PC: GetAsyncKeyState + printf fallback
 */

#ifndef FNAF_MENU_SYSTEM_H
#define FNAF_MENU_SYSTEM_H

#include "Types.h"

namespace fnaf {

class TextRenderer;

// ============================================================
//  Menu screens
// ============================================================
enum MenuScreen {
    MENU_MAIN = 0
};

enum MainMenuOption {
    MENU_OPT_NEW_GAME = 0,
    MENU_OPT_CONTINUE,
    MENU_OPT_SIXTH_NIGHT,   // after night 5 (beatgame)
    MENU_OPT_CUSTOM_NIGHT,  // after night 6 (beat6)
    MENU_OPT_DEV,        // hidden debug/dev entry (Start+B opens it too)
    MENU_OPT_COUNT
};

// ============================================================
//  Input snapshot for menu (edge-triggered)
// ============================================================
struct MenuInput {
    bool up;
    bool down;
    bool left;
    bool right;
    bool confirm; // A / START / Enter
    bool back;    // B / ESC
    MenuInput() : up(false), down(false), left(false), right(false), confirm(false), back(false) {}
};

// Result after Update
enum MenuAction {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_START_NIGHT, // start selected night
    MENU_ACTION_OPEN_DEV     // hidden debug/dev menu entry
};

// ============================================================
//  MenuSystem
// ============================================================
class MenuSystem {
public:
    MenuSystem();

    void Init(i32 unlockedNight = 1, i32 lastCompletedNight = 0,
              bool beat5 = false, bool beat6 = false);
    void Reset();

    // Feed input each tick (should be edge-triggered, caller handles debounce)
    MenuAction Update(const MenuInput& input);

    // Queries
    i32 GetSelectedNight() const { return m_selectedNight; }
    MenuScreen GetScreen() const { return m_screen; }
    i32 GetMainSelection() const { return m_mainSelection; }
    // mouse hover: select a row, if it is shown
    bool SelectMain(i32 option) {
        if (option < 0 || !IsMainOptionEnabled(option)) return false;
        m_mainSelection = option;
        return true;
    }

    // For save emulation (placeholder)
    void SetUnlockedNight(i32 night) { m_unlockedNight = night; if(m_unlockedNight<1) m_unlockedNight=1; if(m_unlockedNight>7) m_unlockedNight=7; }
    void SetHasSave(bool has) { m_hasSave = has; }
    i32  GetUnlockedNight() const { return m_unlockedNight; }
    bool HasSave() const { return m_hasSave; }
    bool HasSixthNight() const { return m_beat5; }
    bool HasCustomNight() const { return m_beat6; }
    // the night Continue starts: the saved level, never past 5
    i32  GetContinueNight() const { return m_unlockedNight > 5 ? 5 : m_unlockedNight; }
    // v2.7.13: true when the last START_NIGHT came from "New Game"
    bool LastStartWasNewGame() const { return m_lastStartWasNewGame; }

private:
    MenuScreen m_screen;
    i32 m_mainSelection;      // 0 .. MENU_OPT_COUNT-1
    i32 m_selectedNight;      // night to start when ACTION_START_NIGHT
    i32 m_unlockedNight;      // max selectable night (1..7)
    i32 m_lastCompletedNight;
    bool m_hasSave;
    bool m_beat5;
    bool m_beat6;
    bool m_lastStartWasNewGame;   // v2.7.13: last START_NIGHT was "New Game"

    // Helpers
    void MoveMainSelection(int dir);
    const char* GetMainOptionLabel(int idx) const;
    bool IsMainOptionEnabled(int idx) const;
};

} // namespace fnaf

#endif // FNAF_MENU_SYSTEM_H
