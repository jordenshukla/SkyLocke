# Nuzlocke and SkyLocke

Two challenge runs, off by default, in the portal menu's **Options** (Start in the menu). They sit on
top of the other run rules (Soul Gem run, team size per level) and share the run file with them:
`soul_gem_run.txt` in the figures folder, one run for all six games.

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
- **Credits** are shared by every Skylander: each coin any of them picks up also goes into one
  wallet (`GoldGainHook`, `src/hooks/multiplier_cheats_hook.cpp`, after the gold multiplier). The
  figure's own gold is left as it is.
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
- The shops **restock** after every level finished for the first time. A bought Skylander leaves its
  slot to the next in line. Owned and fallen Skylanders never show up.
- The run is **over** when nobody owned is standing and the credits buy nothing (not the cheapest
  offer, not a claw try). The menu says so.

The rules and numbers are in `thirdparty/skylanders-portal/src/portal/skylocke_logic.h` (unit-tested
by `tests/skylocke_logic_test.cpp`):

| What | Value |
|---|---|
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

- **Real toys on a real USB portal** reach the game without the menu, so neither rule can stop
  them, as with the other run rules.
- **Upgrades anywhere, with the shared wallet:** the game's upgrades spend the figure's own gold at
  Persephone in the hub. Spending the wallet would mean writing the figure's gold and opening
  Persephone's screen from a level, and that needs reverse engineering first.
- **Not tested in the game yet.** The rules are unit-tested and every changed file compiles, but no
  build of the game has run them. The knockout watch's thresholds (health at zero for 20 frames) may
  need adjusting.
