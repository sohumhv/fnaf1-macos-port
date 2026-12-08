============================================================================
FNAF1-Recomp -- docs/FNAF2_MECHANICS.md
FNAF2 office mechanics as decoded from the events (v2.58 plan basis)
============================================================================

Source: FNAF2 dump "Five Nights at Freddys 2", Events/frame_3_Frame 1_events.txt
(751 groups / 8720 lines), cross-checked with the other frames'
TRANSITIONS + FrameLayout. Companion: docs/DUMP_ATLAS.md (FNAF1 rules).

READING RULES (same as FNAF1): timers are RAW ms (the "(~Ns)" annotations
are a 50 Hz artifact); negated conditions carry other=0x01; act 65 =
alpha coefficient; per-frame counter/alterable decrements = 60 fps.
FNAF2 jump actions print CORRECT names (no FNAF1 name-print bug).

============================================================================
0. THE BIG PICTURE
============================================================================
- 11 AI characters: old Freddy/Bonnie/Chica/Foxy, toy Freddy/Bonnie/Chica,
  Mangle, Balloon Boy, the Puppet, Golden Freddy (+ paper pals non-lethal).
- No doors at all. Defense = the Freddy mask, the flashlight, and the
  music box. The monitor is both your tool and your weakness (several
  animatronics enter the office ONLY while it is up).
- Death = jumpscare on the office frame itself, then the night restarts
  IN PLACE. There is no game-over screen in the real chain (the "gameover"
  frame with 226/228 art exists but nothing routes into it).
- Night = 6 hours x 70 s = 7 minutes. No power drain.

============================================================================
1. STATE AND COUNTERS (all office-frame verified)
============================================================================
viewing (48) 0=office, 1..12 cams · last viewed (100) saved every 0.2 s
lit? (83) flashlight on · battery life (107): max 7000/6000/5000/4000/3000
for nights 1/2/3/4/5+, -1 PER FRAME while lit (~117/100/83/67/50 s total)
night (123) = global night number · time of the night (166) 12..6
being attacked by (155): 1 oldFreddy 2 oldBonnie 3 oldChica 4 oldFoxy
  5 toyBonnie 6 toyChica 7 toyFreddy 8 Mangle 9 Puppet 12 Golden
who got you (142): 4 old Foxy / 5 Mangle (for post-death frames)
puppet kill (206) · office occupied (173) · decide path (175) coin/1 s
in danger (140) · time allowed (151) 100/80/60/55/50/50/45 frames (n1..7)
time left (152) · got you stage (153) 0/1/2 · check and move (154)
blackout timer (193) scare accumulator -> 30 = static+metalrun (G633)
random image (146) hallucination roulette, re-rolled EVERY LOOP monitor-down
music button.alt0 = the music box gauge 0..2000 (init 2000, cap 2000)
per-character alterables: alt0 0 idle/1 armed/2 walking one node;
  alt1 move cooldown frames (decremented per loop; 40/50 when hall-lit,
  stun time when watched-lit, ~500 on retreats); alt2 post-move static 10
  (Puppet: route coin); Mangle alt6 attack-armed; old Foxy alt3 dark-charge
  seconds + alt9 light-on-him frames; old Freddy alt25 monitor-up seconds.

============================================================================
2. AI ROLLS, SCHEDULE, MOVEMENT
============================================================================
Rolls: every 5 s per character Random(20)+1 <= AI -> armed (alt0=1).
  old Foxy: weighted by dark-charge (Random(21)+Random(5)*alt3 <= AI);
  new Foxy/BB/Golden strict <; paper pals <=.
