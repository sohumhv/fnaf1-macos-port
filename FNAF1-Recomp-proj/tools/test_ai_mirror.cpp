// Host test: the animatronic AI against the rules read from the original
// event dump (docs/AI_MECHANICS.md; frame 3 groups 188-244, 305-337, 389-412,
// 315-329). Needs no assets and no window.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>
#include <vector>

#include "AnimatronicAI.h"
#include "CameraSystem.h"
#include "DoorSystem.h"
#include "Game.h"
#include "GameTimer.h"
#include "NightConfig.h"
#include "PowerSystem.h"

using namespace fnaf;

static int g_fail = 0;
#define CHECK(cond, ...)                                                \
    do {                                                                \
        if (!(cond)) {                                                  \
            ++g_fail;                                                   \
            std::printf("FAIL line %d  %s  ", __LINE__, #cond);         \
            std::printf(__VA_ARGS__);                                   \
            std::printf("\n");                                          \
        }                                                               \
    } while (0)

struct Rig {
    DoorSystem d;
    CameraSystem c;
    PowerSystem p;
    GameTimer t;
    AnimatronicAI ai;
    AITickResult res[16];
    int tick;
    int n;  // events of the last step
    Rig() : tick(0), n(0) { Restart(1, 1); }
    void Restart(int night, int seed) {
        d.Reset(); c.Reset(); p.Reset(night); t.Reset(); ai.Reset();
        ai.SeedRNG(seed ? seed : 1);
        tick = 0; n = 0;
    }
    void Levels(int f, int b, int ch, int x) {
        ai.SetAILevel(ANIM_FREDDY, f); ai.SetAILevel(ANIM_BONNIE, b);
        ai.SetAILevel(ANIM_CHICA, ch); ai.SetAILevel(ANIM_FOXY, x);
    }
    void Step() {
        d.Tick(1.0f / 60.0f);
        n = ai.OnTick(d, c, p, t, res, 16);
        ++tick;
    }
    RoomId Room(AnimatronicId a) const { return ai.GetAnimatronic(a).currentRoom; }
    // park Bonnie/Chica out of Freddy's way (off the stage)
    void ParkOthers() {
        ai.SetActive(ANIM_BONNIE, false); ai.SetActive(ANIM_CHICA, false);
        ai.GetAnimatronic(ANIM_BONNIE).currentRoom = ROOM_BACKSTAGE;
        ai.GetAnimatronic(ANIM_CHICA).currentRoom = ROOM_KITCHEN;
    }
};

// ---------------------------------------------------------------- RNG
static void TestRng() {
    AnimatronicAI ai;
    ai.SeedRNG(987654321);
    const int N = 2000000;
    static int le[21];
    static int bucket[21];
    int prev = -1, same = 0;
    for (int i = 0; i < N; ++i) {
        int r = ai.RandomRange(1, 20);
        CHECK(r >= 1 && r <= 20, "r=%d", r);
        bucket[r]++;
        for (int L = 1; L <= 20; ++L) if (r <= L) le[L]++;
        if (r == prev) ++same;
        prev = r;
    }
    // Random(20)+1 <= level passes exactly level/20 of the time
    for (int L = 1; L <= 20; ++L) {
        double got = (double)le[L] / N, want = L / 20.0;
        CHECK(std::fabs(got - want) < 0.004, "AI %d roll rate %.4f want %.4f", L, got, want);
    }
    for (int b = 1; b <= 20; ++b)
        CHECK(std::fabs((double)bucket[b] / N - 0.05) < 0.003, "bucket %d = %d", b, bucket[b]);
    CHECK(std::fabs((double)same / N - 0.05) < 0.003, "repeat rate %.4f", (double)same / N);
    int c1 = 0, k1 = 0;
    for (int i = 0; i < N; ++i) {
        if (ai.RandomRange(1, 2) == 1) ++c1;
        if (ai.RandomRange(0, 3) == 1) ++k1;
    }
    CHECK(std::fabs((double)c1 / N - 0.5) < 0.003, "coin %.4f", (double)c1 / N);
    CHECK(std::fabs((double)k1 / N - 0.25) < 0.003, "Random(4)==1 %.4f", (double)k1 / N);
    // each night draws a different sequence (Reset reseeds from rand())
    srand(1); AnimatronicAI a1; a1.Reset(); int s1 = a1.RandomRange(1, 1000000);
    srand(2); AnimatronicAI a2; a2.Reset(); int s2 = a2.RandomRange(1, 1000000);
    CHECK(s1 != s2, "two seeds produced the same first draw");
    std::printf("rng ok\n");
}

// ----------------------------------------------- opportunity timer grid
static void TestOpportunityGrid() {
    // AI 20 always passes the roll, so every Timer boundary is a move.
    Rig r; r.Restart(7, 5); r.Levels(0, 20, 0, 0);
    std::vector<int> ticks;
    for (int i = 0; i < 3000 && ticks.size() < 4; ++i) {
        RoomId before = r.Room(ANIM_BONNIE);
        r.Step();
        if (r.Room(ANIM_BONNIE) != before) ticks.push_back(r.tick);
        if (r.ai.HasAttackOccurred()) break;
    }
    CHECK(ticks.size() >= 3, "bonnie moved %d times", (int)ticks.size());
    if (ticks.size() >= 3) {
        CHECK(std::abs(ticks[0] - 298) <= 1, "first bonnie move at %d", ticks[0]);
        CHECK(std::abs((ticks[1] - ticks[0]) - 298) <= 1, "gap %d", ticks[1] - ticks[0]);
    }
    // an animatronic that wakes late joins the existing grid (v2.191)
    Rig q; q.Restart(1, 9); q.Levels(0, 0, 0, 0);
    for (int i = 0; i < 1000; ++i) q.Step();
    q.ai.SetAILevel(ANIM_BONNIE, 20);
    int moveAt = -1;
    for (int i = 0; i < 1000 && moveAt < 0; ++i) {
        RoomId before = q.Room(ANIM_BONNIE);
        q.Step();
        if (q.Room(ANIM_BONNIE) != before) moveAt = q.tick;
    }
    CHECK(moveAt >= 1190 && moveAt <= 1195, "late wake first move at tick %d (grid ~1193)", moveAt);
    std::printf("grid ok\n");
}

// ------------------------------------------------------- Bonnie / Chica
typedef std::pair<int, int> Edge;

static void RunGraph(AnimatronicId who, std::set<Edge>& seen, bool doorsClosed) {
    for (int seed = 1; seed <= 400; ++seed) {
        Rig r; r.Restart(7, seed);
        r.Levels(0, who == ANIM_BONNIE ? 20 : 0, who == ANIM_CHICA ? 20 : 0, 0);
        if (doorsClosed) { r.d.SetDoor(DOOR_LEFT, true); r.d.SetDoor(DOOR_RIGHT, true); }
        for (int i = 0; i < 6000 && !r.ai.HasAttackOccurred(); ++i) {
            RoomId before = r.Room(who);
            r.Step();
            RoomId after = r.Room(who);
            if (after != before) seen.insert(Edge(before, after));
        }
    }
}

static void CheckGraph(const char* name, const int (*edges)[2], size_t count,
                       AnimatronicId who) {
    std::set<Edge> want, seen;
    for (size_t i = 0; i < count; ++i) want.insert(Edge(edges[i][0], edges[i][1]));
    RunGraph(who, seen, false);   // doors open: reaches the office
    RunGraph(who, seen, true);    // doors closed: retreats
    for (std::set<Edge>::iterator it = seen.begin(); it != seen.end(); ++it)
        CHECK(want.count(*it), "%s illegal move %d -> %d", name, it->first, it->second);
    for (std::set<Edge>::iterator it = want.begin(); it != want.end(); ++it)
        CHECK(seen.count(*it), "%s edge never taken %d -> %d", name, it->first, it->second);
}

static void TestGraphs() {
    const int S = ROOM_SHOW_STAGE, B = ROOM_BACKSTAGE, D = ROOM_DINING_AREA,
              W = ROOM_WEST_HALL, C = ROOM_WEST_HALL_CORNER, Z = ROOM_SUPPLY_CLOSET,
              L = ROOM_LEFT_DOOR, O = ROOM_OFFICE;
    // groups 199-215
    static const int bonnie[][2] = {
        {S,B},{S,D},{B,D},{B,W},{D,B},{D,W},{W,Z},{W,C},{C,Z},{C,L},{Z,L},{Z,W},
        {L,O},{L,D}
    };
    CheckGraph("Bonnie", bonnie, sizeof(bonnie) / sizeof(bonnie[0]), ANIM_BONNIE);
    const int K = ROOM_KITCHEN, T = ROOM_RESTROOMS, E = ROOM_EAST_HALL,
              F = ROOM_EAST_HALL_CORNER, R = ROOM_RIGHT_DOOR;
    // groups 232-244
    static const int chica[][2] = {
        {S,D},{D,T},{D,K},{K,T},{K,E},{T,K},{T,E},{E,D},{E,F},{F,E},{F,R},
        {R,O},{R,E}
    };
    CheckGraph("Chica", chica, sizeof(chica) / sizeof(chica[0]), ANIM_CHICA);
    std::printf("graphs ok\n");
}

// The doorway: shutting the door on Bonnie sends him back; open lets him in.
static void TestDoorway() {
    for (int side = 0; side < 2; ++side) {
        AnimatronicId who = side ? ANIM_CHICA : ANIM_BONNIE;
        DoorSide ds = side ? DOOR_RIGHT : DOOR_LEFT;
        RoomId doorRoom = side ? ROOM_RIGHT_DOOR : ROOM_LEFT_DOOR;
        RoomId retreat = side ? ROOM_EAST_HALL : ROOM_DINING_AREA;
        Rig r; r.Restart(7, 11); r.Levels(0, side ? 0 : 20, side ? 20 : 0, 0);
        for (int i = 0; i < 20000 && r.Room(who) != doorRoom; ++i) r.Step();
        CHECK(r.Room(who) == doorRoom, "never reached the doorway");
        r.d.SetDoor(ds, true);
        bool retreated = false;
        for (int i = 0; i < 4000 && !retreated; ++i) {
            r.Step();
            CHECK(!r.ai.HasAttackOccurred(), "killed through a closed door");
            if (r.Room(who) == retreat) retreated = true;
        }
        CHECK(retreated, "did not retreat from a closed door");
    }
    Rig r; r.Restart(7, 12); r.Levels(0, 20, 0, 0);
    for (int i = 0; i < 40000 && !r.ai.HasAttackOccurred(); ++i) r.Step();
    CHECK(r.ai.HasAttackOccurred() && r.ai.GetAttacker() == ANIM_BONNIE, "no kill on open door");
    // Monitor up when Bonnie walks in: no kill until the monitor goes down
    // (groups 22/225), and he stays inside meanwhile.
    for (int trial = 0; trial < 3; ++trial) {
        Rig m; m.Restart(7, 20 + trial); m.Levels(0, 20, 0, 0);
        m.c.SetMonitorUp(true);
        for (int i = 0; i < 40000 && m.Room(ANIM_BONNIE) != ROOM_OFFICE; ++i) {
            m.Step();
            CHECK(!m.ai.HasAttackOccurred(), "killed with the monitor up");
        }
        CHECK(m.Room(ANIM_BONNIE) == ROOM_OFFICE, "never walked in with the monitor up");
        for (int i = 0; i < 600; ++i) m.Step();
        CHECK(!m.ai.HasAttackOccurred(), "killed while the monitor stayed up");
        m.c.SetMonitorUp(false);
        m.Step();
        CHECK(m.ai.HasAttackOccurred() && m.ai.GetAttacker() == ANIM_BONNIE,
              "no kill when the monitor came down");
    }
    std::printf("doorway ok\n");
}

// ------------------------------------------------------------- Freddy
// He only decides at 4B once an opportunity has armed him (monitor down),
// so wait for that before raising the monitor.
static void WalkFreddyTo4B(Rig& r) {
    for (int i = 0; i < 6000 && r.Room(ANIM_FREDDY) != ROOM_EAST_HALL_CORNER; ++i) r.Step();
    for (int i = 0; i < 1200; ++i) r.Step();
}

static void TestFreddy() {
    {   // path, stage free, monitor down, AI 20 (delay <= 0)
        Rig r; r.Restart(7, 3); r.Levels(20, 0, 0, 0); r.ParkOthers();
        std::vector<int> path; path.push_back(ROOM_SHOW_STAGE);
        for (int i = 0; i < 6000 && r.Room(ANIM_FREDDY) != ROOM_EAST_HALL_CORNER; ++i) {
            RoomId b = r.Room(ANIM_FREDDY);
            r.Step();
            if (r.Room(ANIM_FREDDY) != b) path.push_back(r.Room(ANIM_FREDDY));
        }
        static const int want[] = { ROOM_SHOW_STAGE, ROOM_DINING_AREA, ROOM_RESTROOMS,
                                    ROOM_KITCHEN, ROOM_EAST_HALL, ROOM_EAST_HALL_CORNER };
        CHECK(path.size() == 6, "path length %d", (int)path.size());
        for (size_t i = 0; i < path.size() && i < 6; ++i)
            CHECK(path[i] == want[i], "step %d room %d want %d", (int)i, path[i], want[i]);
        for (int i = 0; i < 3000; ++i) r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_EAST_HALL_CORNER, "left 4B without the monitor going up");
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_4B);
        for (int i = 0; i < 600; ++i) r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_EAST_HALL_CORNER, "moved while 4B watched");
        r.c.SwitchCamera(CAM_1A);
        r.Step(); r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_RIGHT_DOOR, "did not enter with the door open");
    }
    {   // 4B with the door closed: retreats to 4A unless 4A is watched
        Rig r; r.Restart(7, 4); r.Levels(20, 0, 0, 0); r.ParkOthers();
        WalkFreddyTo4B(r);
        r.d.SetDoor(DOOR_RIGHT, true);
        for (int i = 0; i < 400; ++i) r.Step();   // settles; re-armed (a new roll disarms him until the monitor is down)
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_4A);
        for (int i = 0; i < 300; ++i) r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_EAST_HALL_CORNER, "retreated while 4A watched");
        r.c.SwitchCamera(CAM_1B);
        r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_EAST_HALL, "did not retreat with the door closed");
    }
    {   // a blocked step waits and goes the moment it clears (v2.191)
        Rig r; r.Restart(7, 6); r.Levels(20, 0, 0, 0);
        r.ai.SetActive(ANIM_CHICA, false); r.ai.SetActive(ANIM_BONNIE, false);
        for (int i = 0; i < 1200; ++i) r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_SHOW_STAGE, "left the stage while Bonnie stood on it");
        r.ai.GetAnimatronic(ANIM_BONNIE).currentRoom = ROOM_BACKSTAGE;
        r.ai.GetAnimatronic(ANIM_CHICA).currentRoom = ROOM_KITCHEN;
        r.Step();
        CHECK(r.Room(ANIM_FREDDY) == ROOM_DINING_AREA, "blocked step was lost, not kept");
    }
    {   // door zone: 25 %/s on the global second grid, door state irrelevant
        int kills = 0, trials = 0;
        for (int seed = 1; seed <= 600; ++seed) {
            Rig r; r.Restart(7, seed); r.Levels(20, 0, 0, 0); r.ParkOthers();
            WalkFreddyTo4B(r);
            r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_1A);
            r.Step(); r.Step();
            if (r.Room(ANIM_FREDDY) != ROOM_RIGHT_DOOR) continue;
            r.c.SetMonitorUp(false);
            r.d.SetDoor(DOOR_RIGHT, true);   // closing afterwards does not save you
            ++trials;
            int killTick = -1;
            for (int i = 0; i < 60 * 5 && killTick < 0; ++i) {
                r.Step();
                if (r.ai.HasAttackOccurred()) killTick = r.tick;
            }
            if (killTick >= 0) {
                ++kills;
                CHECK(killTick % 60 == 0, "kill off the 1 s grid at tick %d", killTick);
            }
        }
        double rate = trials ? (double)kills / trials : 0;   // 1 - 0.75^5 = 0.763
        CHECK(trials > 500, "only %d trials reached the door zone", trials);
        CHECK(std::fabs(rate - 0.763) < 0.06, "5 s kill rate %.3f want 0.763", rate);
    }
    {   // with the monitor up he never kills
        Rig r; r.Restart(7, 21); r.Levels(20, 0, 0, 0); r.ParkOthers();
        WalkFreddyTo4B(r);
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_1A);
        for (int i = 0; i < 60 * 120; ++i) r.Step();
        CHECK(!r.ai.HasAttackOccurred(), "Freddy killed with the monitor up");
    }
    {   // delay: AI 4 needs 600 ticks per step (1000 - 4*100)
        Rig r; r.Restart(7, 8); r.Levels(4, 0, 0, 0); r.ParkOthers();
        int firstMove = -1;
        for (int i = 0; i < 20000 && firstMove < 0; ++i) {
            r.Step();
            if (r.Room(ANIM_FREDDY) != ROOM_SHOW_STAGE) firstMove = r.tick;
        }
        CHECK(firstMove >= 600, "AI 4 moved after only %d ticks", firstMove);
    }
    std::printf("freddy ok\n");
}

