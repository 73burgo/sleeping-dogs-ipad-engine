#pragma once

// Combat AI 2.1.0: enemy thug state machine mirroring the original
// Sleeping Dogs fight loop: approach -> circle/strafe -> telegraphed
// attack (counter window) -> strike -> recover, hit-stun on player
// hits, KO at zero health. Pure logic, no rendering; the Swift layer
// maps states to the real Havok clips (THG_* attacks, STR_Reac_*
// reactions, GRD_KO_* knockouts) and moves the bodies.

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
// during the telegraph.
StepResult stepEnemy(Enemy& enemy, float dt, float distance, bool aggro,
                     bool attackSlotFree, float playerHitDamage,
                     bool countered);

// Wei-side helpers (original values scaled to 100 HP).
float comboDamage(int comboIndex);   // jab..uppercut..side kick
constexpr float kCounterDamage = 22.0f;
constexpr float kEnemyStrikeDamage = 9.0f;
constexpr float kFightDistance = 1.7f;
// Retained for callers that decide mission aggro by range; the
// state machine itself never aggros on proximity alone.
constexpr float kAggroDistance = 11.0f;

} // namespace sdie::combat

extern "C" {
// Flat bridge for Swift: state in/out via arrays.
// in:  [health, state, stateTime, cooldown, strafeDir, attackIndex]
// out: [health, state, stateTime, cooldown, strafeDir, attackIndex,
//       advance, strafe, speed, counterWindow, damageToPlayer,
//       justKnockedOut]
void sdie_combat_step(const float* in, float dt, float distance,
                      int aggro, int attackSlotFree,
                      float playerHitDamage, int countered, float* out);
float sdie_combo_damage(int comboIndex);
}
