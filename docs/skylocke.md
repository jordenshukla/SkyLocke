# Nuzlocke and SkyLocke

Two challenge runs, off by default, in the portal menu's **Options** (Start in the menu). They sit on
top of the other run rules (Soul Gem run, team size per level) and share the run file with them.

**One run per game save** (2026-12-07): in Spyro's Adventure the run file is `challenge_run.txt` in
the folder of the save being played (`<user data>\<profile>\415608AB\00000001\<slot>`, next to
its `SLOT.DAT`). Each save has its own run: party, fallen, credits, shops and challenge; a new game
starts a new run, and deleting a save deletes its run. The save is known when the game opens its
`SLOT.DAT` (loading it, starting a new game in it, saving): `src/hooks/where_hook.cpp`
`OnOpenedSave` looks up the slot folder the game mounted, and the log says "Run: playing the save in
...". Until then there is no run: the shop sells nothing and nothing is written. The other five
games still keep one run for all of them, `soul_gem_run.txt` in the figures folder.

## Nuzlocke

- A Skylander that runs out of health has **fallen** for the rest of the run. The portal menu won't
  put it on again, and its card is dark with a grey cross and **FALLEN**. Every version of it has
  fallen too (Legendary, Series 2, ...).
- Turn the **Soul Gem run** on as well for the "catching" rule: you only get the Skylanders you find.
- **Revive the last fallen** undoes a knockout that shouldn't have counted. **New run** brings every
  fallen Skylander back.

How a knockout is seen, in Spyro's Adventure (`src/hooks/extras.cpp`): every frame, each player's
Skylander's health, the fields the game's own `player_health` reads. A player is found by the
controller its control component keeps (object +396, the user at +0x1C), so in co-op the right
player's Skylander falls. A knockout is a health that was above zero and then stays at zero for 20
frames. The game's own "this Skylander needs a break" text counts too
(`src/game/portal_prompt_watch.cpp`), and now goes to the player the health watch saw at zero
instead of always player 1.

## SkyLocke

A Nuzlocke with a shop economy. SkyLocke is a Nuzlocke whether or not the Nuzlocke switch is on.

- Only **owned** Skylanders can be played. Any other one is locked in the menu: "You don't own it
  yet: buy it in the shops".
- **Credits** are shared by every Skylander, in one wallet. They come only from **finishing a level
  for the first time**: 400 at the Normal challenge, more at a harder one (below). Coins picked up
  are the figure's own gold as usual and add nothing to the wallet. A level played again pays
  nothing.
- **Challenge:** a tab of the shop. Pick how hard your next levels are; your Skylanders take more of
  every hit, and the level pays more:

  | Challenge | Damage taken | Level pays |
  |---|---|---|
  | Normal | 100 % | 400 |
  | Hard | 150 % | 600 |
  | Brutal | 200 % | 900 |
  | Nightmare | 300 % | 1400 |

  A level takes the challenge chosen when it starts; a change in the middle counts from the next
  level, and the shop's Challenge tab shows the one the current level is played at. How it's done
  (`src/hooks/extras.cpp`): each frame, when a player's Skylander's health went down since the last
  frame, the loss is made bigger by writing the health lower. Every loss counts, from enemies and
  from the level (falling off, hazards) alike, and the hubs are never harder.
- **The portal's tabs** become one, **Party**: the Skylanders owned in this run, each one bought or
  won put there by itself. Its first row, **All**, has every one of them; then a row per element.
  Fallen ones are last in their row (marked FALLEN). Recent, the game tabs and Magic Items are gone
  while SkyLocke is on.
- **The SkyLocke shop** is a screen of its own in the portal menu. While SkyLocke is on, a gold
  **Shop** tab with the credits sits first in the menu's tab row: click it, press **LT** on the first
  tab, press **Back** on the controller (on its own) or **M** on the keyboard, or pick **SkyLocke
  shop** in Options. At the start of a run it
  opens by itself for the free starter. **LB / RB** switch between its tabs; each Skylander is a card
  with its picture, tier (stars) and price, and the panel on the left shows the one chosen large.
  **My Team** lists everyone owned, fallen ones marked. The tabs:
  - **Free starter:** at the start of a run, four offers, each of another element, from tiers 1 and 2.
    One is free.
  - **Toy Store:** six Skylanders at full price, every tier.
  - **Bargain Bin:** up to three tier 1 Skylanders at half price.
  - **Test your luck:** a claw machine. A try costs 100 credits; press to start the claw, press again
    to grab. Stopping in the green zone wins a random Skylander, anywhere else wins nothing. The claw
    swings faster with every restock.
- The shops **restock** after every level finished for the first time (also with SkyLocke on its
  own: before, the level finish was only looked at in a Soul Gem run). A bought Skylander leaves its
  slot to the next in line. Owned and fallen Skylanders never show up.
- The run is **over** when nobody owned is standing and the credits buy nothing (not the cheapest
  offer, not a claw try). The menu says so.

The rules and numbers are in `thirdparty/skylanders-portal/src/portal/skylocke_logic.h` (unit-tested
by `tests/skylocke_logic_test.cpp`):

| What | Value |
|---|---|
| A first level finish | 400 credits × the challenge (`kLevelCredits`, `kChallenges`) |
| Toy Store prices, tier 1 / 2 / 3 | 300 / 600 / 1000 |
| Bargain Bin | 50 % of the Toy Store price |
| Claw try | 100, zone 0.42 to 0.58 of the swing |
| Toy Store / Bargain Bin slots | 6 / 3 |

Tiers are a first guess, to tune by playing (`kTier1`, `kTier3` in `skylocke_logic.cpp`; the rest are
tier 2). A Skylander from an earlier game than the one being played is a tier lower.

- **Tier 1:** Boomer, Dino-Rang, Double Trouble, Slam Bam, Sonic Boom, Voodood, Warnado, Wham-Shell,
  Zap, Zook.
- **Tier 3:** Drobot, Eruptor, Ghost Roaster, Hex, Lightning Rod, Spyro, Stealth Elf, Wrecking Ball.

## Not yet

- **A challenge for the boss alone:** the challenge makes the whole level harder, its boss with it.
  Making only the boss fight harder (or giving the boss more health) needs the game to say when a
  boss fight is on, or which enemy is a boss, and that isn't found yet: a job for the developer kit
  (a write watch on a boss's health bar, or the enemies' damage rule, SpyroEnemyDamageRule, with the
  attacker in it).

- **Real toys on a real USB portal** reach the game without the menu, so neither rule can stop
  them, as with the other run rules.
- **Upgrades anywhere, with the shared wallet:** the game's upgrades spend the figure's own gold at
  Persephone in the hub. Spending the wallet would mean writing the figure's gold and opening
  Persephone's screen from a level, and that needs reverse engineering first.
- **Not tested in the game yet.** The rules are unit-tested and every changed file compiles, but no
  build of the game has run them. The knockout watch's thresholds (health at zero for 20 frames) may
  need adjusting.
