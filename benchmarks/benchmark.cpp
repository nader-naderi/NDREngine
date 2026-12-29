#include "ndr/scene.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>
int main() {
    constexpr int ticks=120,repeats=5;
    std::cout<<"bodies,workers,ticks,median_ms,min_ms,max_ms,checksum\n";
    for(auto n:{10000u,100000u}) {
        for(auto threads:{0u,ndr::JobSystem::defaultWorkers()}) {
            ndr::JobSystem jobs(threads);
            std::vector<double> samples;
            std::uint64_t checksum=0;
            for(int r=0;r<repeats;++r) {
                ndr::Scene s;s.populate(n,12345);
                for(int i=0;i<10;++i) s.fixedUpdate(1./60,jobs);
                auto start=std::chrono::steady_clock::now();
                for(int i=0;i<ticks;++i) s.fixedUpdate(1./60,jobs);
                auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                samples.push_back(elapsed);
                const auto c=s.checksum();
                if(r && c!=checksum){std::cerr<<"unstable checksum\n";return 1;}
                checksum=c;
            }
            std::sort(samples.begin(),samples.end());
            std::cout<<n<<','<<threads<<','<<ticks<<','<<std::fixed<<std::setprecision(3)
                     <<samples[repeats/2]<<','<<samples.front()<<','<<samples.back()<<','<<std::hex<<checksum<<std::dec<<"\n";
        }
    }
}
