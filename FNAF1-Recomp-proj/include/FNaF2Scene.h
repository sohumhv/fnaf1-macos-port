/**
 * FNaF2Scene.h - GENERATED from the FNAF2 dump, do not edit.
 *
 * The camera feeds and the office hall views: the dump's own
 * scene rows (the event groups that set the "Active 16" object's
 * animation).  The runtime evaluates the rows in order and the
 * LAST matching row wins - the CTF event system's rule.
 *
 * Source: ctfak dump of "Five Nights at Freddy's 2" -
 * Events/frame_3_Frame 1_events.txt.
 * VS2010/C++03.
 */
#ifndef FNAF2_SCENE_H
#define FNAF2_SCENE_H

namespace fnaf {

// the condition kinds
enum F2SceneKind {
    F2SK_VIEWING = 0,   // the "viewing" counter
    F2SK_LIT,           // the "lit?" counter (the flashlight)
    F2SK_RANDOM,        // the "random image" counter
    F2SK_CHAR,          // a character is (not) in a room
    F2SK_ALTER          // an object's alterable[0]
};

// the comparison operators
enum F2SceneCmp {
    F2CMP_EQ = 0, F2CMP_NE, F2CMP_LT, F2CMP_LE, F2CMP_GT, F2CMP_GE
};

// the alterable owners the scene conditions read
enum F2SceneAlter {
    F2ALT_GOLDEN = 0, F2ALT_PUPPET, F2ALT_HALLMOVE,
    F2ALT_LEFTLIGHT, F2ALT_RIGHTLIGHT
};

// the characters the scene conditions place (the port's
// FNaF2Game::Char order + the paper pals)
enum F2SceneChar {
    F2SC_OLD_FREDDY = 0, F2SC_OLD_BONNIE, F2SC_OLD_CHICA,
    F2SC_OLD_FOXY, F2SC_TOY_BONNIE, F2SC_TOY_CHICA,
    F2SC_TOY_FREDDY, F2SC_NEW_FOXY, F2SC_BB, F2SC_PUPPET,
    F2SC_GOLDEN, F2SC_PAPER_PALS
};

struct F2SceneCond {
    unsigned char kind;   // an F2SceneKind
    unsigned char cmp;    // an F2SceneCmp
    unsigned char a;      // the char / the alterable owner
    unsigned char b;      // the room / the value
};

struct F2SceneRow {
    unsigned char count;      // the number of conditions
    unsigned char value;      // the scene value
    unsigned char blackout;   // 1 = the row also ticks the
                                // "blackout timer" counter
    const F2SceneCond* conds;
};

static const F2SceneCond F2SceneConds0[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 0 },
    { 3, 0, 4, 9 },
    { 3, 0, 5, 9 },
};
static const F2SceneCond F2SceneConds1[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 0 },
    { 3, 1, 4, 9 },
    { 3, 0, 5, 9 },
};
static const F2SceneCond F2SceneConds2[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 0 },
    { 3, 1, 4, 9 },
    { 3, 1, 5, 9 },
    { 3, 0, 6, 9 },
};
static const F2SceneCond F2SceneConds3[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 0 },
    { 3, 1, 4, 9 },
    { 3, 1, 5, 9 },
    { 3, 1, 6, 9 },
};
static const F2SceneCond F2SceneConds4[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 1 },
    { 3, 0, 4, 9 },
    { 3, 0, 5, 9 },
};
static const F2SceneCond F2SceneConds5[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 9 },
    { 3, 0, 5, 9 },
};
static const F2SceneCond F2SceneConds6[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 9 },
    { 3, 1, 5, 9 },
    { 3, 0, 6, 9 },
};
static const F2SceneCond F2SceneConds7[] = {
    { 0, 0, 0, 9 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 9 },
    { 3, 1, 5, 9 },
    { 3, 1, 6, 9 },
};
static const F2SceneCond F2SceneConds8[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds9[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 1 },
    { 3, 1, 5, 5 },
    { 3, 1, 1, 5 },
    { 2, 1, 0, 3 },
};
static const F2SceneCond F2SceneConds10[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 1 },
    { 3, 1, 5, 5 },
    { 3, 1, 1, 5 },
    { 2, 0, 0, 3 },
};
static const F2SceneCond F2SceneConds11[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 1 },
    { 3, 0, 5, 5 },
    { 3, 1, 1, 5 },
};
static const F2SceneCond F2SceneConds12[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 5 },
};
static const F2SceneCond F2SceneConds13[] = {
    { 0, 0, 0, 5 },
    { 1, 0, 0, 1 },
    { 3, 0, 8, 5 },
};
static const F2SceneCond F2SceneConds14[] = {
    { 0, 0, 0, 6 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds15[] = {
    { 0, 0, 0, 6 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 6 },
};
static const F2SceneCond F2SceneConds16[] = {
    { 0, 0, 0, 6 },
    { 1, 0, 0, 1 },
    { 3, 0, 4, 6 },
    { 3, 1, 2, 6 },
};
static const F2SceneCond F2SceneConds17[] = {
    { 0, 0, 0, 6 },
    { 1, 0, 0, 1 },
    { 3, 0, 2, 6 },
};
static const F2SceneCond F2SceneConds18[] = {
    { 0, 0, 0, 6 },
    { 1, 0, 0, 1 },
    { 3, 0, 7, 6 },
};
static const F2SceneCond F2SceneConds19[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 0 },
    { 3, 0, 8, 10 },
};
static const F2SceneCond F2SceneConds20[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 0 },
    { 3, 1, 8, 10 },
};
static const F2SceneCond F2SceneConds21[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 1 },
    { 3, 1, 6, 10 },
    { 3, 0, 8, 10 },
};
static const F2SceneCond F2SceneConds22[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 1 },
    { 3, 1, 6, 10 },
    { 3, 1, 8, 10 },
};
static const F2SceneCond F2SceneConds23[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 1 },
    { 3, 0, 6, 10 },
    { 3, 0, 8, 10 },
};
static const F2SceneCond F2SceneConds24[] = {
    { 0, 0, 0, 10 },
    { 1, 0, 0, 1 },
    { 3, 0, 6, 10 },
    { 3, 1, 8, 10 },
};
static const F2SceneCond F2SceneConds25[] = {
    { 0, 0, 0, 12 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds26[] = {
    { 0, 0, 0, 12 },
    { 1, 0, 0, 1 },
    { 3, 0, 7, 12 },
};
static const F2SceneCond F2SceneConds27[] = {
    { 0, 0, 0, 12 },
    { 1, 0, 0, 1 },
    { 3, 1, 7, 12 },
};
static const F2SceneCond F2SceneConds28[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 0 },
    { 3, 1, 5, 7 },
};
static const F2SceneCond F2SceneConds29[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 0 },
    { 3, 0, 5, 7 },
    { 3, 1, 1, 7 },
};
static const F2SceneCond F2SceneConds30[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 0 },
    { 3, 0, 5, 7 },
    { 3, 0, 1, 7 },
};
static const F2SceneCond F2SceneConds31[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 1 },
    { 3, 1, 5, 7 },
};
static const F2SceneCond F2SceneConds32[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 1 },
    { 3, 0, 5, 7 },
    { 3, 1, 1, 7 },
};
static const F2SceneCond F2SceneConds33[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 7 },
};
static const F2SceneCond F2SceneConds34[] = {
    { 0, 0, 0, 7 },
    { 1, 0, 0, 1 },
    { 3, 0, 0, 7 },
    { 3, 1, 5, 7 },
};
static const F2SceneCond F2SceneConds35[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds36[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 8 },
};
static const F2SceneCond F2SceneConds37[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 1, 1, 8 },
    { 3, 0, 2, 8 },
};
static const F2SceneCond F2SceneConds38[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 1, 1, 8 },
    { 3, 1, 2, 8 },
    { 3, 0, 0, 8 },
};
static const F2SceneCond F2SceneConds39[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 1, 0, 8 },
    { 3, 0, 3, 8 },
};
static const F2SceneCond F2SceneConds40[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 1, 0, 8 },
    { 3, 1, 3, 8 },
    { 2, 4, 0, 100 },
};
static const F2SceneCond F2SceneConds41[] = {
    { 0, 0, 0, 8 },
    { 1, 0, 0, 1 },
    { 3, 1, 0, 8 },
    { 3, 1, 3, 8 },
    { 2, 3, 0, 100 },
};
static const F2SceneCond F2SceneConds42[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds43[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 1 },
    { 4, 0, 1, 0 },
};
static const F2SceneCond F2SceneConds44[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 1 },
    { 4, 0, 1, 1 },
};
static const F2SceneCond F2SceneConds45[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 1 },
    { 4, 0, 1, 2 },
};
static const F2SceneCond F2SceneConds46[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 1 },
    { 4, 5, 1, 3 },
    { 2, 4, 0, 100 },
};
static const F2SceneCond F2SceneConds47[] = {
    { 0, 0, 0, 11 },
    { 1, 0, 0, 1 },
    { 4, 5, 1, 3 },
    { 2, 3, 0, 100 },
};
static const F2SceneCond F2SceneConds48[] = {
    { 0, 0, 0, 1 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds49[] = {
    { 0, 0, 0, 1 },
    { 1, 0, 0, 1 },
    { 3, 1, 5, 1 },
};
static const F2SceneCond F2SceneConds50[] = {
    { 0, 0, 0, 1 },
    { 1, 0, 0, 1 },
    { 3, 0, 5, 1 },
    { 3, 1, 1, 1 },
};
static const F2SceneCond F2SceneConds51[] = {
    { 0, 0, 0, 1 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 1 },
};
static const F2SceneCond F2SceneConds52[] = {
    { 0, 0, 0, 3 },
    { 1, 0, 0, 0 },
    { 3, 1, 0, 3 },
};
static const F2SceneCond F2SceneConds53[] = {
    { 0, 0, 0, 3 },
    { 1, 0, 0, 0 },
    { 3, 0, 0, 3 },
};
static const F2SceneCond F2SceneConds54[] = {
    { 0, 0, 0, 3 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 3 },
    { 3, 1, 0, 3 },
};
static const F2SceneCond F2SceneConds55[] = {
    { 0, 0, 0, 3 },
    { 1, 0, 0, 1 },
    { 3, 0, 4, 3 },
    { 3, 1, 0, 3 },
};
static const F2SceneCond F2SceneConds56[] = {
    { 0, 0, 0, 3 },
    { 1, 0, 0, 1 },
    { 3, 0, 0, 3 },
};
static const F2SceneCond F2SceneConds57[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds58[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 1 },
    { 3, 1, 2, 4 },
    { 3, 0, 11, 4 },
};
static const F2SceneCond F2SceneConds59[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 1 },
    { 3, 1, 2, 4 },
    { 3, 1, 11, 4 },
    { 3, 1, 4, 4 },
};
static const F2SceneCond F2SceneConds60[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 1 },
    { 3, 0, 2, 4 },
};
static const F2SceneCond F2SceneConds61[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 1 },
    { 3, 0, 5, 4 },
    { 3, 1, 4, 4 },
};
static const F2SceneCond F2SceneConds62[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 1 },
    { 3, 0, 4, 4 },
};
static const F2SceneCond F2SceneConds63[] = {
    { 0, 0, 0, 4 },
    { 1, 0, 0, 0 },
    { 3, 0, 4, 4 },
};
static const F2SceneCond F2SceneConds64[] = {
    { 0, 0, 0, 2 },
    { 1, 0, 0, 0 },
    { 3, 1, 2, 2 },
};
static const F2SceneCond F2SceneConds65[] = {
    { 0, 0, 0, 2 },
    { 1, 0, 0, 0 },
    { 3, 0, 2, 2 },
};
static const F2SceneCond F2SceneConds66[] = {
    { 0, 0, 0, 2 },
    { 1, 0, 0, 1 },
    { 3, 1, 4, 2 },
    { 3, 1, 2, 2 },
};
static const F2SceneCond F2SceneConds67[] = {
    { 0, 0, 0, 2 },
    { 1, 0, 0, 1 },
    { 3, 0, 4, 2 },
    { 3, 1, 2, 2 },
};
static const F2SceneCond F2SceneConds68[] = {
    { 0, 0, 0, 2 },
    { 1, 0, 0, 1 },
    { 3, 0, 2, 2 },
};
static const F2SceneCond F2SceneConds69[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 0 },
};
static const F2SceneCond F2SceneConds70[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 4, 4, 2, 0 },
};
static const F2SceneCond F2SceneConds71[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 4, 1, 0, 1 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds72[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 4, 0, 0, 1 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds73[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 7, 20 },
    { 3, 1, 3, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds74[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 3, 20 },
    { 3, 1, 7, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds75[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 3, 20 },
    { 3, 0, 7, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds76[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 5, 20 },
    { 3, 1, 6, 20 },
    { 3, 1, 6, 21 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds77[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 6, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds78[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds79[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 1, 20 },
    { 3, 0, 3, 20 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds80[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 6, 21 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds81[] = {
    { 0, 0, 0, 0 },
    { 1, 0, 0, 1 },
    { 3, 0, 0, 21 },
    { 4, 0, 2, 0 },
};
static const F2SceneCond F2SceneConds82[] = {
    { 0, 0, 0, 0 },
    { 3, 0, 1, 22 },
};
static const F2SceneCond F2SceneConds83[] = {
    { 0, 0, 0, 0 },
    { 3, 0, 2, 22 },
};
static const F2SceneCond F2SceneConds84[] = {
    { 0, 0, 0, 0 },
    { 3, 0, 0, 22 },
};
static const F2SceneCond F2SceneConds85[] = {
    { 4, 0, 3, 1 },
    { 3, 1, 5, 22 },
    { 3, 1, 8, 23 },
};
static const F2SceneCond F2SceneConds86[] = {
    { 4, 0, 3, 1 },
    { 3, 0, 5, 22 },
};
static const F2SceneCond F2SceneConds87[] = {
    { 4, 0, 3, 1 },
    { 3, 0, 8, 22 },
};
static const F2SceneCond F2SceneConds88[] = {
    { 4, 0, 4, 1 },
    { 3, 1, 4, 22 },
    { 3, 1, 7, 22 },
};
static const F2SceneCond F2SceneConds89[] = {
    { 4, 0, 4, 1 },
    { 3, 0, 4, 22 },
};
static const F2SceneCond F2SceneConds90[] = {
    { 4, 0, 4, 1 },
    { 3, 0, 7, 22 },
};

static const F2SceneRow F2SceneRows[] = {
    { 4, 46, 0, F2SceneConds0 },   // group 44
    { 4, 39, 0, F2SceneConds1 },   // group 45
    { 5, 41, 0, F2SceneConds2 },   // group 46
    { 5, 89, 0, F2SceneConds3 },   // group 47
    { 4, 12, 0, F2SceneConds4 },   // group 48
    { 4, 40, 0, F2SceneConds5 },   // group 49
    { 5, 42, 0, F2SceneConds6 },   // group 50
    { 5, 89, 0, F2SceneConds7 },   // group 51
    { 2, 13, 0, F2SceneConds8 },   // group 56
    { 5, 14, 0, F2SceneConds9 },   // group 57
    { 5, 96, 1, F2SceneConds10 },   // group 58
    { 4, 52, 0, F2SceneConds11 },   // group 59
    { 3, 60, 0, F2SceneConds12 },   // group 60
    { 3, 100, 0, F2SceneConds13 },   // group 61
    { 2, 15, 0, F2SceneConds14 },   // group 64
    { 3, 16, 0, F2SceneConds15 },   // group 65
    { 4, 45, 0, F2SceneConds16 },   // group 66
    { 3, 68, 0, F2SceneConds17 },   // group 67
    { 3, 81, 0, F2SceneConds18 },   // group 68
    { 3, 17, 0, F2SceneConds19 },   // group 71
    { 3, 85, 0, F2SceneConds20 },   // group 72
    { 4, 18, 0, F2SceneConds21 },   // group 73
    { 4, 87, 0, F2SceneConds22 },   // group 74
    { 4, 54, 0, F2SceneConds23 },   // group 75
    { 4, 86, 0, F2SceneConds24 },   // group 76
    { 2, 19, 0, F2SceneConds25 },   // group 77
    { 3, 20, 0, F2SceneConds26 },   // group 78
    { 3, 80, 0, F2SceneConds27 },   // group 79
    { 3, 21, 0, F2SceneConds28 },   // group 80
    { 4, 48, 0, F2SceneConds29 },   // group 81
    { 4, 21, 0, F2SceneConds30 },   // group 82
    { 3, 22, 0, F2SceneConds31 },   // group 83
    { 4, 49, 0, F2SceneConds32 },   // group 84
    { 3, 57, 0, F2SceneConds33 },   // group 85
    { 4, 70, 0, F2SceneConds34 },   // group 86
    { 2, 23, 0, F2SceneConds35 },   // group 87
    { 3, 24, 0, F2SceneConds36 },   // group 88
    { 4, 62, 0, F2SceneConds37 },   // group 89
    { 5, 63, 0, F2SceneConds38 },   // group 90
    { 4, 75, 0, F2SceneConds39 },   // group 91
    { 5, 64, 0, F2SceneConds40 },   // group 92
    { 5, 94, 1, F2SceneConds41 },   // group 93
    { 2, 25, 0, F2SceneConds42 },   // group 94
    { 3, 26, 0, F2SceneConds43 },   // group 95
    { 3, 77, 0, F2SceneConds44 },   // group 96
    { 3, 78, 0, F2SceneConds45 },   // group 97
    { 4, 79, 0, F2SceneConds46 },   // group 98
    { 4, 95, 1, F2SceneConds47 },   // group 99
    { 2, 27, 0, F2SceneConds48 },   // group 100
    { 3, 28, 0, F2SceneConds49 },   // group 101
    { 4, 51, 0, F2SceneConds50 },   // group 102
    { 3, 59, 0, F2SceneConds51 },   // group 103
    { 3, 29, 0, F2SceneConds52 },   // group 105
    { 3, 71, 0, F2SceneConds53 },   // group 106
    { 4, 30, 0, F2SceneConds54 },   // group 107
    { 4, 43, 0, F2SceneConds55 },   // group 108
    { 3, 72, 0, F2SceneConds56 },   // group 109
    { 2, 31, 0, F2SceneConds57 },   // group 110
    { 4, 32, 0, F2SceneConds58 },   // group 111
    { 5, 88, 0, F2SceneConds59 },   // group 112
    { 3, 67, 0, F2SceneConds60 },   // group 113
    { 4, 92, 0, F2SceneConds61 },   // group 114
    { 3, 91, 0, F2SceneConds62 },   // group 115
    { 3, 90, 0, F2SceneConds63 },   // group 116
    { 3, 33, 0, F2SceneConds64 },   // group 118
    { 3, 65, 0, F2SceneConds65 },   // group 119
    { 4, 34, 0, F2SceneConds66 },   // group 120
    { 4, 44, 0, F2SceneConds67 },   // group 121
    { 3, 66, 0, F2SceneConds68 },   // group 122
    { 2, 35, 0, F2SceneConds69 },   // group 123
    { 3, 99, 0, F2SceneConds70 },   // group 124
    { 4, 36, 0, F2SceneConds71 },   // group 125
    { 4, 93, 0, F2SceneConds72 },   // group 126
    { 5, 84, 0, F2SceneConds73 },   // group 127
    { 5, 76, 0, F2SceneConds74 },   // group 128
    { 5, 98, 0, F2SceneConds75 },   // group 129
    { 6, 50, 0, F2SceneConds76 },   // group 130
    { 4, 55, 0, F2SceneConds77 },   // group 131
    { 4, 58, 0, F2SceneConds78 },   // group 132
    { 5, 97, 0, F2SceneConds79 },   // group 133
    { 4, 56, 0, F2SceneConds80 },   // group 134
    { 4, 73, 0, F2SceneConds81 },   // group 136
    { 2, 61, 0, F2SceneConds82 },   // group 137
    { 2, 69, 0, F2SceneConds83 },   // group 138
    { 2, 74, 0, F2SceneConds84 },   // group 139
    { 3, 37, 0, F2SceneConds85 },   // group 173
    { 2, 53, 0, F2SceneConds86 },   // group 174
    { 2, 82, 0, F2SceneConds87 },   // group 175
    { 3, 38, 0, F2SceneConds88 },   // group 181
    { 2, 47, 0, F2SceneConds89 },   // group 182
    { 2, 83, 0, F2SceneConds90 },   // group 183
};
static const int F2SceneRowCount = 91;

} // namespace fnaf

#endif // FNAF2_SCENE_H
