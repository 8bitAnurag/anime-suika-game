#pragma once

#include "config.hpp"
#include <cmath>
struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct Orb {
    Vec2 pos{};
    Vec2 vel{};
    Character tier{Character::Gojo};
};

inline void stepOrb(Orb& orb, float gravity, float dt,
                    float leftX, float rightX, float floorY, float bounciness) {
    orb.vel.y += gravity * dt;
    orb.pos.x += orb.vel.x * dt;
    orb.pos.y += orb.vel.y * dt;

    const float radius = getSpec(orb.tier).radius;
    if (orb.pos.y + radius > floorY) {
        orb.pos.y = floorY - radius;
        if (orb.vel.y > 0.0f) {
            orb.vel.y = -orb.vel.y * bounciness;
        }
    }
    if(orb.pos.x - radius < leftX){
        orb.pos.x = leftX + radius;
        if(orb.vel.x < 0.0f) orb.vel.x = -orb.vel.x * bounciness;
    }
    if(orb.pos.x + radius > rightX){
        orb.pos.x = rightX - radius;
        if(orb.vel.x > 0.0f) orb.vel.x = -orb.vel.x * bounciness;
    }
}

inline void resolveOrbCollision(Orb& a, Orb& b, float bounciness) {

    const float dx = b.pos.x - a.pos.x;
    const float dy = b.pos.y - a.pos.y;
    const float minDist = getSpec(a.tier).radius + getSpec(b.tier).radius;
    const float distSq = dx*dx + dy*dy;

    if(distSq >= minDist * minDist){
        return;
    }

    const float dist = std::sqrt(distSq);
    float nx = 1.0f;
    float ny = 0.0f;
    if(dist>= 0.0001f){
        nx = dx / dist;
        ny = dy / dist;
    }

    const float overlap = minDist - dist;
    const float halfOverlap = overlap * 0.5f;
    a.pos.x -= nx * halfOverlap;
    a.pos.y -= ny * halfOverlap;
    b.pos.x += nx * halfOverlap;
    b.pos.y += ny * halfOverlap;

    const float rvxBA = b.vel.x - a.vel.x;
    const float rvyBA = b.vel.y - a.vel.y;
    const float velAlongNormal = rvxBA * nx + rvyBA * ny;

    if (velAlongNormal > 0.0f) return;

    const float impulse = -(1.0f + bounciness) * velAlongNormal * 0.5f;
    a.vel.x -= impulse * nx;
    a.vel.y -= impulse * ny;
    b.vel.x += impulse * nx;
    b.vel.y += impulse * ny;
}