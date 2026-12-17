// arrival_eta.h
// 버스 위치로 정류장별 도착예정 정보를 계산하는 예시 (C++17, 표준 라이브러리만 사용).
//
// 실무에서 다룬 BIS 가공서버의 "핵심 아이디어"만 일반화해 새로 작성한 코드다. 회사 코드가 아니다.
// 다음 현장 이슈를 코드로 표현한다.
//   1) 같은 노선 버스 두 대가 다가올 때 앞차/뒤차를 따로 표기
//   2) 이미 지나친 정류장에 도착정보가 남지 않도록 처리
//   3) 순환노선에서 종점(=기점) 도착 버스를 "출발 전"으로 오인하지 않도록 처리
//   4) 기점 회차지에서 출발 대기 중인 버스를 "대기"로 표시
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace eta {

// 노선 위 정류장 하나. offset_m 은 기점부터의 누적 거리(미터)
struct Stop {
    std::string id;
    double offset_m = 0.0;
};

// 노선 정의. 순환노선은 마지막 정류장이 기점과 같은 장소다(마지막 offset = 한 바퀴 길이)
struct Route {
    std::string id;
    std::vector<Stop> stops;   // offset 오름차순
    bool circular = false;
};

// 버스 한 대의 현재 상태
struct BusState {
    std::string bus_id;
    double offset_m = 0.0;          // 노선상 현재 위치 (기점부터 누적 거리)
    double speed_mps = 0.0;         // 최근 구간 평균 속도
    bool waiting_at_origin = false; // 기점 회차지에서 출발 대기 중
    bool finished_trip = false;     // 이번 운행을 종점에서 마침 (순환노선 종점 도착 포함)
};

// 정류장 하나에 표시할 버스 한 대의 정보
struct Arrival {
    std::string bus_id;
    int eta_sec = 0;          // 도착까지 남은 초 (대기 버스는 -1)
    int stops_away = 0;       // 몇 정류장 전인지
    bool waiting = false;     // 회차지 대기 표시
};

// 정류장 하나의 안내 정보: 가장 가까운 버스(앞차)와 그다음 버스(뒤차)
struct StopBoard {
    std::string stop_id;
    std::optional<Arrival> first;
    std::optional<Arrival> second;
};

// 노선의 모든 정류장에 대한 안내 정보를 계산한다.
// min_speed_mps 보다 느린 속도는 정체/정차로 보고 min_speed_mps 로 바꿔 ETA 가 무한대로 가지 않게 한다.
std::vector<StopBoard> BuildBoards(const Route& route,
                                   const std::vector<BusState>& buses,
                                   double min_speed_mps = 2.0);

}  // namespace eta
