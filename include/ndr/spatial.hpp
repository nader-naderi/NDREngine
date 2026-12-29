#pragma once
#include "ndr/math.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace ndr {
// Rebuilt 2D (XZ) uniform grid for bounded local neighborhood searches.
// It owns positions, not pointers into ECS storage, so query lifetime is explicit.
class SpatialGrid {
    struct Cell {
        std::int32_t x,z;
        friend bool operator==(Cell,Cell)=default;
    };
    struct Hash {
        std::size_t operator()(Cell c) const noexcept {
            const auto v=(static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x))<<32)
                |static_cast<std::uint32_t>(c.z);
            return std::hash<std::uint64_t>{}(v);
        }
    };
    double size_;
    std::vector<Vec3> positions_;
    std::unordered_map<Cell,std::vector<std::size_t>,Hash> cells_;
    std::int32_t coordinate(double v) const {
        const double cell=std::floor(v/size_);
        if (!std::isfinite(cell) || cell<std::numeric_limits<std::int32_t>::min()
            || cell>std::numeric_limits<std::int32_t>::max())
            throw std::out_of_range("spatial grid coordinate overflow");
        return static_cast<std::int32_t>(cell);
    }
public:
    explicit SpatialGrid(double cellSize):size_(cellSize) {
        if(!std::isfinite(size_)||size_<=0) throw std::invalid_argument("invalid cell size");
    }
    void rebuild(std::span<const Vec3> positions) {
        // Build replacement before publishing so failure preserves previous index.
        std::vector<Vec3> replacement(positions.begin(),positions.end());
        decltype(cells_) cells;
        cells.reserve(positions.size());
        for(std::size_t i=0;i<replacement.size();++i) {
            const auto& p=replacement[i];
            cells[{coordinate(p.x),coordinate(p.z)}].push_back(i);
        }
        positions_.swap(replacement);
        cells_.swap(cells);
    }
    // Returns source indices, sorted ascending for stable iteration. Y is ignored.
    void query(Vec3 center,double radius,std::vector<std::size_t>& out) const {
        if(!std::isfinite(radius)||radius<0) throw std::invalid_argument("invalid radius");
        const auto minX=coordinate(static_cast<double>(center.x)-radius);
        const auto maxX=coordinate(static_cast<double>(center.x)+radius);
        const auto minZ=coordinate(static_cast<double>(center.z)-radius);
        const auto maxZ=coordinate(static_cast<double>(center.z)+radius);
        const auto nx=static_cast<std::uint64_t>(static_cast<std::int64_t>(maxX)-minX+1);
        const auto nz=static_cast<std::uint64_t>(static_cast<std::int64_t>(maxZ)-minZ+1);
        // Fallback to direct scan for enormous query windows (bounded cost).
        const double r2=radius*radius;
        out.clear();
        auto consider=[&](std::size_t i){
            const auto p=positions_[i];
            const double x=static_cast<double>(p.x)-center.x,z=static_cast<double>(p.z)-center.z;
            if(x*x+z*z<=r2) out.push_back(i);
        };
        if (nx>100000 || nz>100000 || nx*nz>std::max<std::uint64_t>(64,positions_.size())) {
            for(std::size_t i=0;i<positions_.size();++i) consider(i);
        } else {
            for(std::int64_t x=minX;x<=maxX;++x)
                for(std::int64_t z=minZ;z<=maxZ;++z) {
                    auto it=cells_.find({static_cast<std::int32_t>(x),static_cast<std::int32_t>(z)});
                    if(it!=cells_.end()) for(auto i:it->second) consider(i);
                }
            std::sort(out.begin(),out.end());
        }
    }
};
}
