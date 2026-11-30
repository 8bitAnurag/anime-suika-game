#pragma once

#include "config.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct Orb {
    Vec2 pos{};
    Vec2 vel{};
    Character tier{Character::Gojo};
    bool alive{true};
    float age{0.0f};
    float angle{0.0f};  // radians (clockwise on screen)
    float angVel{0.0f}; // radians per second
};

inline void stepOrb(Orb& orb, float gravity, float dt) {
    orb.vel.y += gravity * dt;
    orb.pos.x += orb.vel.x * dt;
    orb.pos.y += orb.vel.y * dt;
    orb.angle += orb.angVel * dt;

    // Gentle angular damping so resting orbs settle smoothly
    orb.angVel *= std::max(0.0f, 1.0f - 0.9f * dt);
    orb.age += dt;
}

inline void clampToBox(Orb& orb, float leftX, float rightX, float floorY, float bounciness) {
    const float radius = getSpec(orb.tier).radius;
    constexpr float kWallGrip = 0.35f;

    if (orb.pos.y + radius > floorY) {
        orb.pos.y = floorY - radius;
        if (orb.vel.y > 0.0f) {
            orb.vel.y = -orb.vel.y * bounciness;
        }
        // Floor rolling friction: moving right (+vel.x) spins clockwise (+angVel)
        const float slip = orb.vel.x - orb.angVel * radius;
        orb.vel.x -= (kWallGrip / 3.0f) * slip;
        orb.angVel += (2.0f * kWallGrip / (3.0f * radius)) * slip;
        orb.vel.x *= 0.992f;
    }
    if (orb.pos.x - radius < leftX) {
        orb.pos.x = leftX + radius;
        if (orb.vel.x < 0.0f) {
            orb.vel.x = -orb.vel.x * bounciness;
        }
        // Left wall friction: falling down (+vel.y) spins clockwise (+angVel)
        const float slip = orb.vel.y - orb.angVel * radius;
        orb.vel.y -= (kWallGrip / 3.0f) * slip;
        orb.angVel += (2.0f * kWallGrip / (3.0f * radius)) * slip;
    }
    if (orb.pos.x + radius > rightX) {
        orb.pos.x = rightX - radius;
        if (orb.vel.x > 0.0f) {
            orb.vel.x = -orb.vel.x * bounciness;
        }
        // Right wall friction: falling down (+vel.y) spins counter-clockwise (-angVel)
        const float slip = orb.vel.y + orb.angVel * radius;
        orb.vel.y -= (kWallGrip / 3.0f) * slip;
        orb.angVel -= (2.0f * kWallGrip / (3.0f * radius)) * slip;
    }
}

inline void resolveOrbCollision(Orb& a, Orb& b, float bounciness) {
    const float dx = b.pos.x - a.pos.x;
    const float dy = b.pos.y - a.pos.y;
    const float rA = getSpec(a.tier).radius;
    const float rB = getSpec(b.tier).radius;
    const float minDist = rA + rB;
    const float distSq = dx * dx + dy * dy;

    if (distSq >= minDist * minDist) {
        return;
    }

    const float dist = std::sqrt(distSq);
    float nx = 1.0f;
    float ny = 0.0f;
    if (dist >= 0.0001f) {
        nx = dx / dist;
        ny = dy / dist;
    }

    // Mass proportional to area (radius^2) so larger tiers feel heavier
    const float invMassA = 1.0f / (rA * rA);
    const float invMassB = 1.0f / (rB * rB);
    const float invMassSum = invMassA + invMassB;

    const float overlap = minDist - dist;
    const float corr = overlap / invMassSum;
    a.pos.x -= nx * corr * invMassA;
    a.pos.y -= ny * corr * invMassA;
    b.pos.x += nx * corr * invMassB;
    b.pos.y += ny * corr * invMassB;

    const float rvx = b.vel.x - a.vel.x;
    const float rvy = b.vel.y - a.vel.y;
    const float velAlongNormal = rvx * nx + rvy * ny;

    float normalImpulse = 0.0f;
    if (velAlongNormal < 0.0f) {
        normalImpulse = -(1.0f + bounciness) * velAlongNormal / invMassSum;
        a.vel.x -= normalImpulse * invMassA * nx;
        a.vel.y -= normalImpulse * invMassA * ny;
        b.vel.x += normalImpulse * invMassB * nx;
        b.vel.y += normalImpulse * invMassB * ny;
    }

    // Tangential contact friction & rotational spin (solid 2D disks: I = 0.5 * m * r^2)
    const float tx = -ny;
    const float ty = nx;
    const float slipVel = (rvx * tx + rvy * ty) - (b.angVel * rB + a.angVel * rA);

    constexpr float kFriction = 0.45f;
    const float kTangent = 3.0f * invMassSum;
    const float maxFriction = kFriction * std::max(normalImpulse, overlap * 35.0f / invMassSum);
    const float jt = std::clamp(-slipVel / kTangent, -maxFriction, maxFriction);

    a.vel.x -= jt * invMassA * tx;
    a.vel.y -= jt * invMassA * ty;
    b.vel.x += jt * invMassB * tx;
    b.vel.y += jt * invMassB * ty;

    a.angVel -= (2.0f * jt * invMassA) / rA;
    b.angVel -= (2.0f * jt * invMassB) / rB;
}

