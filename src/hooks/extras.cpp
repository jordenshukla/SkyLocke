// The Extras page's cheats.
//
// No health loss: each player's Skylander gets its health back to full at the start of every frame.
// The fields are the ones the game's own Lua function player_health(player) reads (its native
// sub_822444E8 -> sub_82938A08, found 2026-11-01 through the script function list at 0x82AD6580:
// name, alias, function): the current health as a float at +688 of the player's health component,
// the full health as the product of the floats at +484 (the level's health) and +476 (a
// multiplier). The way there starts at the player object of the player list (where_hook.cpp:
// 0x82AB9C94, circular, node +4 the next, node +8 the object, node +12 its count block with the use
// count at +4): the player object's +12 points to its Skylander (sub_828210D8), whose component map
// (buckets at +156, their count at +160; a bucket is 8 bytes, its nodes chained at +4 back to the
// bucket, node +8 the type, +12 the entry) holds the health component under the type 0x118B3297,
// the entry's +4 (sub_822047F8 -> sub_828759B0). The player object's own +688 is something else:
// checked with the developer kit, player_health(0) said 466.7 of 466.7 where those fields of the
// player object gave 4 of 300.
//
// Nuzlocke knockouts (run_nuzlocke, thirdparty/skylanders-portal run_rules.h): the same health, per
// player. A player is found by the user (pad) its control component keeps (object +396, the user at
// +0x1C; extra_players_hook.cpp PlayerOfUser), so in co-op the right player's Skylander falls. A
// knockout is a health that was above zero on the same component and has stayed at zero (or
// below) for kKnockoutFrames frames, or for kKnockoutFramesGone and then the Skylander went away
// (the game can take a knocked-out Skylander off quickly): one frame of zero while a level loads
// or a Skylander is swapped doesn't count. On with the Nuzlocke and with SkyLocke (run_rules.h
// PermadeathOn). The game's own "this Skylander needs a break" text (portal_prompt_watch.cpp) still counts
// too, and asks PlayerOutOfHealth which player it was about.
//
// SkyLocke's challenge (run_rules.h DamagePercentNow, 2026-12-07): in a level started at a harder
// challenge, each player's Skylander takes more of every hit. The same health, per player: when it
// went down since the last frame (on the same component), the loss is made bigger by writing the
// health lower, before the knockout watch looks. Healing and a new Skylander are only followed. Every
// loss counts, from enemies and from the level (falling off, hazards) alike: the game's damage code
// (SpyroEnemyDamageRule, attribute_cheats_hook.cpp) isn't touched.

#include "hooks/extras.h"

#include <atomic>
#include <cstring>
#include <optional>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/memory/utils.h>

#include "portal_rex/portal_menu.h"
#include "portal_rex/run_rules.h"

REXCVAR_DEFINE_BOOL(cheat_no_health_loss, false, "Extras",
                    "Skylanders don't lose health (achievements don't unlock while it's on)");