Schedule (G518-528): N1: h2 toyB2 toyC2; h3 toyB3 toyF2. N2: h1 toyF2 toyB3
  foxy1 BB3 mangle3 toyC3 golden rnd. N3: oldB1 BB1 oldC1 foxy2 golden rnd;
  h1 oldF2 oldC2 foxy3 toyB1 oldB3 BB2 toyC1. N4: mangle5 BB3 foxy7 oldB1
  golden rnd; h2 oldC4 oldF3 oldB4 toyB1. N5: toyF5 oldF2 oldB2 oldC2
  mangle1 BB5 foxy5 golden rnd; h1 oldF5 oldB5 oldC5 foxy7 mangle10 toyF1.
  N6: oldF5 oldB5 oldC5 mangle3 BB5 foxy10 golden rnd10; h2 oldF10 oldB10
  oldC10 toyB5 toyC5 BB9 mangle10 toyF5 golden3 foxy15. Puppet AI
  (G637-643): 1/5/8/9/10/15 (n1..6+). Night 7 = custom counters 181-190.
  Caps: most <=15, old Foxy <=17, Golden <=10 (force-0 on nights <6).
Arming gates: stage pairs (old F waits for old B AND old C to leave cam 8;
  toy F waits toy C off cam 9; toy C waits toy B off cam 9 — skipped on
  night 7); toys/old F won't move while their current cam is watched;
  Mangle arms only while unwatched.
Movement (one node per arming; NOTHING enters a hall while the hall light
  is on): old Freddy 8->7->3->{hall2 | back to 7}; hall2->office (monitor
  UP, office unoccupied); mask+unlit at hall2 -> retreat to 3 (huge cd).
  old Bonnie 8->7->hall1->1->5->office. old Chica 8->4->2->6->office.
  old Foxy 8->hall1->box (light off), who-got-you=4. toy Freddy 9->10->
  hall1->hall2->office. toy Bonnie 9->3->4->2->6->office. toy Chica 9->7->
  hall1->1->5->office. Mangle 12->11->10->7->hall1->2->{6|1}->office
  (masked leave 10%/s; desk arm on flip done). BB 10->7->3->1->5->office
  (mask removes 10%/s; blocks lights while present). Puppet 11->10->7->
  {3|4}->...->office->(10%/s)->box. Paper pals: teleport to office view
  (non-lethal) when armed and cam 4 is NOT watched.
Kill delay: entering office needs the monitor up; in office the danger
  countdown runs (see 3); monitor-up-too-long: old freddy alt25 >=
  20*Random(night)+2 s of continuous monitor -> straight to the box.

============================================================================
3. OFFICE ENCOUNTER PIPELINE
============================================================================
in danger=1 -> time left := time allowed; got you stage=1.
  Mask during the window -> stage 0 (attacker returns home).
  Expire -> stage 2; the darkening overlay (alt0 0..300, flicker at
  20/100/200, hide 250) reaching 300 -> check and move: stage 0 -> home;
  stage 2 -> got you box. **At the box (v2.168, the dump's own rules):**
  g421-434 — a character at the box + the monitor LOWERING ("flip down")
  or the mask RISING ("mask up") -> "being attacked by" (the death);
  g423-426 — at the box + the mask fully on + a 1 s timer + Random(2)==1
  -> a 50% kill per second; g592-595 — the same + Random(10)==1 -> a 10%
  escape home (old Freddy/Bonnie -> cam 7, old Chica -> cam 4, new Freddy
  -> cam 9). Both rolls need the mask ON, and without the mask nobody
  dies at the box — the danger is the flip/mask animation. The old
  Foxy is special: g255 puts him at the box (who got you = 4) and
  g436-438 fire the jumpscare on the next 10 s timer tick — so he
  stands in the office for ten seconds first. Extra
  triggers: toy
  Bonnie + monitor up -> box; old-anims flip-down/mask-up animation plays
  -> attacked; Puppet box = immediate; Mangle armed + monitor down = box;
  Golden box + 1 s tick = attack.
Dispatch: attack animation value 12-21 per attacker + Xscream3 ch12;
  Puppet adds puppet kill=1; after >=40 ticks or anim end -> NIGHT
  RESTARTS IN PLACE (positions re-init, hour reset to 12, night re-read).
  **The death route (v2.166):** the office's G451-G458 all end with
  `DO Game act #2 (Jump to frame) -> frame 3 "Frame 1"` — the scare is
  followed by the OFFICE FRAME RELOADING, so the night starts over in
  place (12 AM again, the same night). The "gameover" face screen
  (frame 6) is NOT the death screen in the dump: the only route into it
  is the night card's fallback edge (frame 2's G11), and that is the
  door to the 8-bit chain (frame 6 -> frame 19, 1/1000). The port used
  to send the death to the face and the title — it now follows the
  dump, and the card's rare1 round-trip (frame 18 -> frame 2) falls
  into the face screen exactly like the dump.

