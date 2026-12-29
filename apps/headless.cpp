#include "ndr/scene.hpp"
#include <charconv>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
std::size_t number(std::string_view x) {
    std::size_t n{};
    auto [p,ec]=std::from_chars(x.data(),x.data()+x.size(),n);
    if(ec!=std::errc{}||p!=x.data()+x.size()) throw std::invalid_argument("invalid integer");
    return n;
}
}
int main(int argc,char** argv) {
    try {
        std::size_t agents=10000,ticks=600,workers=ndr::JobSystem::defaultWorkers(),seed=12345;
        for(int i=1;i<argc;++i) {
            std::string_view key=argv[i];
            if(key=="--help") {
                std::cout<<"ndr_headless [--agents N] [--ticks N] [--workers N] [--seed N]\n"; return 0;
            }
            if(++i>=argc) throw std::invalid_argument("missing argument value");
            auto n=number(argv[i]);
            if(key=="--agents") agents=n;
            else if(key=="--ticks") ticks=n;
            else if(key=="--workers") workers=n;
            else if(key=="--seed") seed=n;
            else throw std::invalid_argument("unknown option");
        }
        if(agents>1000000||ticks>1000000||workers>128||seed>UINT32_MAX)
            throw std::invalid_argument("argument outside supported range");
        ndr::Scene scene; scene.populate(agents,static_cast<std::uint32_t>(seed));
        ndr::JobSystem jobs(static_cast<unsigned>(workers));
        auto start=std::chrono::steady_clock::now();
        for(std::size_t i=0;i<ticks;++i) scene.fixedUpdate(1.0/60.0,jobs);
        auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"{\"agents\":"<<agents<<",\"ticks\":"<<ticks<<",\"workers\":"<<workers
                 <<",\"elapsed_ms\":"<<ms<<",\"checksum\":\""<<std::hex<<scene.checksum()<<"\"}\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
