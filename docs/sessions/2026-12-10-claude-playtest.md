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

## Follow-up, v2.185

| Check | Result |
|---|---|
| Random seed (custom night 8/8/8/8, first 2300 ticks of room moves) | `FNAF_SEED=5` twice: identical moves. Three unseeded runs: three different sequences |
| Clock, 1x, window minimized, night 1 | 1 AM 90.6 s and 2 AM 179.6 s after the night began; 60.0 fps apart from about 0.6 s lost while the window minimized (the clock still counts frames) |
| Golden Freddy, 1987, 1/10000 roll (forced) | image 548, XSCREAM2, app closed with exit 0, ASan/UBSan quiet |
| New Game through night 5, from the title | each 6 AM led to the next night; night 5 wrote `beatgame=1`, `level=6` |
| Continue with `level=3`; with `level=6` | started night 3; started night 5 |
| 6th Night row | night 6; wrote `beat6=1` |
| Custom Night row, 20/20/20/20; 3/3/3/3 | `beat7=1`; `beat7` stayed 0 |
| 6th Night row while locked | cannot be selected |

6 AM was forced in the progression runs (`FNAF_SCARE=sixam`).

Keys, sent as Cocoa key events to the app: A/D look left/right, W/S look
up/down, J/L/I/K right stick, arrows camera navigation, Space monitor/confirm,
Return Start (confirms on the title), Backspace back, Q/E lights, 1/2 doors,
F is X, R is Y. Left+Right Ctrl together open the tuner (one alone does
nothing; the pair was not tested). Escape is not mapped, while the original
quits on Escape.

Camera static: the strength now follows the event data. Held on Pirate Cove,
the feed measures mean luma 19.5 and p95 55, against 11.9 and 34 noted in
`OVERLAY_MAP.md` for an original screenshot. The crop may differ, so this was
not tuned further. The white flash on a camera switch
defaults to 50% in the port's settings, while the game draws it at 100%.

## Open, not changed

- The title static is drawn as alpha-over. The frame data gives it ink effect
  9 (additive in Clickteam), so the Freddy behind it is much dimmer here.
- The title's 1/1000 "creepy start" roll (group 62) is not implemented.
- There is no mouse input; the original is mouse driven.

## Not verified

- Tearing: captures cannot show display tearing. Needs a human eye.
- Sound by ear, a physical keyboard or gamepad, and a night with a human
  playing without god mode.
- The Xbox 360 build, which is out of scope for the macOS port.

## Repeat a run

Playtest runs are hidden: no window, no Dock icon, and the app in front keeps
focus. Sound still plays unless `SDL_AUDIO_DRIVER=dummy`. `FNAF_VISIBLE=1`
shows the window (`FNAF_KEYTEST` and `FNAF_MINIMIZE` need it).

```sh
cd <build dir>
FNAF_PLAYTEST=1 FNAF_GOD=1 FNAF_TIMESCALE=2 FNAF_TIMESCALE_AFTER=60 ./fnaf_macos
```

Other switches: night as the first argument, `FNAF_CUSTOM=f,b,c,x` (with
night 7), `FNAF_IDLE=1`, `FNAF_SCARE=freddy|bonnie|chica|foxy|powerout|golden|sixam`,
`FNAF_FRAMES=<dir>`, `FNAF_FRAMES_EVERY=<n>`, `FNAF_SEED=<n>`,
`FNAF_KEYTEST=1`, `FNAF_MENU=continue|sixth|custom`, `FNAF_MENU_RETURN=1`,
`FNAF_MINIMIZE=1`, `FNAF_FORCE_EGG=1`. Progress is written to the real
save unless `CFFIXED_USER_HOME` points at a scratch folder.

## Follow-up, v2.186

Fixed the three open items above except mouse input: the title static is
additive, "creepy start" is implemented, and Escape follows the original.

| Check (hidden, scratch save) | Result |
|---|---|
| Title capture before and after | Freddy was not visible before; visible after |
| `FNAF_FORCE_CREEPY_START=1` | face and eyes drawn, silent, title ambience back after 10 s |
| `FNAF_ESC` = DISCLAIMER, MENU, PLAYING | app quit |
| `FNAF_ESC` = NEWSPAPER; NIGHT_CARD | skipped to the night card; ignored |
| Escape during creepy start | ignored |
| `ctest` (Metal window test off) | 3/3 passed |
| Installed `FNAF1.app`, hidden run | 605 textures and 52 sounds loaded from the bundle |

The Xbox 360 side of these changes (the additive blend and creepy start) has
not been compiled.

## Follow-up, v2.187: mouse

Checked hidden with posted mouse events (`FNAF_MOUSE`) on a scratch save: title
hover and click, newspaper skip, both doors and lights on and off, monitor up
and down from the bar, camera choice on the map, hover pan to the right, and
Custom Night arrows and READY (night 7 started). The mute call click and the
nose were checked only by the unit test of their areas, and nobody has used a
real mouse yet.

## Follow-up, v2.188: night card flash, camera tour

The night card repeated the blip-flash frames for its whole length. The dump
plays them once (about 0.24 s) and destroys the object; fixed and checked with
captures every 4 frames. `FNAF_CAMTOUR=1` with `FNAF_CUSTOM=20,20,20,20` and
night 7 clicked each of the 11 cameras six times; every click selected the
right camera and all eleven feeds drew with their labels. Nothing was compared
with an original screenshot, so brightness of the feeds is still unchecked.
