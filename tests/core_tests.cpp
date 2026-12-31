#include "ndr/arena.hpp"
#include "ndr/ecs.hpp"
#include "ndr/jobs.hpp"
#include "ndr/scene.hpp"
#include "ndr/timing.hpp"
#include "ndr/spatial.hpp"
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
unsigned assertions=0;
void require(bool b,const char* message) {
    ++assertions;
    if(!b) throw std::runtime_error(message);
}
template<class E,class F> void throws(F f) {
    try {f();} catch (const E&) {++assertions;return;}
    throw std::runtime_error("expected exception");
}
bool near(double a,double b,double eps=1e-8){return std::abs(a-b)<eps;}
struct Position {int x;};
struct Health {int hp;};
void ecs() {
    ndr::Registry r;
    auto a=r.create(),b=r.create(),c=r.create();
    r.add(a,Position{1}); r.add(b,Position{2}); r.add(c,Position{3});
    r.add(a,Health{100}); r.add(c,Health{50});
    throws<std::logic_error>([&]{r.add(a,Position{2});});
    require(r.destroy(b),"destroy valid");
    require(!r.alive(b)&&!r.get<Position>(b),"stale handle");
    require(r.get<Position>(c)->x==3,"sparse index after swap erase");
    require(!r.destroy(b),"double destroy safe");
    auto d=r.create();
    require(d.index==b.index && d.generation!=b.generation,"generation changed");
    require(!r.get<Position>(d),"no reused stale component");
    throws<std::invalid_argument>([&]{r.add(b,Health{4});});
    int total=0;
    r.each<Position,Health>([&](ndr::Entity,Position& p,Health& h){total+=p.x+h.hp;});
    require(total==154,"multi-component iteration");
    throws<std::logic_error>([&]{r.each<Position>([&](ndr::Entity,Position&){r.create();});});
    require(r.remove<Position>(a),"remove");
    require(!r.remove<Position>(a),"double remove");
    require(r.get<Health>(a)!=nullptr,"independent component");
    const auto& cr=r;
    require(cr.components<Health>().size()==2,"const dense view");
    require(r.size()==3,"live count");
    // Stress sparse mappings through repeated recycling.
    for(int i=0;i<2000;++i){
        auto e=r.create(); r.add(e,Health{i});
        require(r.get<Health>(e)->hp==i,"recycle value");
        require(r.destroy(e),"recycle destroy");
    }
}
void timing() {
    ndr::FixedStepper s({.01,.25,8});
    unsigned count=0; auto step=[&](double dt){require(near(dt,.01),"fixed dt");++count;};
    auto a=s.advance(.005,step);
    require(a.steps==0&&near(a.alpha,.5),"fractional tick");
    auto b=s.advance(.025,step);
    require(b.steps==3 && count==3,"multiple ticks");
    auto c=s.advance(.5,step);
    require(c.steps==8 && c.dropped>.4,"catch-up limit");
    require(c.alpha>=0 && c.alpha<1,"valid alpha");
    require(near(s.simulationTime()+s.remainder()+s.droppedTime(),.53),"time conservation");
    throws<std::invalid_argument>([&]{s.advance(-.1,step);});
    throws<std::invalid_argument>([&]{s.advance(std::numeric_limits<double>::quiet_NaN(),step);});
    throws<std::invalid_argument>([]{ndr::FixedStepper bad({0,1,1});});
    throws<std::invalid_argument>([]{ndr::FixedStepper bad({1,.1,1});});
    ndr::FixedStepper p({.015625,.25,8}),q({.015625,.25,8});
    for(int i=0;i<64;i++) p.advance(.015625,[](double){});
    for(int i=0;i<16;i++) q.advance(.0625,[](double){});
    require(p.ticks()==q.ticks()&&p.ticks()==64,"schedule-independent steps");
}
void arena() {
    ndr::Arena a(512);
    auto* p=a.allocate(13,1);
    auto* q=a.allocate(32,64);
    require(reinterpret_cast<std::uintptr_t>(q)%64==0,"over-aligned allocation");
    require(a.used()>=45&&a.used()<=512,"arena offset");
    throws<std::bad_alloc>([&]{a.allocate(1024);});
    throws<std::invalid_argument>([&]{a.allocate(4,3);});
    a.reset();
    require(a.used()==0 && a.allocate(13,1)==p,"arena reuse");
    ndr::Arena empty(0);
    throws<std::bad_alloc>([&]{empty.allocate(1);});
}
void jobs() {
    ndr::JobSystem pool(4);
    std::vector<unsigned> values(10003);
    pool.parallelFor(values.size(),137,[&](auto begin,auto end){
        for(auto i=begin;i<end;++i) ++values[i];
    });
    for(auto x:values) require(x==1,"job exact coverage");
    std::atomic<int> completed{};
    throws<std::runtime_error>([&]{
        pool.parallelFor(16,1,[&](auto begin,auto){++completed;if(begin==0) throw std::runtime_error("task");});
    });
    require(completed==16,"barrier waits on exception");
    completed=0;
    pool.parallelFor(4,1,[&](auto,auto){pool.parallelFor(3,1,[&](auto b,auto e){completed+=static_cast<int>(e-b);});});
    require(completed==12,"nested worker fallback");
    throws<std::invalid_argument>([&]{pool.parallelFor(2,0,[](auto,auto){});});
    ndr::JobSystem serial(0);
    serial.parallelFor(17,2,[&](auto b,auto e){require(b==0&&e==17,"serial fallback");});
}
void spatial() {
    ndr::SpatialGrid grid(1.0);
    std::vector<ndr::Vec3> points{{0,0,0},{1,0,1},{-1,2,-1},{3,0,3},{0,8,0}};
    grid.rebuild(points);
    std::vector<std::size_t> result;
    grid.query({0,0,0},1.5,result);
    require(result==std::vector<std::size_t>{0,1,2,4},"grid radius and negative cells");
    grid.query({0,0,0},0,result);
    require(result==std::vector<std::size_t>{0,4},"grid zero radius");
    grid.query({0,0,0},10000,result);
    require(result.size()==5,"grid broad-query fallback");
    throws<std::invalid_argument>([&]{grid.query({0,0,0},-1,result);});
    // Construct the complete fixture directly. Copying a vector of five
    // elements then appending a sixth triggered a GCC 15/libstdc++
    // inlining array-bounds diagnostic under -Werror in the verification job.
    // The test requires an invalid final position, not vector reallocation.
    const std::array<ndr::Vec3,6> invalid{{
        {0,0,0},{1,0,1},{-1,2,-1},{3,0,3},{0,8,0},
        {std::numeric_limits<float>::infinity(),0,0}
    }};
    throws<std::out_of_range>([&]{grid.rebuild(invalid);});
    grid.query({0,0,0},0,result);
    require(result==std::vector<std::size_t>{0,4},"failed rebuild preserves exact prior index");
    grid.query({0,0,0},10000,result);
    require(result==std::vector<std::size_t>{0,1,2,3,4},"failed rebuild preserves all positions");

    const std::array<ndr::Vec3,2> badZ{{{0,0,0},{0,0,std::numeric_limits<float>::quiet_NaN()}}};
    throws<std::out_of_range>([&]{grid.rebuild(badZ);});
    grid.query({0,0,0},1.5,result);
    require(result==std::vector<std::size_t>{0,1,2,4},"invalid Z preserves previous index");
    throws<std::invalid_argument>([&]{grid.query({0,0,0},std::numeric_limits<double>::infinity(),result);});

    // Compare indexed and broad-query paths against a direct scan
    // with an independent, deterministic point set (including duplicates).
    std::vector<ndr::Vec3> sample;
    for(int z=-8;z<=8;++z)
        for(int x=-8;x<=8;++x)
            sample.push_back({static_cast<float>(x),static_cast<float>(x+z),static_cast<float>(z)});
    sample.push_back({0,99,0});
    grid.rebuild(sample);
    const std::array<ndr::Vec3,3> centers{{{0,0,0},{-3,50,5},{8,0,-8}}};
    for(auto center:centers) {
        for(double radius:{0.0,1.0,2.5,20.0}) {
            std::vector<std::size_t> expected;
            for(std::size_t i=0;i<sample.size();++i) {
                const double x=static_cast<double>(sample[i].x)-center.x;
                const double z=static_cast<double>(sample[i].z)-center.z;
                if(x*x+z*z<=radius*radius) expected.push_back(i);
            }
            grid.query(center,radius,result);
            require(result==expected,"grid matches sorted direct-scan reference");
        }
    }
    grid.rebuild(std::span<const ndr::Vec3>{});
    grid.query({0,0,0},1,result);
    require(result.empty(),"empty rebuild clears previous grid");
}
void scene() {
    ndr::JobSystem one(0),many(4);
    ndr::Scene a,b;
    a.populate(10000,789); b.populate(10000,789);
    for(int i=0;i<240;++i){a.fixedUpdate(1./60,one);b.fixedUpdate(1./60,many);}
    require(a.checksum()==b.checksum(),"same-build parallel reproducibility");
    auto bodies=a.registry().components<ndr::Body>();
    for(auto& body:bodies) require(std::abs(body.position.x)<=48&&std::abs(body.position.z)<=48,"boundary");
    std::vector<ndr::Instance> items;
    a.extract(0,items); require(items.size()==10000,"extract size");
    require(items[0].position.x==bodies[0].previous.x,"previous position");
    a.extract(1,items); require(items[0].position.x==bodies[0].position.x,"current position");
    ndr::SceneManager manager;
    auto next=std::make_unique<ndr::Scene>();next->populate(11);
    manager.request(std::move(next));
    require(manager.active().registry().size()==0,"scene still active");
    require(manager.commit()&&manager.active().registry().size()==11,"deferred scene commit");
    require(!manager.commit(),"no pending scene");
    const ndr::Aabb box{{0,0,0},{1,1,1}};
    require(box.overlaps({{1,1,1},{2,2,2}}),"touching AABB");
    require(!box.overlaps({{2,2,2},{3,3,3}}),"separated AABB");
}
}
int main() {
    try {ecs();timing();arena();jobs();spatial();scene();
        std::cout<<"PASS: 6 test suites, "<<assertions<<" checks\n";return 0;
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