// --------------------------------------------------------------- Foxy
static void TestFoxy() {
    {   // stages 0 -> 3 with the monitor down, then a 1500-tick lurk -> door
        Rig r; r.Restart(7, 2); r.Levels(0, 0, 0, 20);
        int stageAt[4] = {-1, -1, -1, -1};
        for (int i = 0; i < 60 * 80 && stageAt[3] < 0; ++i) {
            r.Step();
            int st = (int)r.ai.GetAnimatronic(ANIM_FOXY).foxyStage;
            if (st <= 3 && stageAt[st] < 0) stageAt[st] = r.tick;
        }
        CHECK(stageAt[1] > 0 && stageAt[2] > stageAt[1] && stageAt[3] > stageAt[2],
              "stage order %d %d %d", stageAt[1], stageAt[2], stageAt[3]);
        CHECK(std::abs(stageAt[1] - 301) <= 2, "stage 1 at %d (5.01 s grid)", stageAt[1]);
        int t3 = stageAt[3], atDoor = -1;
        for (int i = 0; i < 60 * 40 && atDoor < 0; ++i) {
            r.Step();
            if (r.ai.GetAnimatronic(ANIM_FOXY).foxyAtDoor) atDoor = r.tick;
        }
        CHECK(atDoor > 0 && std::abs((atDoor - t3) - 1501) <= 3, "lurk %d ticks", atDoor - t3);
    }
    {   // watching 2A while he lurks starts the run; open door -> kill
        Rig r; r.Restart(7, 2); r.Levels(0, 0, 0, 20);
        for (int i = 0; i < 60 * 80 && r.ai.GetAnimatronic(ANIM_FOXY).foxyStage < 3; ++i) r.Step();
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_2A);
        r.Step();
        CHECK(r.ai.GetAnimatronic(ANIM_FOXY).foxyStage == FOXY_STAGE_4, "no sprint on 2A");
        int t = r.tick, atDoor = -1;
        for (int i = 0; i < 400 && atDoor < 0; ++i) {
            r.Step();
            if (r.ai.GetAnimatronic(ANIM_FOXY).foxyAtDoor) atDoor = r.tick;
        }
        CHECK(atDoor > 0 && std::abs((atDoor - t) - 101) <= 2, "run %d ticks", atDoor - t);
        r.c.SetMonitorUp(false);
        for (int i = 0; i < 10; ++i) r.Step();
        CHECK(r.ai.HasAttackOccurred() && r.ai.GetAttacker() == ANIM_FOXY, "no Foxy kill on an open door");
    }
    {   // door closed: the first bang drains 1 %, nobody dies
        Rig r; r.Restart(7, 2); r.Levels(0, 0, 0, 20);
        r.d.SetDoor(DOOR_LEFT, true);
        for (int i = 0; i < 60 * 80 && r.ai.GetAnimatronic(ANIM_FOXY).foxyStage < 3; ++i) r.Step();
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_2A);
        for (int i = 0; i < 300; ++i) r.Step();
        r.c.SetMonitorUp(false);
        int drain = -1;
        for (int i = 0; i < 200 && drain < 0; ++i) {
            r.Step();
            for (int k = 0; k < r.n; ++k)
                if (r.res[k].event == AI_EVENT_FOXY_BANG) drain = (int)(r.res[k].powerDrained * 10.0f + 0.5f);
        }
        CHECK(drain == 10, "first bang drained %d tenths", drain);
        CHECK(!r.ai.HasAttackOccurred(), "Foxy killed through a closed door");
        int st = (int)r.ai.GetAnimatronic(ANIM_FOXY).foxyStage;
        CHECK(st == 0 || st == 1, "stage after a bang %d", st);
    }
    {   // a raised monitor holds him at the cove
        Rig r; r.Restart(7, 2); r.Levels(0, 0, 0, 20);
        r.c.SetMonitorUp(true); r.c.SwitchCamera(CAM_1A);
        for (int i = 0; i < 60 * 60; ++i) r.Step();
        CHECK(r.ai.GetAnimatronic(ANIM_FOXY).foxyStage == FOXY_STAGE_0, "advanced under a raised monitor");
    }
    std::printf("foxy ok\n");
}

