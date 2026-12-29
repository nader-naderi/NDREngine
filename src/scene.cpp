#include "ndr/scene.hpp"
#include <bit>
#include <cmath>
#include <stdexcept>

namespace ndr {
namespace {
struct Random {
    std::uint32_t x;
    float unit() noexcept {
        x^=x<<13; x^=x>>17; x^=x<<5;
        return static_cast<float>(x>>8)*(1.f/16777216.f);
    }
    float range(float a,float b) noexcept {return a+(b-a)*unit();}
};
// Reflect position and velocity at bounds. Valid for arbitrarily large finite
// displacements within float representability; simulation uses small fixed steps.
void reflect(float& p,float& v,float bound) noexcept {
    if (p>=-bound && p<=bound) return;
    const float width=2.f*bound, period=2.f*width;
    float t=std::fmod(p+bound,period);
    if (t<0) t+=period;
    if (t<=width) p=t-bound;
    else {p=period-t-bound; v=-v;}
}
}
void Scene::populate(std::size_t count,std::uint32_t seed) {
    Random random{seed?seed:1};
    for (std::size_t i=0;i<count;++i) {
        Body b;
        const float side=random.range(.45f,1.15f);
        b.scale={side,random.range(.65f,2.2f),side};
        b.position={random.range(-47,47),b.scale.y*.5f,random.range(-47,47)};
        b.previous=b.position;
        b.velocity={random.range(-5,5),0,random.range(-5,5)};
        b.color=i%2==0?Color{.14f,.62f,.78f,1}:Color{.98f,.56f,.18f,1};
        auto entity=registry_.create();
        try { registry_.add(entity,b); }
        catch (...) { registry_.destroy(entity); throw; }
    }
}
void Scene::fixedUpdate(double dt,JobSystem& jobs) {
    if (!std::isfinite(dt)||dt<0||dt>1) throw std::invalid_argument("scene dt outside [0,1]");
    auto bodies=registry_.components<Body>();
    // Reduce per-tick queue contention; one coarse chunk per worker.
    const auto workers=std::max<std::size_t>(1,jobs.workers());
    const auto grain=std::max<std::size_t>(4096,bodies.size()/workers+(bodies.size()%workers!=0));
    jobs.parallelFor(bodies.size(),grain,[bodies,dt](std::size_t begin,std::size_t end){
        for (auto i=begin;i<end;++i) {
            auto& b=bodies[i];
            b.previous=b.position;
            b.position+=b.velocity*static_cast<float>(dt);
            reflect(b.position.x,b.velocity.x,48);
            reflect(b.position.z,b.velocity.z,48);
        }
    });
}
void Scene::extract(float alpha,std::vector<Instance>& out) const {
    if (!std::isfinite(alpha)) throw std::invalid_argument("invalid interpolation alpha");
    alpha=std::clamp(alpha,0.f,1.f);
    auto bodies=registry_.components<Body>();
    out.clear(); out.reserve(bodies.size());
    for (const auto& b:bodies)
        out.push_back({lerp(b.previous,b.position,alpha),b.scale,b.color});
}
std::uint64_t Scene::checksum() const noexcept {
    std::uint64_t h=14695981039346656037ull;
    for (const auto& b:registry_.components<Body>()) {
        for (float v:{b.position.x,b.position.y,b.position.z,b.velocity.x,b.velocity.y,b.velocity.z}) {
            h^=std::bit_cast<std::uint32_t>(v);
            h*=1099511628211ull;
        }
    }
    return h;
}
}
