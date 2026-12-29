#pragma once
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace ndr {
struct Entity {
    std::uint32_t index=std::numeric_limits<std::uint32_t>::max(), generation=0;
    friend constexpr bool operator==(Entity,Entity)=default;
};
// Single-owner registry. Structural changes invalidate affected component pointers/spans.
// Entity handles are local to the registry that issued them.
class Registry {
    static constexpr std::size_t missing=std::numeric_limits<std::size_t>::max();
    struct IPool {
        virtual ~IPool()=default;
        virtual void erase(Entity) noexcept=0;
    };
    template<class T> struct Pool final:IPool {
        static_assert(std::is_same_v<T,std::remove_cvref_t<T>>, "use an unqualified component type");
        static_assert(std::is_nothrow_move_constructible_v<T> &&
                      std::is_nothrow_move_assignable_v<T> &&
                      std::is_nothrow_destructible_v<T>,
                      "components require noexcept moves and destruction");
        std::vector<std::size_t> sparse;
        std::vector<Entity> entities;
        std::vector<T> dense;
        std::size_t locate(Entity e) const noexcept {
            if (e.index>=sparse.size()) return missing;
            auto p=sparse[e.index];
            return p<entities.size() && entities[p]==e ? p : missing;
        }
        T& insert(Entity e,T value) {
            if (locate(e)!=missing) throw std::logic_error("duplicate component");
            if (e.index>=sparse.size()) sparse.resize(static_cast<std::size_t>(e.index)+1,missing);
            dense.push_back(std::move(value));
            try { entities.push_back(e); }
            catch (...) { dense.pop_back(); throw; }
            sparse[e.index]=dense.size()-1;
            return dense.back();
        }
        void erase(Entity e) noexcept override {
            auto p=locate(e);
            if (p==missing) return;
            if (p!=dense.size()-1) {
                dense[p]=std::move(dense.back());
                entities[p]=entities.back();
                sparse[entities[p].index]=p;
            }
            dense.pop_back(); entities.pop_back(); sparse[e.index]=missing;
        }
        T* get(Entity e) noexcept {
            auto p=locate(e); return p==missing?nullptr:&dense[p];
        }
        const T* get(Entity e) const noexcept {
            auto p=locate(e); return p==missing?nullptr:&dense[p];
        }
    };
    struct Slot { std::uint32_t generation=1; bool alive=true; };
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
    std::unordered_map<std::type_index,std::unique_ptr<IPool>> pools_;
    std::size_t live_{}, readers_{};
    void requireMutable() const {
        if (readers_) throw std::logic_error("structural mutation during registry iteration");
    }
    template<class T> Pool<T>* find() noexcept {
        auto it=pools_.find(typeid(T));
        return it==pools_.end()?nullptr:static_cast<Pool<T>*>(it->second.get());
    }
    template<class T> const Pool<T>* find() const noexcept {
        auto it=pools_.find(typeid(T));
        return it==pools_.end()?nullptr:static_cast<const Pool<T>*>(it->second.get());
    }
    template<class T> Pool<T>& assure() {
        if (auto* p=find<T>()) return *p;
        auto p=std::make_unique<Pool<T>>();
        auto* raw=p.get();
        pools_.emplace(typeid(T),std::move(p));
        return *raw;
    }
public:
    Registry()=default;
    Registry(const Registry&)=delete;
    Registry& operator=(const Registry&)=delete;
    Entity create() {
        requireMutable();
        std::uint32_t i;
        if (!free_.empty()) {
            i=free_.back(); free_.pop_back(); slots_[i].alive=true;
        } else {
            if (slots_.size()>=std::numeric_limits<std::uint32_t>::max())
                throw std::length_error("entity capacity exhausted");
            i=static_cast<std::uint32_t>(slots_.size()); slots_.push_back({});
        }
        ++live_;
        return {i,slots_[i].generation};
    }
    bool alive(Entity e) const noexcept {
        return e.index<slots_.size() && slots_[e.index].alive &&
            slots_[e.index].generation==e.generation;
    }
    std::size_t size() const noexcept { return live_; }
    bool destroy(Entity e) {
        requireMutable();
        if (!alive(e)) return false;
        auto& slot=slots_[e.index];
        // Retire exhausted generations rather than permitting ABA on wraparound.
        if (slot.generation!=std::numeric_limits<std::uint32_t>::max()) {
            free_.push_back(e.index);
            ++slot.generation;
        }
        slot.alive=false;
        for (auto& [key,pool]:pools_) pool->erase(e);
        --live_; return true;
    }
    template<class T> T& add(Entity e,T value) {
        requireMutable();
        if (!alive(e)) throw std::invalid_argument("stale entity");
        return assure<T>().insert(e,std::move(value));
    }
    template<class T> T* get(Entity e) noexcept {
        auto* p=find<T>(); return alive(e)&&p?p->get(e):nullptr;
    }
    template<class T> const T* get(Entity e) const noexcept {
        auto* p=find<T>(); return alive(e)&&p?p->get(e):nullptr;
    }
    template<class T> bool remove(Entity e) {
        requireMutable();
        auto* p=find<T>();
        if (!p || !alive(e) || !p->get(e)) return false;
        p->erase(e); return true;
    }
    // Borrow dense storage; caller must prevent structural edits while in use.
    template<class T> std::span<T> components() noexcept {
        auto* p=find<T>(); return p?std::span<T>(p->dense):std::span<T>{};
    }
    template<class T> std::span<const T> components() const noexcept {
        auto* p=find<T>(); return p?std::span<const T>(p->dense):std::span<const T>{};
    }
    template<class First,class... Rest,class F> void each(F&& f) {
        auto* p=find<First>(); if (!p) return;
        struct Guard { std::size_t& n; ~Guard(){--n;} } guard{readers_};
        ++readers_;
        for (std::size_t i=0;i<p->dense.size();++i) {
            Entity e=p->entities[i];
            if ((static_cast<bool>(get<Rest>(e)) && ...))
                std::invoke(f,e,p->dense[i],*get<Rest>(e)...);
        }
    }
};
}
