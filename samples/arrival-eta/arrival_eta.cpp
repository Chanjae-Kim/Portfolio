// arrival_eta.cpp — arrival_eta.h 의 구현
#include "arrival_eta.h"

#include <algorithm>
#include <cmath>

namespace eta {
namespace {

// 정류장을 "지나쳤다"고 보는 허용 오차(미터). GPS 오차로 정류장 바로 앞에서
// 위치가 앞뒤로 흔들려도 도착정보가 깜빡이지 않도록 약간의 여유를 둔다.
constexpr double kPassedToleranceM = 15.0;

// 위치(offset) 보다 앞(이후)에 있는 정류장 중 첫 번째의 인덱스
size_t FirstStopAhead(const Route& route, double offset_m) {
    size_t i = 0;
    while (i < route.stops.size() && route.stops[i].offset_m + kPassedToleranceM < offset_m) ++i;
    return i;
}

}  // namespace

std::vector<StopBoard> BuildBoards(const Route& route,
                                   const std::vector<BusState>& buses,
                                   double min_speed_mps) {
    std::vector<StopBoard> boards;
    boards.reserve(route.stops.size());

    for (size_t s = 0; s < route.stops.size(); ++s) {
        const Stop& stop = route.stops[s];
        std::vector<Arrival> candidates;

        for (const BusState& bus : buses) {
            // (3) 운행을 마친 버스는 어떤 정류장에도 표시하지 않는다.
            //     순환노선은 종점 offset 이 한 바퀴 길이라서, 종점 도착 버스를 위치만 보고
            //     판단하면 "기점(0m)에서 곧 출발"로 잘못 보일 수 있다 → 상태 플래그로 구분.
            if (bus.finished_trip) continue;

            if (bus.waiting_at_origin) {
                // (4) 회차지 대기 버스: 시간 예측이 불가하므로 '대기'로만 표시한다
                candidates.push_back({bus.bus_id, -1, static_cast<int>(s), true});
                continue;
            }

            // (2) 이미 지나친 정류장이면 후보에서 제외
            if (stop.offset_m + kPassedToleranceM < bus.offset_m) continue;

            double remain_m = std::max(0.0, stop.offset_m - bus.offset_m);
            double speed = std::max(bus.speed_mps, min_speed_mps);
            int eta = static_cast<int>(std::lround(remain_m / speed));
            int stops_away = static_cast<int>(s) - static_cast<int>(FirstStopAhead(route, bus.offset_m));
            candidates.push_back({bus.bus_id, eta, std::max(0, stops_away), false});
        }

        // (1) 가까운 순서: 운행 중인 버스가 대기 버스보다 먼저, 그다음 ETA 오름차순
        std::sort(candidates.begin(), candidates.end(), [](const Arrival& a, const Arrival& b) {
            if (a.waiting != b.waiting) return !a.waiting;
            return a.eta_sec < b.eta_sec;
        });

        StopBoard board{stop.id, std::nullopt, std::nullopt};
        if (!candidates.empty()) board.first = candidates[0];
        if (candidates.size() > 1) board.second = candidates[1];
        boards.push_back(std::move(board));
    }
    return boards;
}

}  // namespace eta