============================================================================
4. MASK / FLASHLIGHT / MUSIC BOX
============================================================================
Mask: mask.alt0 0 off/1 lowering/2 on/3 raising; FENCING_43/42 ch7;
  breathing ch8 60/0; mask closes the monitor, forces lit?=0, hides
  battery/night HUD/flip buttons. Defenses: old B/C/F + toy F danger
  defused; toy B leaves 50%/s (33% in danger); toy C 10%/s; Mangle 10%/s;
  BB 10%/s; old Freddy box-escape 10%/s. Puppet IMMUNE (no group).
  toxic meter (0..20, +1/0.5 s masked, -1/0.5 s off) is COSMETIC ONLY.
  The dump's alt12 timer is broken by a per-loop reset (G179) — the
  retire rules for BB/Mangle/toy C via alt12>=5 are dead code.
  **The HUD rules (v2.166):** G196 hides the night counter, the "night
  text", the "time of the night" counter and the "AM" art while
  mask.alt0 != 0, and G185 hides the "battery life" counter and the
  battery gauge ("Active 22"); G195/G193 show them again with the mask
  down. G167/G184 hide the two flip buttons ("flip panel button",
  "flip mask button") the same way. The mask art itself only covers
  the lower two thirds of the screen, so without these rules the clock
  and the battery stayed readable through the mask.
Flashlight: hold (office G35 / cams G36-37); error click ch12; off on
  release/battery 0/danger/mask/BB-desk. Reveals lit hall views; freezes
  hall entries (alt1=40/50); pushes old Foxy back (alt3=0, alt9+=1/frame;
  at alt9 > 100+night he retreats + 500+Random(500) cd); Golden attack if
  lit on him; vent lights = hold over left/right light zones (BB blocks
  with error; auto-off 0.2 s; views 37/53/82 and 38/47/83).
Music box: wind = hold the button on CAM 11: +5/frame, windup2 every 0.5 s,
  wind-lock 10; <300 while holding snaps to 300. Drain per 50 ms not
  winding: N1/N2 -2, N3 -3 (-4 demo), N4 -4, N5 -5, N6/N7 -6. Gauge <= 0:
  every 1 s Random(20)+1 <= Puppet AI -> emerge stage 1..3 (winding stops
  further stages, never re-boxes); stage 3 + roll -> walking. In office:
  10%/s -> box -> attacked=9. danger 1/2 sprites at gauge <=400 (angry
  face <=200) once he left cam 11; melody ch13 vol 40 (cam11) / 15
  (cam10,12) / 5 (cam9) / 0; N1: full gauge and no drain during 12-1 AM.
Battery (the low charge, v2.166): the dump's G171 sets a 200 ms TIMER on
  the "battery life" counter while the mask is down and the charge is in
  1..500 (G193 stops it above 500). NO group listens to that timer — the
  counter's timer condition never appears anywhere in the dump's event
  list, and the ctfak runtime does not implement counter timers either —
  so in the original this timer has NO visible effect. The real low
  charge rules are the HUD ones (G172 hides the gauge at 0, G185 hides it
  under the mask); the port implements those and leaves the timer as the
  no-op it is.