namespace {

constexpr uint32_t kPlayers = 0x82AB9C94;
constexpr uint32_t kPlayerSkylander = 12;
constexpr uint32_t kComponentBuckets = 156;
constexpr uint32_t kComponentBucketCount = 160;
constexpr uint32_t kHealthComponentType = 0x118B3297;
constexpr uint32_t kHealth = 688;
constexpr uint32_t kLevelHealth = 484;
constexpr uint32_t kHealthFactor = 476;
constexpr uint32_t kPlayerControl = 396;
constexpr uint32_t kControlUser = 0x1C;
constexpr uint32_t kUsers = 4;
// About a third of a second at 60 frames a second, two thirds at 30.
constexpr int kKnockoutFrames = 20;
// At zero this long and then gone (another component or none): a knockout too.
constexpr int kKnockoutFramesGone = 3;

uint32_t Load32(uint8_t* base, uint32_t address) { return rex::memory::load_and_swap<uint32_t>(base + address); }
float LoadFloat(uint8_t* base, uint32_t address) {
  const uint32_t bits = Load32(base, address);
  float f;
  std::memcpy(&f, &bits, sizeof(f));
  return f;
}
void StoreFloat(uint8_t* base, uint32_t address, float f) {
  uint32_t bits;
  std::memcpy(&bits, &f, sizeof(bits));
  rex::memory::store_and_swap<uint32_t>(base + address, bits);
}
bool HeapPointer(uint32_t v) { return v >= 0x40000000 && v < 0x80000000; }

// The health component of a player object's Skylander (see the top), or 0.
uint32_t HealthComponent(uint8_t* base, uint32_t object) {
  const uint32_t skylander = Load32(base, object + kPlayerSkylander);
  if (!HeapPointer(skylander)) return 0;
  const uint32_t buckets = Load32(base, skylander + kComponentBuckets);
  const uint32_t count = Load32(base, skylander + kComponentBucketCount);
  if (!HeapPointer(buckets) || count == 0 || count > 4096) return 0;
  const uint32_t bucket = buckets + (kHealthComponentType % count) * 8;
  uint32_t node = Load32(base, bucket + 4);
  for (int i = 0; i < 64 && node != bucket && HeapPointer(node); ++i, node = Load32(base, node + 4)) {
    if (Load32(base, node + 8) != kHealthComponentType) continue;
    const uint32_t entry = Load32(base, node + 12);
    if (!HeapPointer(entry)) return 0;
    const uint32_t component = Load32(base, entry + 4);
    return HeapPointer(component) ? component : 0;
  }
  return 0;
}

void KeepHealthFull(uint8_t* base) {
  static bool logged = false;
  uint32_t node = Load32(base, kPlayers + 4);
  for (int i = 0; i < 4 && node != kPlayers && HeapPointer(node); ++i, node = Load32(base, node + 4)) {
    const uint32_t object = Load32(base, node + 8), counts = Load32(base, node + 12);
    if (!HeapPointer(object) || !HeapPointer(counts) || Load32(base, counts + 4) == 0) continue;
    const uint32_t health = HealthComponent(base, object);
    if (!health) continue;
    const float full = LoadFloat(base, health + kLevelHealth) * LoadFloat(base, health + kHealthFactor);
    const float now = LoadFloat(base, health + kHealth);
    // Only plausible values: a Skylander that isn't set up yet has zeros there, and for a frame
    // while a level loads the current value was far above the full one (4865.7 of 300.0).
    if (!(full > 0.0f && full < 100000.0f) || !(now >= 0.0f && now < full)) continue;
    StoreFloat(base, health + kHealth, full);
    if (!logged) {
      REXLOG_INFO("Extras: no health loss put a Skylander's health back to full ({:.1f} -> {:.1f})", now, full);
      logged = true;
    }
  }
}

// Each user's health as last seen (game thread only), and which users are out of health now (any
// thread: the portal prompt watch asks).
struct Watched {
  uint32_t component = 0;  // the health component the values below belong to
  bool alive = false;      // its health was above zero since it was first seen
  int zero_frames = 0;     // frames in a row at zero
  bool fired = false;      // this knockout was told to the portal menu
};
Watched g_watched[kUsers];
std::atomic<uint32_t> g_out_of_health{0};  // bit n: user n

// The player object user `user` plays, or 0.
uint32_t PlayerOfUser(uint8_t* base, uint32_t user) {
  uint32_t node = Load32(base, kPlayers + 4);
  for (int i = 0; i < 16 && node != kPlayers && HeapPointer(node); ++i, node = Load32(base, node + 4)) {
    const uint32_t object = Load32(base, node + 8), counts = Load32(base, node + 12);
    if (!HeapPointer(object) || !HeapPointer(counts) || Load32(base, counts + 4) == 0) continue;
    const uint32_t control = Load32(base, object + kPlayerControl);
    if (HeapPointer(control) && Load32(base, control + kControlUser) == user) return object;
  }
  return 0;
}

// Each user's health after the last frame's scaling (game thread only).
struct Scaled {
  uint32_t component = 0;
  float last = -1.0f;  // below zero: not seen yet
};
Scaled g_scaled[kUsers];

void ScaleDamage(uint8_t* base, uint32_t percent) {
  static bool logged = false;
  for (uint32_t user = 0; user < kUsers; ++user) {
    Scaled& s = g_scaled[user];
    const uint32_t object = PlayerOfUser(base, user);
    const uint32_t health = object ? HealthComponent(base, object) : 0;
    if (health != s.component) s = Scaled{health};
    if (!health) continue;
    const float full = LoadFloat(base, health + kLevelHealth) * LoadFloat(base, health + kHealthFactor);
    float now = LoadFloat(base, health + kHealth);
    // Only plausible values, as the knockout watch takes them.
    if (!(full > 0.0f && full < 100000.0f) || !(now > -full * 4.0f && now <= full * 1.01f)) {
      s.last = -1.0f;
      continue;
    }
    if (s.last > 0.0f && now < s.last && percent > 100) {
      const float lost = s.last - now;
      const float extra = lost * float(percent - 100) / 100.0f;
      now -= extra;
      StoreFloat(base, health + kHealth, now);
      if (!logged) {
        logged = true;
        REXLOG_INFO("SkyLocke: a hit took {:.1f} health, the challenge made it {:.1f} ({} %)", lost, lost + extra,
                    percent);
      }
    }
    s.last = now;
  }
}

void Knockout(uint32_t user, Watched& w, const char* how) {
  w.fired = true;
  REXLOG_INFO("Nuzlocke: player {}'s Skylander is out of health ({})", user + 1, how);
  skylanders::PlayerSkylanderTired(user);
}

void WatchKnockouts(uint8_t* base) {
  static bool announced = false;
  if (!announced) {
    announced = true;
    REXLOG_INFO("Nuzlocke: watching each player's health for knockouts");
  }
  uint32_t out = 0;
  for (uint32_t user = 0; user < kUsers; ++user) {
    Watched& w = g_watched[user];
    const uint32_t object = PlayerOfUser(base, user);
    const uint32_t health = object ? HealthComponent(base, object) : 0;
    if (health != w.component) {
      // Gone right after its health ran out: the game took the knocked-out Skylander away.
      if (w.alive && !w.fired && w.zero_frames >= kKnockoutFramesGone) Knockout(user, w, "taken off at zero");
      w = Watched{health};  // another Skylander (or none): seen afresh
    }
    if (!health) continue;
    const float full = LoadFloat(base, health + kLevelHealth) * LoadFloat(base, health + kHealthFactor);
    const float now = LoadFloat(base, health + kHealth);
    // Only plausible values (a Skylander not set up yet has zeros; a level loading, wild ones). A
    // knockout may leave the health below zero.
    if (!(full > 0.0f && full < 100000.0f) || !(now > -full * 4.0f && now <= full * 1.01f)) continue;
    if (now >= 0.5f) {
      w.alive = true;
      w.zero_frames = 0;
      w.fired = false;
      continue;
    }
    if (!w.alive) continue;  // never seen with health: not set up yet, not a knockout
    out |= 1u << user;
    if (w.zero_frames == 0) {
      REXLOG_INFO("Nuzlocke: player {}'s health reached {:.1f} of {:.1f}", user + 1, now, full);
    }
    if (++w.zero_frames < kKnockoutFrames || w.fired) continue;
    Knockout(user, w, "at zero");
  }
  g_out_of_health.store(out);
}

}  // namespace

namespace ssarecomp {

void ApplyExtras(uint8_t* base) {
  if (REXCVAR_GET(cheat_no_health_loss)) KeepHealthFull(base);
  if (!REXCVAR_GET(cheat_no_health_loss)) {
    const uint32_t percent = skylanders::run::DamagePercentNow();
    if (percent > 100) {
      ScaleDamage(base, percent);
    } else {
      for (Scaled& s : g_scaled) s = Scaled{};
    }
  }
  if (skylanders::run::PermadeathOn()) {
    WatchKnockouts(base);
  } else {
    g_out_of_health.store(0);
  }
}

std::optional<uint32_t> PlayerOutOfHealth() {
  const uint32_t out = g_out_of_health.load();
  for (uint32_t user = 0; user < kUsers; ++user) {
    if (out & (1u << user)) return user;
  }
  return std::nullopt;
}

}  // namespace ssarecomp