inline void stepPhysics(std::vector<Orb>& orbs, float gravity, float dt,
                        float leftX, float rightX, float floorY,
                        float bounciness, int subSteps = 6) {

    const float clampedDt = std::min(dt, 0.05f);
    const float subDt = clampedDt / static_cast<float>(subSteps);

    for (int step = 0; step < subSteps; ++step) {
        for (Orb& orb : orbs) {
            stepOrb(orb, gravity, subDt);
        }

        for (std::size_t i = 0; i < orbs.size(); ++i) {
            for (std::size_t j = i + 1; j < orbs.size(); ++j) {
                resolveOrbCollision(orbs[i], orbs[j], bounciness);
            }
        }

        for (Orb& orb : orbs) {
            clampToBox(orb, leftX, rightX, floorY, bounciness);
        }
    }
}

inline bool areTouching(const Orb& a, const Orb& b) {
    const float dx = b.pos.x - a.pos.x;
    const float dy = b.pos.y - a.pos.y;
    const float touchDist = getSpec(a.tier).radius + getSpec(b.tier).radius + 1.0f;
    return (dx * dx + dy * dy) <= (touchDist * touchDist);
}

inline int mergeOrbs(std::vector<Orb>& orbs) {
    int pointsEarned = 0;
    std::vector<Orb> spawned;

    for (std::size_t i = 0; i < orbs.size(); ++i) {
        if (!orbs[i].alive) continue;
        for (std::size_t j = i + 1; j < orbs.size(); ++j) {
            if (!orbs[j].alive) continue;

            if (canMerge(orbs[i].tier, orbs[j].tier) && areTouching(orbs[i], orbs[j])) {
                const Character newTier = nextTier(orbs[i].tier);
                const Vec2 midPos{
                    (orbs[i].pos.x + orbs[j].pos.x) * 0.5f,
                    (orbs[i].pos.y + orbs[j].pos.y) * 0.5f
                };
                const float avgAngVel = (orbs[i].angVel + orbs[j].angVel) * 0.35f;

                orbs[i].alive = false;
                orbs[j].alive = false;
                spawned.push_back(Orb{.pos = midPos, .tier = newTier, .angVel = avgAngVel});
                pointsEarned += getSpec(newTier).mergePoints;
                break;
            }
        }
    }

    std::erase_if(orbs, [](const Orb& orb) { return !orb.alive; });

    orbs.insert(orbs.end(), spawned.begin(), spawned.end());

    return pointsEarned;
}

inline bool isOverflowing(const std::vector<Orb>& orbs, float dangerY) {
    for (const Orb& orb : orbs) {
        if (orb.age > 1.2f && orb.pos.y - getSpec(orb.tier).radius < dangerY) {
            return true;
        }
    }
    return false;
}