// ----------------------------------------------- nights 1-6 and custom
static void TestNights() {
    // starting levels F/B/C/X and the hourly deltas (groups 305-311, 335-337)
    static const int start[7][4] = {
        {0,0,0,0},{0,3,1,1},{1,0,5,2},{1,2,4,6},{3,5,7,5},{4,10,12,6},{20,20,20,20}
    };
    static const int bonnieAdd[7] = {0,0,1,2,3,3,3};   // +1 at 2, 3, 4 AM
    static const int otherAdd[7]  = {0,0,0,1,2,2,2};   // Chica/Foxy +1 at 3, 4 AM
    for (int night = 1; night <= 6; ++night) {
        Game g; g.Init(night);
        int f = g.GetAI().GetAILevel(ANIM_FREDDY);
        if (night == 4) CHECK(f == 1 || f == 2, "night 4 Freddy %d", f);
        else CHECK(f == start[night - 1][0], "night %d Freddy %d", night, f);
        CHECK(g.GetAI().GetAILevel(ANIM_BONNIE) == start[night - 1][1], "night %d Bonnie", night);
        CHECK(g.GetAI().GetAILevel(ANIM_CHICA)  == start[night - 1][2], "night %d Chica", night);
        CHECK(g.GetAI().GetAILevel(ANIM_FOXY)   == start[night - 1][3], "night %d Foxy", night);
        g.SetDebugGodMode(true);
        int lastHour = -1;
        int levels[7][4];
        for (int h = 0; h < 7; ++h) for (int k = 0; k < 4; ++k) levels[h][k] = -1;
        for (int t = 0; t < 40000; ++t) {
            GameState s = g.Tick();
            if (s == GAME_STATE_PLAYING || s == GAME_STATE_NIGHT_COMPLETE) {
                int h = g.GetTimer().GetHour();
                if (h != lastHour) {
                    lastHour = h;
                    for (int k = 0; k < 4; ++k) levels[h][k] = g.GetAI().GetAILevel((AnimatronicId)k);
                }
            }
            if (s == GAME_STATE_NIGHT_COMPLETE) break;
        }
        CHECK(lastHour == 6, "night %d never reached 6 AM (hour %d)", night, lastHour);
        for (int h = 0; h <= 6; ++h) {
            if (levels[h][0] < 0) continue;
            int wantB = start[night - 1][1] + bonnieAdd[h];
            int wantC = start[night - 1][2] + otherAdd[h];
            int wantX = start[night - 1][3] + otherAdd[h];
            CHECK(levels[h][1] == wantB, "night %d hour %d Bonnie %d want %d", night, h, levels[h][1], wantB);
            CHECK(levels[h][2] == wantC, "night %d hour %d Chica %d want %d", night, h, levels[h][2], wantC);
            CHECK(levels[h][3] == wantX, "night %d hour %d Foxy %d want %d", night, h, levels[h][3], wantX);
            if (night != 4)
                CHECK(levels[h][0] == start[night - 1][0], "night %d hour %d Freddy rose to %d", night, h, levels[h][0]);
        }
    }
    {   // custom night 20/20/20/20 stays capped at 20
        Game g; const int lv[4] = {20, 20, 20, 20};
        g.InitCustomNight(lv);
        g.SetDebugGodMode(true);
        for (int t = 0; t < 40000; ++t) { if (g.Tick() == GAME_STATE_NIGHT_COMPLETE) break; }
        for (int k = 0; k < 4; ++k)
            CHECK(g.GetAI().GetAILevel((AnimatronicId)k) == 20, "custom level %d = %d", k,
                  g.GetAI().GetAILevel((AnimatronicId)k));
    }
    {   // night 4 Freddy: 1 or 2, both seen
        std::set<int> seen;
        for (int i = 0; i < 80; ++i) {
            srand(i + 1);
            Game g; g.Init(4);
            seen.insert(g.GetAI().GetAILevel(ANIM_FREDDY));
        }
        CHECK(seen.size() == 2 && seen.count(1) && seen.count(2), "night 4 Freddy values: %d", (int)seen.size());
    }
    std::printf("nights ok\n");
}

