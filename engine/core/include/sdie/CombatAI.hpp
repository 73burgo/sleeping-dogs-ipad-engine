#pragma once

// Combat AI 2.1.0: enemy thug state machine mirroring the original
// Sleeping Dogs fight loop: approach -> circle/strafe -> telegraphed
// attack (counter window) -> strike -> recover, hit-stun on player
// hits, KO at zero health. Pure logic, no rendering; the Swift layer
// maps states to the real Havok clips (THG_* attacks, STR_Reac_*
// reactions, GRD_KO_* knockouts) and moves the bodies.
//
// Full-repair pass (Teil B): inputs are sanitised (a NaN/hitch dt
// must never skip a telegraph or poison the state), losing aggro
// stands the enemy down from ANY state (a mission ending mid-
// telegraph must not still land the strike), a leash ends chases
// Wei has clearly escaped, and a counter flag on a non-aggro
// civilian is ignored (civilians never fight back, see below).
// Shooting foundation at the bottom: caller-supplied weapon
// parameters only - no original weapon data is decoded yet, so
// nothing here invents gun stats or shows a fake gun in the HUD.

namespace sdie::combat {

enum class EnemyState {
    Idle,      // not aggro yet
    Approach,  // walk/run toward Wei
    Circle,    // strafe at fighting distance, waiting for a slot
    Telegraph, // wind-up; Wei can counter now (original red flash)
    Strike,    // attack clip playing, hit lands mid-clip
    Recover,   // vulnerable after attacking
    HitStun,   // reacting to Wei's hit
    KnockedOut // GRD_KO pose, fight over for this enemy
};

struct Enemy {
    float health = 100.0f;
    EnemyState state = EnemyState::Idle;
    float stateTime = 0.0f;   // seconds in current state
    float cooldown = 0.0f;    // seconds until next attack allowed
    float strafeDir = 1.0f;   // +1 / -1 circling direction
    int attackIndex = 0;      // cycles jab -> lunge -> kick
    bool strikeLanded = false;
};

struct StepResult {
    EnemyState state;
    // Desired movement: +1 toward Wei, -1 away, 0 hold; strafe is
    // tangential speed factor (sign = direction).
    float advance = 0.0f;
    float strafe = 0.0f;
    float speed = 0.0f;        // m/s for advance/strafe movement
    bool counterWindow = false; // telegraph: block/counter now
    float damageToPlayer = 0.0f; // >0 on the frame the strike lands
    bool justKnockedOut = false;
};

// Advance one enemy. `distance` is metres to Wei, `aggro` starts the
// fight, `attackSlotFree` limits how many enemies strike at once
// (original game: roughly one attacker at a time), `playerHitDamage`
// >0 applies Wei's hit this frame, `countered` means Wei countered
// during the telegraph (caller-validated; ignored for a non-aggro
// civilian in Idle). dt is clamped to 0.1 s so a frame hitch can
// never skip the telegraph/strike timing wholesale.
StepResult stepEnemy(Enemy& enemy, float dt, float distance, bool aggro,
                     bool attackSlotFree, float playerHitDamage,
                     bool countered);

// Hostility gate (translator rule): an NPC may only become
// hostile when original mission/story data designates it as a
// hostile AND gives a reason. Ambient civilians are never
// designated, so they can never attack -- not on proximity,
// not when Wei hits them, not randomly. No mission spawn data
// is decoded/integrated yet, so in the runtime every NPC is
// non-designated and combat stays honestly unreachable (OPEN)
// instead of inventing encounters.
enum class AggroReason {
    None = 0,           // no reason: never hostile
    MissionScript = 1,  // original mission script starts a fight
    MissionObjective = 2, // original objective requires the fight
};
struct Hostility {
    bool designatedHostile = false; // set only by mission data
    AggroReason reason = AggroReason::None;
};
bool mayAggro(const Hostility& hostility);
// stepEnemy with the gate applied: aggro = mayAggro(hostility).
StepResult stepEnemy(Enemy& enemy, float dt, float distance,
                     const Hostility& hostility, bool attackSlotFree,
                     float playerHitDamage, bool countered);

// Wei-side helpers (original values scaled to 100 HP).
float comboDamage(int comboIndex);   // jab..uppercut..side kick
constexpr float kCounterDamage = 22.0f;
constexpr float kEnemyStrikeDamage = 9.0f;
constexpr float kFightDistance = 1.7f;
// Retained for callers that decide mission aggro by range; the
// state machine itself never aggros on proximity alone.
constexpr float kAggroDistance = 11.0f;
// Beyond this an aggro enemy stands down instead of chasing Wei
// across the whole city (he escaped / drove off). Mission
// triggers must spawn fighters inside this radius.
constexpr float kLeashDistance = 45.0f;

// ------------------------------------------------------------------
// Shooting foundation (Teil B). The original game has guns in
// story missions (Wei and thugs), but no weapon property set has
// been decoded from the user's archives yet (the Vehicles-*
// handling table was; a Weapons-* equivalent is the honest next
// data step). Until then every parameter is caller-supplied and
// the defaults are deliberately unusable (zero damage/magazine),
// so no fake gun can appear by accident. The state machine covers
// what any decoded weapon will need: fire interval, magazine,
// reserve ammo, reload timing, range and angular spread against
// a target disc. Deterministic: the caller passes random01 in
// [0,1) so host tests and replays agree. A fired shot should be
// fed to the crowd as a Gunshot threat (Crowd default radius
// 32 m, kGunshotThreatRadius below) and to GameAudio's real
// gunshot events once a mission actually arms someone.

struct WeaponParams {
    float damage = 0.0f;       // per hit, caller-supplied
    float range = 0.0f;        // metres, hard cutoff
    float fireInterval = 0.0f; // seconds between shots
    int magazineSize = 0;      // rounds per magazine
    float reloadTime = 0.0f;   // seconds, cannot fire meanwhile
    float spreadRad = 0.0f;    // max angular deviation
    bool automatic = false;    // hold trigger vs per-press
};

struct WeaponState {
    int ammoInMagazine = 0;
    int reserveAmmo = 0;
    float cooldown = 0.0f;       // seconds until next shot
    float reloadRemaining = 0.0f;
    bool triggerWasHeld = false; // semi-auto edge detection
};

struct ShotResult {
    bool fired = false;       // a round left the barrel this step
    bool hit = false;         // ...and struck the target disc
    float damage = 0.0f;      // damage to apply when hit
    bool reloadStarted = false;
    bool reloadFinished = false;
    bool emptyClick = false;  // trigger pulled on an empty gun
};

// Advance one weapon. `triggerHeld`/`reloadPressed` are inputs;
// `targetDistance`/`targetAngleRad` describe the current aim
// target (angle between aim direction and target centre) and
// `targetRadius` its disc radius in metres. Pass a negative
// distance for "no target" (shot still fires and panics crowds).
ShotResult stepWeapon(WeaponState& weapon, const WeaponParams& params,
                      float dt, bool triggerHeld, bool reloadPressed,
                      float targetDistance, float targetAngleRad,
                      float targetRadius, float random01);

constexpr float kGunshotThreatRadius = 32.0f; // = Crowd default

} // namespace sdie::combat

extern "C" {
// Flat bridge for Swift: state in/out via arrays.
// in:  [health, state, stateTime, cooldown, strafeDir,
//       attackIndex, strikeLanded]
// out: [health, state, stateTime, cooldown, strafeDir,
//       attackIndex, strikeLanded, advance, strafe, speed,
//       counterWindow, damageToPlayer, justKnockedOut]
void sdie_combat_step(const float* in, float dt, float distance,
                      int aggro, int attackSlotFree,
                      float playerHitDamage, int countered, float* out);
float sdie_combo_damage(int comboIndex);
// Hostility gate for Swift: 1 only for a mission-designated
// hostile with a reason (see Hostility above).
int sdie_combat_may_aggro(int designatedHostile, int reason);
// Weapon bridge: state in/out [ammoInMagazine, reserveAmmo,
// cooldown, reloadRemaining, triggerWasHeld]; params
// [damage, range, fireInterval, magazineSize, reloadTime,
//  spreadRad, automatic]; out [fired, hit, damage,
//  reloadStarted, reloadFinished, emptyClick].
void sdie_weapon_step(float* state, const float* params, float dt,
                      int triggerHeld, int reloadPressed,
                      float targetDistance, float targetAngleRad,
                      float targetRadius, float random01, float* out);
}
