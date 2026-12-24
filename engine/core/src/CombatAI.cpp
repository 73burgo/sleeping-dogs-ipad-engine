#include "sdie/CombatAI.hpp"

#include <algorithm>

namespace sdie::combat {
namespace {
// Original-feel timings (seconds).
constexpr float kTelegraphTime = 0.55f;
constexpr float kStrikeTime = 0.55f;
constexpr float kStrikeHitAt = 0.28f;
constexpr float kRecoverTime = 0.9f;
constexpr float kHitStunTime = 0.45f;
constexpr float kAttackCooldown = 1.6f;
constexpr float kApproachSpeed = 3.1f;
constexpr float kCircleSpeed = 1.15f;
} // namespace

float comboDamage(int comboIndex) {
    static constexpr float kDamage[] = {7.0f, 8.0f, 10.0f,
                                        12.0f, 15.0f, 13.0f};
    const int count = static_cast<int>(sizeof(kDamage) / sizeof(kDamage[0]));
    return kDamage[((comboIndex % count) + count) % count];
}

StepResult stepEnemy(Enemy& e, float dt, float distance, bool aggro,
                     bool attackSlotFree, float playerHitDamage,
                     bool countered) {
    StepResult result{};
    if (e.state == EnemyState::KnockedOut) {
        result.state = e.state;
        return result;
    }
    e.stateTime += dt;
    e.cooldown = std::max(0.0f, e.cooldown - dt);

    auto enter = [&e](EnemyState state) {
        e.state = state;
        e.stateTime = 0.0f;
        e.strikeLanded = false;
    };

    // Wei's hit interrupts everything except a strike already landing.
    if (playerHitDamage > 0.0f || countered) {
        e.health -= countered ? kCounterDamage : playerHitDamage;
        if (e.health <= 0.0f) {
            e.health = 0.0f;
            enter(EnemyState::KnockedOut);
            result.justKnockedOut = true;
            result.state = e.state;
            return result;
        }
        enter(EnemyState::HitStun);
        e.cooldown = std::max(e.cooldown, 0.8f);
    }

    switch (e.state) {
    case EnemyState::Idle:
        // Proximity alone never aggros: civilians must not attack
        // Wei for walking past. Only an explicit mission/story
        // aggro flag (or Wei hitting a designated enemy, handled
        // above via HitStun) starts a fight.
        if (aggro) {
            enter(EnemyState::Approach);
            result.advance = 1.0f;
            result.speed = kApproachSpeed;
        }
        break;
    case EnemyState::Approach:
        if (!aggro) { enter(EnemyState::Idle); break; }
        result.advance = 1.0f;
        result.speed = kApproachSpeed;
        if (distance <= kFightDistance + 0.25f) {
            enter(EnemyState::Circle);
        }
        break;
    case EnemyState::Circle:
        if (!aggro) { enter(EnemyState::Idle); break; }
        result.strafe = e.strafeDir;
        result.speed = kCircleSpeed;
        if (distance > kFightDistance + 0.9f) {
            enter(EnemyState::Approach);
        } else if (distance < kFightDistance - 0.45f) {
            result.advance = -0.6f; // keep fighting distance
        }
        if (e.cooldown <= 0.0f && attackSlotFree &&
            distance < kFightDistance + 0.7f && e.stateTime > 0.7f) {
            enter(EnemyState::Telegraph);
        }
        break;
    case EnemyState::Telegraph:
        result.counterWindow = true;
        if (e.stateTime >= kTelegraphTime) {
            enter(EnemyState::Strike);
        }
        break;
    case EnemyState::Strike:
        result.advance = 0.8f; // lunge into the strike
        result.speed = 2.2f;
        if (!e.strikeLanded && e.stateTime >= kStrikeHitAt) {
            e.strikeLanded = true;
            if (distance < 2.3f) {
                result.damageToPlayer = kEnemyStrikeDamage;
            }
        }
        if (e.stateTime >= kStrikeTime) {
            e.attackIndex += 1;
            e.cooldown = kAttackCooldown;
            e.strafeDir = -e.strafeDir;
            enter(EnemyState::Recover);
        }
        break;
    case EnemyState::Recover:
        result.strafe = e.strafeDir * 0.5f;
        result.speed = kCircleSpeed;
        if (e.stateTime >= kRecoverTime) {
            enter(distance > kFightDistance + 0.9f
                      ? EnemyState::Approach
                      : EnemyState::Circle);
        }
        break;
    case EnemyState::HitStun:
        result.advance = -0.7f; // knocked back a step
        result.speed = 1.8f;
        if (e.stateTime >= kHitStunTime) {
            // Hit without mission aggro: stagger, then stand
            // down (civilian), never start attacking Wei.
            enter(!aggro ? EnemyState::Idle
                  : distance > kFightDistance + 0.9f
                      ? EnemyState::Approach
                      : EnemyState::Circle);
        }
        break;
    case EnemyState::KnockedOut:
        break;
    }
    result.state = e.state;
    result.counterWindow =
        result.counterWindow || e.state == EnemyState::Telegraph;
    return result;
}

} // namespace sdie::combat

extern "C" void sdie_combat_step(const float* in, float dt, float distance,
                                 int aggro, int attackSlotFree,
                                 float playerHitDamage, int countered,
                                 float* out) {
    using namespace sdie::combat;
    Enemy enemy;
    enemy.health = in[0];
    enemy.state = static_cast<EnemyState>(static_cast<int>(in[1]));
    enemy.stateTime = in[2];
    enemy.cooldown = in[3];
    enemy.strafeDir = in[4] < 0.0f ? -1.0f : 1.0f;
    enemy.attackIndex = static_cast<int>(in[5]);
    enemy.strikeLanded = in[6] > 0.5f;
    const StepResult r = stepEnemy(enemy, dt, distance, aggro != 0,
                                   attackSlotFree != 0, playerHitDamage,
                                   countered != 0);
    out[0] = enemy.health;
    out[1] = static_cast<float>(static_cast<int>(enemy.state));
    out[2] = enemy.stateTime;
    out[3] = enemy.cooldown;
    out[4] = enemy.strafeDir;
    out[5] = static_cast<float>(enemy.attackIndex);
    out[6] = enemy.strikeLanded ? 1.0f : 0.0f;
    out[7] = r.advance;
    out[8] = r.strafe;
    out[9] = r.speed;
    out[10] = r.counterWindow ? 1.0f : 0.0f;
    out[11] = r.damageToPlayer;
    out[12] = r.justKnockedOut ? 1.0f : 0.0f;
}

extern "C" float sdie_combo_damage(int comboIndex) {
    return sdie::combat::comboDamage(comboIndex);
}
