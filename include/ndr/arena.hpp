#pragma once
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

namespace ndr {
// Fixed capacity, linear scratch storage. No object destruction on reset.
class Arena {
    std::vector<std::byte> bytes_;
    std::size_t used_{};
public:
    explicit Arena(std::size_t capacity):bytes_(capacity) {}
    Arena(const Arena&)=delete;
    Arena& operator=(const Arena&)=delete;
    void* allocate(std::size_t size,std::size_t alignment=alignof(std::max_align_t)) {
        if (!size || !alignment || (alignment & (alignment-1)))
            throw std::invalid_argument("invalid arena allocation");
        if (used_==bytes_.size()) throw std::bad_alloc();
        void* p=bytes_.data()+used_;
        std::size_t space=bytes_.size()-used_;
        if (!std::align(alignment,size,p,space)) throw std::bad_alloc();
        used_=bytes_.size()-space+size;
        return p;
    }
    void reset() noexcept { used_=0; }
    std::size_t used() const noexcept { return used_; }
    std::size_t capacity() const noexcept { return bytes_.size(); }
};
}
