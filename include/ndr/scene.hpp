#pragma once
#include "ndr/ecs.hpp"
#include "ndr/jobs.hpp"
#include "ndr/math.hpp"
#include <cstdint>
#include <vector>

namespace ndr {
struct Color { float r{},g{},b{},a=1.f; };
struct Body {
    Vec3 previous, position, velocity, scale{1,1,1};
    Color color{1,1,1,1};
};
struct Instance { Vec3 position,scale; Color color; };
class Scene {
    Registry registry_;
public:
    Registry& registry() noexcept { return registry_; }
    const Registry& registry() const noexcept { return registry_; }
    void populate(std::size_t count,std::uint32_t seed=12345);
    void fixedUpdate(double dt,JobSystem& jobs);
    void extract(float alpha,std::vector<Instance>& out) const;
    std::uint64_t checksum() const noexcept;
};
// Scene replacement is deferred to an explicit safe point between ticks.
// The old scene is never destroyed inside a running system.
class SceneManager {
    std::unique_ptr<Scene> active_=std::make_unique<Scene>();
    std::unique_ptr<Scene> pending_;
public:
    Scene& active() noexcept {return *active_;}
    const Scene& active() const noexcept {return *active_;}
    void request(std::unique_ptr<Scene> next) {
        if (!next) throw std::invalid_argument("null scene");
        pending_=std::move(next);
    }
    bool commit() noexcept {
        if (!pending_) return false;
        active_=std::move(pending_); return true;
    }
};
}
