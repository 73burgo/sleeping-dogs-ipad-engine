#pragma once

// Crowd 2.4.0: dense ambient pedestrians for the native engine,
// modelled on the original TrueCrowd concept (density target,
// spawn/despawn ring around Wei, sidewalk flow, panic reactions)
// but implemented clean-room as pure logic: the Swift/Metal layer
// only renders the bodies this module simulates.
//
// NPC appearance comes from a catalog of real character sets
// verified offline against the user's Characters.big (24.12.2026,
// 3,969/3,969 entries decoded): 119 AM_/AF_/AS_ SKIN_BODY_A_MT00
// bodies exist (AM_048 ships as SKIN_BOBY, original typo); heads
// are a separate pool (same-number SKIN_HEAD where present, else
// AM_H_*/AF_H_* pool heads). Only names + entry indices are stored
// here, no assets. The renderer resolves body/head meshes from the
// user's own archive by entry index / name prefix, exactly like
// the existing 4-NPC path, and skins them with the real PED clips
// named below (Animation.big, verified in the 1.9/2.0 milestones).
//
// World model: the caller registers walk segments (sidewalks,
// road edges, market lanes) as ground-plane polylines reduced to
// straight segments with a width. Pedestrians spawn on segments
// inside an annulus around the player (never in view distance
// pop-in range), walk along them keeping a right-hand lateral
// offset, choose a continuation segment at junctions (preferring
// to go straight), pause occasionally, sidestep each other and
// the player, and flee from combat / fast vehicles / gunshots
// before rejoining the nearest segment. Full-repair pass
// (Teil B): all inputs sanitised against NaN, spawn position/
// heading already include the lateral flow offset (no sideways
// pop on the first step), walk speed derives from a per-ped
// base speed (segment kind no longer compounds/averages it),
// combat outer-ring panic is decided once per cooldown instead
// of re-rolled every frame (which made everyone flee), vehicle
// panic jumps perpendicular out of the car's path instead of
// fleeing along it, fleeing peds keep their own ground height
// instead of lerping to Wei's, density counts only the segment
// length actually inside the spawn ring, and separation
// steering is budgeted nearest-first. Segments far outside the
// despawn radius lose their pedestrians; the population is topped
// up to the density target every step, hard-capped for the iPad
// frame budget (full steering near, cheap steering far).

#include <cstddef>
#include <cstdint>
#include <vector>

namespace sdie::crowd {

struct Vec2 {
    float x = 0.0F;
    float y = 0.0F; // game space ground plane (x/y, z up)
};

enum class SegmentKind {
    Sidewalk,  // normal pavement flow
    RoadEdge,  // kerb / street edge, sparser
    Market,    // pedestrian market lane, densest, slower
    Crossing,  // zebra crossing, sparse and quick
};

struct Segment {
    Vec2 a;
    Vec2 b;
    float z = 0.0F;          // ground height at the segment
    float width = 2.4F;      // walkable width in metres
    SegmentKind kind = SegmentKind::Sidewalk;
};

enum class PedState {
    Walk,
    Idle,   // paused (phone / looking around), idle clip
    Flee,   // panic run away from a threat
    Rejoin, // walking back to the nearest segment after fleeing
};

enum class ThreatKind {
    Combat,  // Wei fighting nearby: close peds flee, mid ring watches/flees
    Vehicle, // fast car approaching: peds in its path jump aside/flee
    Gunshot, // large panic radius
    Bump,    // Wei sprinted into this ped: stagger aside, brief flee
};

struct Threat {
    ThreatKind kind = ThreatKind::Combat;
    Vec2 pos;
    Vec2 velocity; // vehicle velocity for ThreatKind::Vehicle
    float radius = 0.0F; // 0 = default radius for the kind
};

// One real NPC appearance set from Characters.big.
struct NpcSet {
    const char* bodyName;  // e.g. "AM_020_SKIN_BODY_A_MT00"
    int bodyEntry;         // Characters.big entry of the body perm
    const char* headName;  // e.g. "AM_020_SKIN_HEAD_A_MT00"
    int headEntry;         // Characters.big entry of the head perm
    bool female;
};

// Verified catalog (see header note). AS_026 (sexygirl body that
// was paired with a male head in 2.3) is deliberately excluded.
const NpcSet* npcSets(std::size_t& count);

// Real PED clip names (Animation.big) per state; index by
// Ped::clipVariant for walk/idle variety.
const char* walkClip(int variant);
const char* idleClip(int variant);
inline constexpr const char* kFleeClip = "LOC_Run_CYC";

struct Config {
    int maxPeds = 48;          // hard population cap (iPad budget)
    float spawnRadius = 55.0F; // spawn annulus outer edge
    float minSpawnDistance = 16.0F; // no pop-in closer than this
    float despawnRadius = 78.0F;
    // TrueCrowd density (2.5.0) is applied live via configure():
    // Swift raises these near the Night Market (13 / 3.8) so the
    // market lanes pack shoulder-to-shoulder while side streets
    // stay sparse. Defaults stay the 2.4.0 baseline.
    float densityPer100m = 9.0F; // target peds per 100 m of segment
    float marketDensityBoost = 2.2F;
    int maxSpawnPerStep = 6;   // amortise spawning over frames
    int fullSteerBudget = 40;  // peds with separation steering/step
    std::uint32_t seed = 0x5D1E2401U;
};

struct Ped {
    bool active = false;
    Vec2 pos;
    float z = 0.0F;
    float heading = 0.0F; // radians, atan2(dx, dy) like RoadNetwork
    float speed = 0.0F;   // current ground speed m/s
    PedState state = PedState::Walk;
    int setIndex = 0;     // into npcSets()
    int clipVariant = 0;  // walk/idle clip variety
    float phase = 0.0F;   // animation phase offset seconds
    int segment = -1;     // current segment index or -1
    float along = 0.0F;   // metres along segment from a
    int direction = 1;    // +1 a->b, -1 b->a
    float lateral = 0.0F; // lateral offset from segment centreline
    float walkSpeed = 1.35F;  // current, kind-scaled
    float baseWalkSpeed = 1.35F; // per-ped pace before kind factor
    float stateTime = 0.0F;
    float threatCooldown = 0.0F; // panic re-decision timer
    Vec2 fleeDir;
};

struct StepStats {
    int active = 0;
    int spawned = 0;
    int despawned = 0;
    int fleeing = 0;
    int target = 0;
};

class Crowd {
  public:
    explicit Crowd(Config config = {});

