#pragma once
#include <array>
#include <cstdint>

namespace bodyguard_drive {
using Tick = std::uint32_t;
inline Tick elapsed(Tick now, Tick then) { return now - then; }
constexpr std::uint32_t LongRangeTask = 0x21D33957;
constexpr std::uint32_t WanderTask = 0xF09B15B3;
constexpr std::uint32_t DriveByTask = 0x7D711E7D;
constexpr std::uint32_t AnyTask = 0x55966344;
constexpr int RegionCount = 6;
constexpr int PointsPerRegion = 2;
constexpr Tick CheckInterval = 400;
constexpr Tick IssueInterval = 3000;
constexpr Tick ResolveTimeout = 12000;
constexpr int MaxRetries = 3;

// Pure risk hysteresis, using unsigned game-time differences across rollover.
struct Risk {
    bool aggressive=false, cooling=false;
    Tick calmAt=0;
    void update(Tick time, bool danger) {
        if (danger) { aggressive=true; cooling=false; return; }
        if (!aggressive) return;
        if (!cooling) { cooling=true; calmAt=time; }
        if (elapsed(time,calmAt)>=10000) { aggressive=false; cooling=false; }
    }
};

enum class Recovery { None, Reissue, Exhausted };
struct TaskWatch {
    Tick issued = 0;
    int missing = 0;
    int retries = 0;
    void sent(Tick now) { issued = now; missing = 0; }
    Recovery observe(Tick now, int status) {
        // 0 waiting, 1 active, 2 dormant are all live; 7 alone is not arrival.
        if (elapsed(now, issued) < IssueInterval || (status != 7 && status != 3)) {
            missing = 0;
            return Recovery::None;
        }
        if (++missing < 3) return Recovery::None;
        missing = 0;
        if (retries >= MaxRetries) return Recovery::Exhausted;
        ++retries;
        return Recovery::Reissue;
    }
};

// A deferred region stays unvisited. Two passes, each with both points, are
// bounded; the caller chooses among the nearest three eligible regions.
struct Tour {
    unsigned visited = 0;
    unsigned round = 1;
    int region = -1;
    int point = -1;
    int lastRegion = -1;
    std::array<int, RegionCount> lastPoint{{-1,-1,-1,-1,-1,-1}};
    std::array<unsigned, RegionCount> attempted{};
    int pass = 0;
    bool eligible(int r) const { return !(visited & (1u << r)) && attempted[r] != 3; }
    void select(int r, unsigned random) {
        region = r;
        int preferred = lastPoint[r] < 0 ? static_cast<int>(random % 2) : 1 - lastPoint[r];
        point = (attempted[r] & (1u << preferred)) ? 1 - preferred : preferred;
        attempted[r] |= 1u << point;
    }
    bool alternate() {
        int other = 1 - point;
        if (attempted[region] & (1u << other)) return false;
        point = other;
        attempted[region] |= 1u << other;
        return true;
    }
    void arrive() {
        visited |= 1u << region;
        lastRegion = region;
        lastPoint[region] = point;
        if (visited == (1u << RegionCount) - 1) {
            ++round;
            visited = 0;
            attempted.fill(0);
            pass = 0;
        }
    }
    bool retryDeferred() {
        if (++pass >= 2) return false;
        attempted.fill(0);
        return true;
    }
};
}
