// test_arrival_eta.cpp — 외부 테스트 프레임워크 없이 동작하는 최소 테스트
// 빌드: cl /std:c++17 /EHsc /W4 /WX arrival_eta.cpp test_arrival_eta.cpp
//   또는 g++ -std=c++17 -Wall -Wextra -Werror arrival_eta.cpp test_arrival_eta.cpp
#include "arrival_eta.h"

#include <cstdio>
#include <cstdlib>

using namespace eta;

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);      \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

// 기점 A(0m) → B(500m) → C(1000m) → D(1500m) 직선 노선
static Route LineRoute() { return {"R1", {{"A", 0}, {"B", 500}, {"C", 1000}, {"D", 1500}}, false}; }

static void TwoBusesShownAsFirstAndSecond() {
    // 정류장 C 로 두 대가 다가옴: 600m 지점(앞차), 100m 지점(뒤차)
    auto boards = BuildBoards(LineRoute(), {{"BUS-2", 100, 10}, {"BUS-1", 600, 10}});
    const StopBoard& c = boards[2];
    CHECK(c.first && c.first->bus_id == "BUS-1" && c.first->eta_sec == 40);
    CHECK(c.second && c.second->bus_id == "BUS-2" && c.second->eta_sec == 90);
    // stops_away: 0 = C 가 바로 다음 정류장, 1 = 중간에 정류장 하나(B)를 더 거침
    CHECK(c.first->stops_away == 0);   // 600m 버스: 다음 정류장이 C
    CHECK(c.second->stops_away == 1);  // 100m 버스: B 를 거쳐 C
}

static void PassedStopHasNoArrival() {
    // 버스가 B(500m)를 지나 800m 에 있으면 A, B 에는 표시되면 안 된다
    auto boards = BuildBoards(LineRoute(), {{"BUS-1", 800, 10}});
    CHECK(!boards[0].first);
    CHECK(!boards[1].first);
    CHECK(boards[2].first && boards[2].first->eta_sec == 20);
}

static void GpsJitterNearStopDoesNotDropArrival() {
    // 정류장 B(500m)를 GPS 오차로 10m 지나친 것처럼 보여도 B 도착정보는 유지 (허용 오차 15m)
    auto boards = BuildBoards(LineRoute(), {{"BUS-1", 510, 10}});
    CHECK(boards[1].first && boards[1].first->eta_sec == 0);
}

static void CircularRouteFinishedBusNotShownAtOrigin() {
    // 순환노선: A(0) → B → C → A'(2000m, 기점과 같은 장소)
    Route loop{"R2", {{"A", 0}, {"B", 700}, {"C", 1400}, {"A2", 2000}}, true};
    BusState done{"BUS-9", 2000, 0, false, /*finished_trip=*/true};
    auto boards = BuildBoards(loop, {done});
    for (const auto& b : boards) CHECK(!b.first);   // 어느 정류장에도 잘못된 예정시간이 나오면 안 됨
}

static void WaitingBusShownAfterRunningBus() {
    BusState waiting{"BUS-W", 0, 0, /*waiting_at_origin=*/true, false};
    auto boards = BuildBoards(LineRoute(), {waiting, {"BUS-1", 200, 10}});
    const StopBoard& d = boards[3];
    CHECK(d.first && d.first->bus_id == "BUS-1" && !d.first->waiting);
    CHECK(d.second && d.second->waiting && d.second->eta_sec == -1);
}

static void StoppedBusUsesMinimumSpeed() {
    // 속도 0(정차)이어도 ETA 가 무한대/음수가 되지 않는다
    auto boards = BuildBoards(LineRoute(), {{"BUS-1", 900, 0}}, 2.0);
    CHECK(boards[2].first && boards[2].first->eta_sec == 50);
}

int main() {
    TwoBusesShownAsFirstAndSecond();
    PassedStopHasNoArrival();
    GpsJitterNearStopDoesNotDropArrival();
    CircularRouteFinishedBusNotShownAtOrigin();
    WaitingBusShownAfterRunningBus();
    StoppedBusUsesMinimumSpeed();
    if (g_failures == 0) std::printf("ALL TESTS PASSED\n");
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
