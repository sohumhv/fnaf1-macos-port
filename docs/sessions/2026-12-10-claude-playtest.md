# macOS stability and playtest results, 2026-12-10

MacBook Air (M1, 8 GB), macOS 26.7.3, arm64 build, branch
`claude/fnaf1-stability-playtests`, v2.184. Input was scripted
(`FNAF_PLAYTEST=1`); no person played. Audio was measured at the output
mixer, not listened to.

## Nights (god mode, first 60 s at 1x, then the whole simulation at 2x)

| Run | Started from | AI at start F/B/C/X | Reached 6 AM | Notes |
|---|---|---|---|---|
| 1 | title, New Game | 0/0/0/0 | yes | newspaper, night card, call 1 |
| 2 | chained from 1 | 0/3/1/1 | yes | call 2 |
| 3 | chained from 2 | 1/0/5/2 | yes | call 3 |
| 4 | chained from 3 | 2 (random)/2/4/6 | yes | call 4 |
| 5 | chained from 4 | 3/5/7/5 | yes | call 5 |
| 6 | command line | 4/10/12/6 | yes | |
| 7 | Customize screen | 5/5/5/5 | yes | |
| 7 | Customize screen | 20/20/20/20 | yes | |

Every night: hour edges at 5400/10740/16080/21420/26760/32100 game ticks,
average 59.8-59.9 fps (lowest 5 s window 58.8), no silent window while
playing, no sample above full scale, no crash.

The runs overlapped and shared one save folder, so progression was checked
separately (below). Nights 6 and 7 were not unlocked through the menu.

## Progression (forced 6 AM, private save per run)

Before the fix, nights 5-7 left `beatgame`, `beat6`, `beat7` at 0. After it,
night 5 wrote `beatgame=1`, night 6 `beat6=1`, 20/20/20/20 `beat7=1`.

## Jumpscares (AddressSanitizer + UBSan build, god mode off)

| Scare | How triggered | Result |
|---|---|---|
| Freddy, Bonnie, Chica, Foxy | forced | animation, scream, game over, title |
| Power-out Freddy | forced power-out, natural sequence | music box, steps, scare |
| Golden Freddy | real office appearance, forced arm | scare, then game over (see below) |
| 1987 custom night | Customize screen | creepy face, title |
| Natural death, 20/20/20/20 | not forced, 3 runs | Bonnie at tick 1790 all 3 times |

No AddressSanitizer errors. UBSan reported three undefined operations (two
RNG overflows, one negative shift), now fixed.

## Open, not changed

- Both RNGs start from a constant seed and are never seeded, so every attempt
  at a night plays out the same way. Their low bits also have a short period.
  Each night above therefore explored one AI path.
- Golden Freddy: the dump ends on "creepy end" (image 548) and closes the app.
  The port draws image 545 ("creepy start") and goes to game over, because the
  logic tick wins the race against the `exit(0)` in the render path.
- 1987: the dump also goes to "creepy end" and closes; the port returns to
  the title.

## Not verified

- Tearing: not observed in captures, which cannot show display tearing. Needs
  a human eye. Frame pacing and broken texture blocks were fixed.
- Sound by ear, a physical keyboard or gamepad, and a night with a human
  playing without god mode.
- The Xbox 360 build (shared files changed: `main.cpp`, `Game.cpp`,
  `AnimatronicAI.cpp`, `PakLoader.cpp`).

## Repeat a run

```sh
cd <build dir>
FNAF_PLAYTEST=1 FNAF_GOD=1 FNAF_TIMESCALE=2 FNAF_TIMESCALE_AFTER=60 ./fnaf_macos
```

Other switches: night as the first argument, `FNAF_CUSTOM=f,b,c,x` (with
night 7), `FNAF_IDLE=1`, `FNAF_SCARE=freddy|bonnie|chica|foxy|powerout|golden|sixam`,
`FNAF_FRAMES=<dir>`, `FNAF_FRAMES_EVERY=<n>`. Progress is written to the real
save unless `CFFIXED_USER_HOME` points at a scratch folder.
