#pragma once
#include <algorithm>
#include <cmath>

namespace ndr {
struct Vec3 {
    float x{}, y{}, z{};
    constexpr Vec3 operator+(Vec3 b) const noexcept { return {x+b.x,y+b.y,z+b.z}; }
    constexpr Vec3 operator-(Vec3 b) const noexcept { return {x-b.x,y-b.y,z-b.z}; }
    constexpr Vec3 operator*(float s) const noexcept { return {x*s,y*s,z*s}; }
    constexpr Vec3& operator+=(Vec3 b) noexcept { *this = *this+b; return *this; }
};
inline Vec3 lerp(Vec3 a, Vec3 b, float t) noexcept {
    return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.z,b.z,t)};
}
constexpr float dot(Vec3 a,Vec3 b) noexcept { return a.x*b.x+a.y*b.y+a.z*b.z; }
struct Aabb {
    Vec3 min, max;
    // Touching counts as overlap. Requires ordered bounds.
    constexpr bool overlaps(Aabb b) const noexcept {
        return min.x<=b.max.x && max.x>=b.min.x &&
               min.y<=b.max.y && max.y>=b.min.y &&
               min.z<=b.max.z && max.z>=b.min.z;
    }
};
}
