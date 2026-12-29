#include "window.hpp"
#include "renderer.hpp"
#include "ndr/scene.hpp"
#include "ndr/timing.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace ndr;
int main() {
    try {
        win::Window window(1280,720,L"NDR Engine 1.0.0 | Foundry");
        win::Renderer renderer(window); // Must die before window.
        JobSystem jobs;
        SceneManager scenes;
        scenes.active().populate(10000);
        FixedStepper stepper;
        FrameClock clock;
        std::vector<Instance> instances;
        float orbit=.60f, distance=126.f;
        bool paused=false,vsync=true,occluded=false;
        bool prevSpace=false,prevV=false,prev1=false,prev2=false,prev3=false;
        double sampleTime=0;
        unsigned sampleFrames=0;
        std::cout<<"NDR Engine 1.0.0 | Foundry\n"
                 <<"1/2/3: 1k/10k/50k bodies | Space: pause | V: vsync\n"
                 <<"Arrows: orbit/zoom | Esc: exit\n"
                 <<"Worker threads: "<<jobs.workers()<<"\n";
        clock.reset();
        while (window.running()) {
            auto frameStart=Clock::now();
            window.poll();
            if(!window.running()||window.down(VK_ESCAPE)) break;
            const double raw=clock.tick();
            const auto dt=static_cast<float>(std::min(raw,.1));
            auto pressed=[&](unsigned key,bool& prev){
                bool current=window.down(key),rising=current&&!prev;
                prev=current; return rising;
            };
            if(pressed(VK_SPACE,prevSpace)) paused=!paused;
            if(pressed('V',prevV)) vsync=!vsync;
            std::size_t requested=0;
            if(pressed('1',prev1)) requested=1000;
            if(pressed('2',prev2)) requested=10000;
            if(pressed('3',prev3)) requested=50000;
            if(requested) {
                auto next=std::make_unique<Scene>(); next->populate(requested);
                scenes.request(std::move(next));
                scenes.commit(); // no systems or render extraction in progress
                clock.reset(); // exclude synchronous scene construction from next dt
            }
            if(window.down(VK_LEFT)) orbit-=dt;
            if(window.down(VK_RIGHT)) orbit+=dt;
            if(window.down(VK_UP)) distance-=dt*65.f;
            if(window.down(VK_DOWN)) distance+=dt*65.f;
            orbit=std::remainder(orbit,6.283185307f);
            distance=std::clamp(distance,20.f,210.f);
            if(window.minimized()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
                clock.reset(); continue; // pause simulation while minimized
            }
            if(occluded && !renderer.visible()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
                clock.reset(); continue;
            }
            occluded=false;
            const auto result=stepper.advance((paused||requested)?0.0:raw,[&](double fixed){
                scenes.active().fixedUpdate(fixed,jobs);
            });
            renderer.resize(window.width(),window.height());
            scenes.active().extract(static_cast<float>(result.alpha),instances);
            instances.push_back({{0,-.25f,0},{100,.5f,100},{.09f,.13f,.19f,1}});
            occluded=!renderer.draw(instances,orbit,distance,vsync);
            ++sampleFrames; sampleTime+=raw;
            if(sampleTime>=.5) {
                const int fps=static_cast<int>(sampleFrames/sampleTime);
                window.title(L"NDR Engine 1.0.0 | Foundry | Bodies "+std::to_wstring(scenes.active().registry().size())
                    +L" | FPS "+std::to_wstring(fps)+L" | Tick "+std::to_wstring(stepper.ticks())
                    +(paused?L" | PAUSED":L"")+(vsync?L" | VSYNC":L" | UNCAPPED (240 max)"));
                sampleFrames=0; sampleTime=0;
            }
            // Avoid runaway CPU consumption when presentation doesn't block.
            std::this_thread::sleep_until(frameStart+std::chrono::duration_cast<Clock::duration>(Seconds(1.0/240.0)));
        }
        std::cout<<"Simulation ticks: "<<stepper.ticks()
                 <<" | Dropped seconds: "<<stepper.droppedTime()<<"\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"[FATAL] "<<e.what()<<"\n";
        MessageBoxA(nullptr,e.what(),"NDR Engine initialization/runtime failure",MB_OK|MB_ICONERROR);
        return 1;
    }
}