// ------------------------------------------------------------ power-out
static int g_buzz = 0, g_black = 0, g_box = 0;
static void CbBuzz() { ++g_buzz; }
static void CbBlack() { ++g_black; }
static void CbBox() { ++g_box; }

static void TestPowerOut() {
    int killed = 0, phaseOrderBad = 0;
    long sumTicks = 0;
    for (int seed = 1; seed <= 60; ++seed) {
        srand(seed);
        Game g; g.Init(5);
        GameCallbacks cb = GameCallbacks();
        cb.onPowerOutSteps = CbBuzz; cb.onPowerOutBlack = CbBlack; cb.onMusicBoxStart = CbBox;
        g.SetCallbacks(cb);
        g_buzz = g_black = g_box = 0;
        for (int i = 0; i < 400 && g.GetState() != GAME_STATE_PLAYING; ++i) g.Tick();
        g.DebugTriggerPowerOut();
        int lastPhase = 0, ticks = 0;
        while (ticks < 60 * 200 && g.GetState() == GAME_STATE_POWER_OUT) {
            g.Tick(); ++ticks;
            int ph = g.GetPowerOutPhase();
            if (ph < lastPhase || ph > lastPhase + 1) ++phaseOrderBad;
            lastPhase = ph;
        }
        if (g.GetState() == GAME_STATE_JUMPSCARE) { ++killed; sumTicks += ticks; }
        CHECK(g_box == 1 && g_buzz == 1 && g_black == 1, "seed %d callbacks %d %d %d", seed, g_box, g_buzz, g_black);
        CHECK(lastPhase == 3, "seed %d ended in phase %d", seed, lastPhase);
    }
    CHECK(killed == 60, "only %d of 60 power-outs ended in the kill", killed);
    CHECK(phaseOrderBad == 0, "phases skipped or went back %d times", phaseOrderBad);
    // the whole sequence is bounded: 20 s + 20 s + 21 frames + 20 s grid waits <= ~80 s
    CHECK(sumTicks / 60 / 60 <= 80, "mean power-out length %ld s", sumTicks / 60 / 60);
    std::printf("power-out ok (mean %ld s)\n", killed ? sumTicks / killed / 60 : 0);
}

int main() {
    TestRng();
    TestOpportunityGrid();
    TestGraphs();
    TestDoorway();
    TestFreddy();
    TestFoxy();
    TestNights();
    TestPowerOut();
    if (g_fail) { std::printf("%d FAILURES\n", g_fail); return 1; }
    std::printf("ALL AI MIRROR CHECKS PASSED\n");
    return 0;
}