    void clearSegments();
    // Segment streaming (2.5.0): drop the walk segments but keep
    // the population. Walk/idle peds switch to Rejoin and pick up
    // the replacement segments the caller adds next, so moving
    // the segment window with Wei never pops the crowd out.
    void beginSegmentReplace();
    // Live density tuning (2.5.0): market proximity and the
    // initial seed fill (small minSpawnDistance while the first
    // crowd forms, then back to the no-pop-in distance).
    void configure(float densityPer100m, float marketDensityBoost,
                   float minSpawnDistance);
    // Returns segment index or -1 for a degenerate segment.
    int addSegment(const Segment& segment);
    std::size_t segmentCount() const { return segments_.size(); }

    // Advance the simulation. `playerVelocity` drives sidestep
    // avoidance and spawn bias ahead of Wei; threats may be null.
    StepStats step(float dt, Vec2 playerPos, float playerZ,
                   Vec2 playerVelocity, const Threat* threats,
                   std::size_t threatCount);

    const std::vector<Ped>& peds() const { return peds_; }
    int activeCount() const;
    const Config& config() const { return config_; }

  private:
    float rand01();
    int pickSet();
    bool spawnOne(Vec2 playerPos);
    void despawnFar(Vec2 playerPos, StepStats& stats);
    int targetPopulation(Vec2 playerPos) const;
    int nextSegment(int current, Vec2 at, Vec2 headingDir);
    void enterFlee(Ped& ped, Vec2 awayFrom, float seconds);
    void enterFleeDir(Ped& ped, Vec2 direction, float seconds);

    Config config_;
    std::vector<Segment> segments_;
    std::vector<float> segmentLength_;
    std::vector<Ped> peds_;
    std::uint32_t rngState_;
    int setCursor_ = 0;
    float spawnCooldown_ = 0.0F;
};

} // namespace sdie::crowd

extern "C" {
// Stateful bridge for Swift (same style as RoadNetwork/Localization).
// Reset with a seed and population cap, register walk segments
// (sidewalk/road-edge/market/crossing polylines from the streamed
// city), then step per frame and read back flat ped records.
// kind: 0 sidewalk, 1 road edge, 2 market, 3 crossing.
void sdie_crowd_reset(unsigned int seed, int maxPeds);
void sdie_crowd_configure(float densityPer100m,
                          float marketDensityBoost,
                          float minSpawnDistance);
// Clear segments, keep peds (they rejoin the new segments).
void sdie_crowd_begin_segments();
int sdie_crowd_add_segment(float ax, float ay, float bx, float by,
                           float z, float width, int kind);
// threats: threatCount x [kind, x, y, vx, vy, radius]
// kind: 0 combat, 1 vehicle, 2 gunshot, 3 bump. Returns active peds.
int sdie_crowd_step(float dt, float playerX, float playerY,
                    float playerZ, float playerVx, float playerVy,
                    const float* threats, int threatCount);
// out: [x, y, z, heading, speed, state, setIndex, clipVariant, phase]
// state: 0 walk, 1 idle, 2 flee, 3 rejoin. Returns 1 or 0.
int sdie_crowd_get(int index, float* out);
int sdie_crowd_set_count();
// Characters.big entry indices of a catalog set; -1 on bad index.
int sdie_crowd_set_body_entry(int setIndex);
int sdie_crowd_set_head_entry(int setIndex);
int sdie_crowd_set_female(int setIndex);
}