============================================================================
5. FEEDS / VIEWS (Active 16 values per cam, later groups override)
============================================================================
cam01 27/28/51/59 · cam2 33/65/34/44/66 · cam3 29/71/30/43/72 ·
cam4 31/32/88/67/92/91/90 · cam5 13/14/96/52/60/100 · cam6 15/16/45/68/81
(+ribbons) · cam7 21/48/22/49/57/70 · cam8 23/24/62/63/75/64/94 ·
cam9 46/39/41/89/12/40/42/89 · cam10 17/85/18/87/54/86 ·
cam11 25/26/77/78/79/95 · cam12 19/20/80.
Known quirks: cam 9 with only toy Bonnie gone matches no view (stick);
cam 4 unlit shows toy Bonnie's eyes (G116); rare cam5/8/11 images bump
blackout timer (30 = static+metalrun); random image==9 -> JJ under the
desk; Shadow Bonnie = 1-in-1,000,000 per monitor flip, ends the app in 4 s
(replicate the "crash"); desk plushes from Ini c1..c10; Halloween pumpkin
on Oct 31 (system date); BB laugh every 2 s at the desk; Mangle radio
garble by location + 1 s noise barrage at the desk; popstatic during hall
blur; With_S2 breathing at close-by.

### The rows are generated (v2.162)

The feed selection is 91 event groups (g44-g139 for the cams and the
office, g173/g174/g175 and g181/g182/g183 for the two vent lights), and
every row has the same shape:

* "viewing" == N · "lit?" == N · the "random image" counter <cmp> N
* a character COLLIDES (or - negated - does NOT collide) with a zone
  object ("cam 01".."cam 12", "hall stage 1/2", "in office",
  "got you box")
* an object's alterable[0] <cmp> N (the golden, the sock puppet, the
  "hall movement", the left/right vent light)

The port used to carry a hand-written transcription of those groups and
it had drifted: the "the character is NOT in the zone" branches were
missing in cams 1/2/3/4/8, a few values were swapped (cam 1: 28 and 51)
and the office rows for a character standing in the office (61/69/74)
and for the vent lights (37/38/47/53/61/69/74/82/83) were not there at
all.  A random-state comparison put the two tables apart in **26% of all
states**.  The rows are now generated from the dump
(`tools/offline/gen_f2scene.py` -> `include/FNaF2Scene.h`) and evaluated
in order - the LAST matching row wins, the CTF event system's rule.  The
generated table was checked against the dump over 50,000 random states:
no differences.

### The flashlight and the hall lights (v2.162)

The dump's rules, as implemented now:

* **g35-g43** - the flashlight is ON while the key is held and the
  battery is alive, nobody is attacking and BB is not at the desk.  It
  works in the office (g35) AND on the cameras (g36 for viewing > 0
  except 10, g37 for viewing == 10) - the lit camera feeds are a
  different picture, so the light is usable with the monitor up.  The
  mask only blocks it in the office (g35 checks mask.alterable[0] == 0).
* **g38** - the "denied" click: the flashlight key is PRESSED while BB
  is at the desk.
* **g170** - the battery drains 1 per frame while the light is on (also
  on the cameras - g170 has no "viewing" condition).
* **g354** - the "viewing hall light" counter (the office is lit) is
  set only while viewing == 0; g353 clears it every second.  **g613** -
  the golden attacks when that counter is 1, i.e. the flashlight has to
  be on IN THE OFFICE.
* **g187-g190** - the vent (hall) lights work only with the monitor
  DOWN (viewing == 0), the mask open and BB not at the desk; g2/g3 clear
  them when the monitor moves.  Their lit hall views are the scene rows
  37/38/47/53/61/69/74/82/83 (the left/right light groups).


============================================================================
6. CLOCK / NIGHT FLOW
============================================================================
AM counter +1/s; >=70 -> hour++ (12->1 special) — 70 s/hour, 6 h = 7 min.
Phone: one shot at 2000 ms, call 1b..6b ch21 (N1-6), mute button hides
after 29 s or on click. 6 AM (time of the night == 6) -> frame 4 "static"
(stare loop) 5 s -> "next day": night number += 1, level saved; then:
night 2 -> card; nights 3/4/5 -> dream cutscene -> "it's me" error ->
card; night 6 -> the end (paycheck) + beatgame=1; night 7 -> the end 2
+ beat6=1; night 8 -> the end 3 (+beat7 if all-20). Death restarts the
night in place. Cheat: honk + C + D + NumPlus -> 6 AM.

