#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <functional>

namespace ndr {
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;
class FrameClock {
    Clock::time_point previous_ = Clock::now();
public:
    void reset() noexcept { previous_=Clock::now(); }
    double tick() noexcept {
        auto now=Clock::now();
        double dt=Seconds(now-previous_).count();
        previous_=now;
        return dt;
    }
};
struct StepConfig { double step=1.0/60.0, maxDelta=0.25; unsigned maxSteps=8; };
struct StepResult {
    unsigned steps{};
    double alpha{}, dropped{}, accepted{};
};
class FixedStepper {
    StepConfig cfg_;
    double accumulator_{}, dropped_{};
    std::uint64_t ticks_{};
public:
    explicit FixedStepper(StepConfig c={}) : cfg_(c) {
        if (!std::isfinite(c.step) || c.step<=0 || !std::isfinite(c.maxDelta)
            || c.maxDelta<c.step || c.maxSteps==0)
            throw std::invalid_argument("invalid fixed-step configuration");
    }
    template<class F> StepResult advance(double raw, F&& update) {
        if (!std::isfinite(raw) || raw<0) throw std::invalid_argument("invalid frame delta");
        StepResult r;
        r.accepted=std::min(raw,cfg_.maxDelta);
        r.dropped=raw-r.accepted;
        accumulator_+=r.accepted;
        while (accumulator_>=cfg_.step && r.steps<cfg_.maxSteps) {
            std::invoke(update,cfg_.step);
            accumulator_-=cfg_.step;
            ++ticks_; ++r.steps;
        }
        if (accumulator_>=cfg_.step) {
            const double remainder=std::fmod(accumulator_,cfg_.step);
            r.dropped+=accumulator_-remainder;
            accumulator_=remainder;
        }
        dropped_+=r.dropped;
        r.alpha=accumulator_/cfg_.step;
        return r;
    }
    auto ticks() const noexcept { return ticks_; }
    double simulationTime() const noexcept { return static_cast<double>(ticks_)*cfg_.step; }
    double droppedTime() const noexcept { return dropped_; }
    double remainder() const noexcept { return accumulator_; }
};
}
