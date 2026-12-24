#include "sdie/CombatAI.hpp"

#include <algorithm>
#include <cmath>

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
// A second hit landing inside this window is the same swing
// reported twice, not a new combo step (clips run ~0.75 s).
constexpr float kHitStunIFrame = 0.05f;

float finiteOr(float value, float fallback) {
    return std::isfinite(value) ? value : fallback;
}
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
    // Sanitise: a NaN dt/distance/health (frame hitch, bad bridge
    // array) must never poison the state or skip a telegraph.
    dt = std::clamp(finiteOr(dt, 0.0f), 0.0f, 0.1f);
    distance = std::max(0.0f, finiteOr(distance, kLeashDistance + 1.0f));
    playerHitDamage =
        std::clamp(finiteOr(playerHitDamage, 0.0f), 0.0f, 1000.0f);
    e.health = finiteOr(e.health, 100.0f);
    e.stateTime = std::max(0.0f, finiteOr(e.stateTime, 0.0f));
    e.cooldown = std::max(0.0f, finiteOr(e.cooldown, 0.0f));
    if (static_cast<int>(e.state) < 0 ||
        static_cast<int>(e.state) >
            static_cast<int>(EnemyState::KnockedOut)) {
        e.state = EnemyState::Idle;
        e.stateTime = 0.0f;
    }
    if (e.state == EnemyState::KnockedOut || e.health <= 0.0f) {
        e.health = 0.0f;
        e.state = EnemyState::KnockedOut;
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

    const bool escaped = distance > kLeashDistance;

    // A counter flag on a peaceful civilian is a caller bug, not
    // a fight: ignore it (Wei actually hitting him still staggers
    // him via playerHitDamage, then he stands down, never aggro).
    if (countered && !aggro && e.state == EnemyState::Idle &&
        playerHitDamage <= 0.0f) {
        countered = false;
    }

    // Wei's hit interrupts everything, including a strike that
    // has not landed yet (that is the reward for hitting first);
    // a strike that already landed still dealt its damage.
    const bool duplicateHit =
        e.state == EnemyState::HitStun && !countered &&
        e.stateTime < kHitStunIFrame;
    if ((playerHitDamage > 0.0f || countered) && !duplicateHit) {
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

    // Losing aggro stands the enemy down from any state: a
    // mission ending (or Wei escaping past the leash) mid-
    // telegraph/strike must not still land the attack. Wei's hit
    // above still staggers him first; HitStun then stands down.
    if ((!aggro || escaped) && e.state != EnemyState::Idle &&
        e.state != EnemyState::HitStun) {
        enter(EnemyState::Idle);
        result.state = e.state;
        return result;
    }

    switch (e.state) {
    case EnemyState::Idle:
        // Proximity alone never aggros: civilians must not attack
        // Wei for walking past. Only an explicit mission/story
        // aggro flag (or Wei hitting a designated enemy, handled
        // above via HitStun) starts a fight. An aggro flag from
        // beyond the leash does not start a cross-city chase.
        if (aggro && !escaped) {
            enter(EnemyState::Approach);
            result.advance = 1.0f;
            result.speed = kApproachSpeed;
        }
        break;
    case EnemyState::Approach:
        result.advance = 1.0f;
        result.speed = kApproachSpeed;
        if (distance <= kFightDistance + 0.25f) {
            enter(EnemyState::Circle);
        }
        break;
    case EnemyState::Circle:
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
            // Hit without mission aggro (or Wei escaped): stagger,
            // then stand down (civilian), never start attacking.
            enter((!aggro || escaped) ? EnemyState::Idle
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

bool mayAggro(const Hostility& hostility) {
    // Both halves are required: mission designation AND a
    // reason. A civilian (never designated) cannot become
    // hostile through any caller mistake.
    return hostility.designatedHostile &&
           hostility.reason != AggroReason::None;
}

StepResult stepEnemy(Enemy& enemy, float dt, float distance,
                     const Hostility& hostility, bool attackSlotFree,
                     float playerHitDamage, bool countered) {
    return stepEnemy(enemy, dt, distance, mayAggro(hostility),
                     attackSlotFree, playerHitDamage, countered);
}

ShotResult stepWeapon(WeaponState& w, const WeaponParams& p, float dt,
                      bool triggerHeld, bool reloadPressed,
                      float targetDistance, float targetAngleRad,
                      float targetRadius, float random01) {
    ShotResult result{};
    dt = std::clamp(finiteOr(dt, 0.0f), 0.0f, 0.1f);
    // Undecoded weapon (zero params): completely inert, no fake gun.
    if (p.magazineSize <= 0 || p.damage <= 0.0f || p.range <= 0.0f ||
        p.fireInterval <= 0.0f) {
        w.triggerWasHeld = triggerHeld;
        return result;
    }
    w.ammoInMagazine =
        std::clamp(w.ammoInMagazine, 0, p.magazineSize);
    w.reserveAmmo = std::max(0, w.reserveAmmo);
    w.cooldown = std::max(0.0f, finiteOr(w.cooldown, 0.0f) - dt);

    if (w.reloadRemaining > 0.0f) {
        w.reloadRemaining -= dt;
        if (w.reloadRemaining <= 0.0f) {
            w.reloadRemaining = 0.0f;
            const int moved =
                std::min(p.magazineSize - w.ammoInMagazine,
                         w.reserveAmmo);
            w.ammoInMagazine += moved;
            w.reserveAmmo -= moved;
            result.reloadFinished = true;
        }
        w.triggerWasHeld = triggerHeld;
        return result; // cannot fire mid-reload
    }

    const bool wantsReload =
        reloadPressed && w.ammoInMagazine < p.magazineSize &&
        w.reserveAmmo > 0;
    const bool triggerEdge = triggerHeld && !w.triggerWasHeld;
    const bool wantsFire = p.automatic ? triggerHeld : triggerEdge;
    w.triggerWasHeld = triggerHeld;

    if (wantsReload ||
        (wantsFire && w.ammoInMagazine == 0 && w.reserveAmmo > 0)) {
        w.reloadRemaining = std::max(0.0f, finiteOr(p.reloadTime, 0.0f));
        result.reloadStarted = true;
        if (w.reloadRemaining <= 0.0f) { // instant-reload params
            const int moved =
                std::min(p.magazineSize - w.ammoInMagazine,
                         w.reserveAmmo);
            w.ammoInMagazine += moved;
            w.reserveAmmo -= moved;
            result.reloadFinished = true;
        }
        return result;
    }
    if (!wantsFire || w.cooldown > 0.0f) {
        return result;
    }
    if (w.ammoInMagazine == 0) {
        result.emptyClick = true;
        w.cooldown = p.fireInterval; // no click-spam every frame
        return result;
    }
    w.ammoInMagazine -= 1;
    w.cooldown = p.fireInterval;
    result.fired = true;
    // Hit test: aim angle plus deterministic spread deviation
    // against the target disc's angular radius.
    if (std::isfinite(targetDistance) && targetDistance > 0.0f &&
        targetDistance <= p.range && std::isfinite(targetAngleRad)) {
        const float spread = std::max(0.0f, finiteOr(p.spreadRad, 0.0f));
        const float deviation =
            spread * (2.0f * std::clamp(finiteOr(random01, 0.5f),
                                         0.0f, 1.0f) -
                      1.0f);
        const float discAngle = std::atan2(
            std::max(0.0f, finiteOr(targetRadius, 0.0f)),
            targetDistance);
        result.hit =
            std::abs(targetAngleRad + deviation) <= discAngle;
        result.damage = result.hit ? p.damage : 0.0f;
    }
    return result;
}

} // namespace sdie::combat

extern "C" void sdie_combat_step(const float* in, float dt, float distance,
                                 int aggro, int attackSlotFree,
                                 float playerHitDamage, int countered,
                                 float* out) {
    if (in == nullptr || out == nullptr) {
        return;
    }
    using namespace sdie::combat;
    Enemy enemy;
    enemy.health = in[0];
    enemy.state = static_cast<EnemyState>(static_cast<int>(in[1]));
    enemy.stateTime = in[2];
    enemy.cooldown = in[3];
    enemy.strafeDir = in[4] < 0.0f ? -1.0f : 1.0f;
    enemy.attackIndex =
        std::isfinite(in[5]) ? std::max(0, static_cast<int>(in[5])) : 0;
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

extern "C" int sdie_combat_may_aggro(int designatedHostile,
                                     int reason) {
    sdie::combat::Hostility hostility;
    hostility.designatedHostile = designatedHostile != 0;
    hostility.reason =
        reason == 1 ? sdie::combat::AggroReason::MissionScript
        : reason == 2 ? sdie::combat::AggroReason::MissionObjective
                      : sdie::combat::AggroReason::None;
    return sdie::combat::mayAggro(hostility) ? 1 : 0;
}

extern "C" void sdie_weapon_step(float* state, const float* params,
                                 float dt, int triggerHeld,
                                 int reloadPressed,
                                 float targetDistance,
                                 float targetAngleRad,
                                 float targetRadius, float random01,
                                 float* out) {
    if (state == nullptr || params == nullptr || out == nullptr) {
        return;
    }
    using namespace sdie::combat;
    WeaponState weapon;
    weapon.ammoInMagazine = static_cast<int>(state[0]);
    weapon.reserveAmmo = static_cast<int>(state[1]);
    weapon.cooldown = state[2];
    weapon.reloadRemaining = state[3];
    weapon.triggerWasHeld = state[4] > 0.5f;
    WeaponParams p;
    p.damage = params[0];
    p.range = params[1];
    p.fireInterval = params[2];
    p.magazineSize = static_cast<int>(params[3]);
    p.reloadTime = params[4];
    p.spreadRad = params[5];
    p.automatic = params[6] > 0.5f;
    const ShotResult r = stepWeapon(
        weapon, p, dt, triggerHeld != 0, reloadPressed != 0,
        targetDistance, targetAngleRad, targetRadius, random01);
    state[0] = static_cast<float>(weapon.ammoInMagazine);
    state[1] = static_cast<float>(weapon.reserveAmmo);
    state[2] = weapon.cooldown;
    state[3] = weapon.reloadRemaining;
    state[4] = weapon.triggerWasHeld ? 1.0f : 0.0f;
    out[0] = r.fired ? 1.0f : 0.0f;
    out[1] = r.hit ? 1.0f : 0.0f;
    out[2] = r.damage;
    out[3] = r.reloadStarted ? 1.0f : 0.0f;
    out[4] = r.reloadFinished ? 1.0f : 0.0f;
    out[5] = r.emptyClick ? 1.0f : 0.0f;
}