============================================================================
7. DO NOT PORT (demo leftovers / dead code)
============================================================================
Game act #8 "expression jumps" G34/62/63/104/146 (alterable 11 never
written — dead); the broken alt12 mask timer (G179) — reproduce the
10%/s rolls, skip alt12; chicalookatyou (needs mask alt0==99); G740;
puppet-face hallucinations G365-368 (gated on a never-set flag);
blackout in progress / close it all / test 4 counters; the 1-in-10
static->quit branch after 6 AM (demo leftover).

============================================================================
8. NON-OFFICE FRAMES (quick map)
============================================================================
boot disclaimer (2000 ms) -> title (rare1 1/1000 = eyeless Toy Bonnie) ->
title (menu: options New Game/Continue/6th/custom; stars from INI
beatgame/beat6/c1; Continue <=5; New Game -> ad newspaper 9 s -> card) ->
card "12:00 AM Nth Night" 2.6 s (1/1000 rare1 Withered Foxy) -> office.
6 AM chain: static -> next day (chimes+cheer+confetti; night+1, level
saved; c<mode>=1 for custom challenges) -> dream (2500-px 8-bit pizzeria
panorama, night-specific scenes) -> "it's me" error -> card. After night
5/6/7: the end* paychecks -> title. **The death** = the scare and then
the office frame reloads (the night restarts in place — see §3).
**The gameover face screen** (frame 6) is the night card's fallback
edge (frame 2's G11), not the death screen; it is the door to the 8-bit
chain: the card's rare1 round-trip (frame 18 -> frame 2) falls into it,
and from there a 1/1000 goes to the 8bit "SAVE THEM" hub -> load -> the
8-bit minigame cycle (SAVE HIM / HELP THEM / party) driven by INI turn.
Frame 26 "demo end" is dead in the retail build: its only route (the
next day) is gated on the "DEMO?" counter, which no group ever writes.
Title wipe: Delete held -> full INI reset (incl. c1..c10).
Xbox-port note: FNAF2 jump names print CORRECTLY (no FNAF1 bug).
============================================================================

## v2.169 — the counters that were missing (the dump read end to end)

The dump was read group by group; the full verdict is in
`FNAF2_DUMP_REVIEW.md`. What changed in the RULES:

* **"last viewed" (g155)** — remembers the camera every 200 ms, so the
  monitor comes back up on the camera you were watching (g149: cam 9,
  g150: cam 7 on night 7, g151: the remembered camera).
* **"decide path" (g589)** — a coin rolled ONCE A SECOND; the old Freddy
  (g241/g242) and the new Foxy (g261/g262) branch on it. Before this the
  port rolled a fresh coin on every movement step.
* **"office occupied" (g557)** — clears itself after 490 ms. It is a
  short lock, not a sticky flag: the old build blocked the office until
  the character left.
* **The music box** — the wind lock (g492/g502) blocks the drain while you
  wind it; on the first night the box is REFILLLED to 2000 in the hours 12
  and 1 (g606/g607).
* **The old Foxy** — his charge is zeroed every second on the first night
  (and on the second night at 12/1 AM, g694-696), so he never reaches the
  box there; at cam 8 with the hall light on the charge falls by 1 every
  500 ms (g686) instead of being reset.
* **"drop everything" (g148/g163/g439/g480/g562-565)** — every 10 s a
  character standing in the office while you watch the cameras makes the
  game force the monitor down and the mask up. The dump's third
  on-screen button ("drop button", g477/g478) does the same on demand;
  in the port it is the B button.
* **The monitor button (g147)** is refused while you are in danger or
  being attacked.
* **Shadow Bonnie (g627-631)** — every time the monitor goes down there is
  a 1-in-1 000 000 chance that he appears; 4 s, the flashlight drives him
  away, otherwise the application ends.
* **"maxed mask" (g710/g712)** latches when the toxic meter reaches 20.
* **The sounds** — footsteps, the new Foxy's metal steps, the balloon boy's
  echoes, the radio static that follows the new Foxy and the `With_S2`
  breathing when somebody is close by.
