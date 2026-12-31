// 시즌 3 매치 발견 연출의 격돌 장면: 시간표, 자세, 카메라만 계산하는 순수 함수 모음 (그리기는 Season3Match.inl).
// 부딪치는 느낌은 시즌 1의 매치 발견 연출(RankedClash)을 따른다: 화면의 두 절반이 양쪽에서 날아와 톱니로 맞물린다. 두 아이콘은
// 평평한 땅 위를 일직선으로 달려와 부딪쳐, 두 얼굴 사이에 칼을 세워 맞댄 채 몸을 앞으로 숙이고 코앞에서 서로를 노려본다.
// 상대가 나를 밀어붙이면 내가 되밀어붙인다. 카메라는 흔들리지 않는다: 배경과 땅은 제자리에 있고, 두 사람과 두 편의 경계만 밀린다.
// 좌표는 두 절반이 맞붙는 자리를 원점으로 한 화면 단위이고, 회전은 cocos처럼 시계 방향이 +인 각도(도)다.
// side: -1 왼쪽(상대, 붉은 쪽), 1 오른쪽(나, 푸른 쪽).
#pragma once
#include <algorithm>
#include <cmath>

namespace versus::faceoff {
// 시간표 (인트로가 시작된 뒤의 초). 칼을 드는 곳까지는 시즌 2의 연출과 같다.
inline constexpr float kIn = 1.25f, kInTime = .1f; // 어두운 무대가 덮인다
inline constexpr float kStep = .3f, kTurn = .18f;  // 내가 오른쪽으로 물러서며 상대 쪽으로 돌아선다
inline constexpr float kRush = .34f, kLunge = .14f; // 두 절반이 날아오는 시간, 그 끝에 두 사람이 뛰어드는 시간
inline constexpr float kClash = 1.74f, kStop = .06f; // 충돌, 들이받은 자세로 멎어 있는 시간
inline constexpr float kTurnOver = .5f; // 밀리던 내가 되밀어붙이기 시작한다 (다시 움직인 뒤의 초)
inline constexpr float kDark = 3.14f;   // 암전이 시작된다 (그 뒤는 시즌 2와 같은 순서)
// 무대의 모양 (길이는 아이콘 배율이 kFull일 때 기준).
inline constexpr float kPi = 3.1415927f, kRadian = kPi / 180.f;
inline constexpr float kContact = .45f;            // 화면 높이에서 무대의 원점
inline constexpr float kIcon = 30.f, kFull = 2.4f; // 아이콘 한 변과 넓은 화면에서의 배율
inline constexpr float kFloor = -29.f;             // 땅의 높이
// 가운데에서 아이콘까지: 맞댔을 때, 날아올 때(자기 절반 위), 내가 기다릴 때.
inline constexpr float kClose = 47.f, kRide = 130.f, kWait = 172.f;
inline constexpr float kFront = 14.f; // 힘에 밀려 두 편의 경계가 옮겨지는 거리
// 앞으로 숙이는 각도: 달려들 때, 노려볼 때, 밀어붙이는 쪽이 더 숙이는(밀리는 쪽은 덜 숙이는) 각도.
inline constexpr float kDive = 21.f, kGlare = 11.f, kBear = 6.f;
inline constexpr float kTremble = .4f; // 맞대고 버티는 동안 떨리는 정도 (1이면 아이콘이 0.7, 0.6도, 칼이 1.4도)
// 칼: 길이, 그림에서 손잡이의 높이 비율, 뒤로 젖힌 자세와 맞댄 자세(아이콘에서 손잡이까지의 거리와 뒤로/앞으로 기운 각도).
inline constexpr float kLength = 88.f, kGripAt = .134f;
inline constexpr float kReadyX = 33.f, kReadyY = 7.f, kReadyTurn = 38.f, kWindUp = 24.f;
inline constexpr float kLockX = 33.f, kLockY = 20.f, kLockTurn = 24.f;
inline constexpr float kMine = 1.f;                // 내가 서는 쪽
inline constexpr float kTooth = 27.f, kBite = 5.f; // 맞물리는 톱니 하나의 높이와 깊이 (시즌 1의 카드와 같다)
// 라운지에서 내가 이미 들고 있던 칼 (시즌 2 연출의 자세): 아이콘에서 손잡이까지, 기울기, 길이. 그때의 화면 배율.
inline constexpr float kHeldX = -17.f, kHeldTurn = -10.f, kHeldLength = 40.8f, kHeldZoom = 2.f;

struct Vec {
    float x = 0.f, y = 0.f;
};
struct Pose {
    float x = 0.f, y = 0.f, rotation = 0.f, scale = 1.f;
};

inline float unit(float t) {
    return std::clamp(t, 0.f, 1.f);
}
inline float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
inline float cubicOut(float t) {
    t = 1.f - unit(t);
    return 1.f - t * t * t;
}
inline float smooth(float t) {
    t = unit(t);
    return t * t * (3.f - 2.f * t);
}

// 창 크기에 맞춘 무대 (좁은 화면에서는 아이콘과 거리를 함께 줄인다).
struct Stage {
    float width = 569.f, height = 320.f, scale = kFull;
    static Stage of(float width, float height) {
        return {width, height, kFull * std::clamp(width / 569.f, .8f, 1.06f) * height / 320.f};
    }
    float k() const { return scale / kFull; }
    float floor() const { return kFloor * k(); }
};

// 내가 물러서는 정도 (0~1).
inline float entered(float t) {
    return cubicOut((t - kIn) / kStep);
}
// 달려드는 정도: 충돌 time초 전에 0, 점점 빨라져 부딪치는 순간에 1.
inline float charge(float t, float time) {
    float const q = unit(1.f + (t - kClash) / time);
    return q * q;
}
// 두 절반이 가운데에서 떨어진 거리.
inline float apart(Stage const& stage, float t) {
    return (stage.width / 2.f + 20.f) * (1.f - charge(t, kRush));
}
// 부딪쳐 멎었다가 다시 움직이기 시작한 뒤의 시간.
inline float since(float t) {
    return std::max(0.f, t - kClash - kStop);
}
// 맞대고 버티는 동안의 떨림 (-kTremble~kTremble). phase로 서로 엇갈리게 떤다.
inline float strain(float t, float phase) {
    float const u = since(t);
    return kTremble * unit(u / .15f) * (.65f * std::sin(u * 83.f + phase) + .35f * std::sin(u * 131.f + 2.f * phase));
}
// 힘겨루기: 0은 팽팽함, 1은 상대가 나를 밀어붙임, -1은 내가 상대를 밀어붙임.
inline float press(float t) {
    float const u = since(t);
    return smooth((u - .1f) / .26f) - 2.2f * smooth((u - kTurnOver) / .16f) + .12f * unit(u / .3f) * std::sin(u * 9.f);
}
// 그 편이 밀어붙이는 정도 (밀리면 -).
inline float force(float side, float t) {
    return side == kMine ? -press(t) : press(t);
}
// 두 편의 경계가 힘에 밀려 옮겨진 거리.
inline float push(Stage const& stage, float t) {
    return kFront * press(t) * stage.k();
}
// 앞으로 숙인 각도: 달려들며 숙이고, 머리부터 들이받은 뒤에는 얼굴을 들이민다.
inline float lean(float side, float t) {
    if (t < kClash) return kDive * charge(t, kRush);
    float const u = since(t);
    return kGlare + kBear * force(side, t) + (kDive - kGlare) * std::exp(-14.f * u) * std::cos(22.f * u) +
           .6f * strain(t, side);
}
// 가로로 늘어나는 비율: 달려들 때 앞으로 늘어나고, 멎었다가 납작해지며 출렁인다. 맞댄 동안은 조금 눌려 있다.
inline float stretch(float t) {
    if (t < kClash) return .14f * charge(t, kLunge);
    float const u = since(t);
    return .14f * std::exp(-14.f * u) * std::cos(22.f * u) - .035f * unit(u / .2f);
}
// 아이콘의 좌우: 1이면 오른쪽, -1이면 왼쪽을 본다. 상대는 늘 나를 보고, 나는 물러서며 돌아선다.
inline float facing(float side, float t) {
    return side == kMine ? std::cos(kPi * smooth((t - kIn) / kTurn)) : 1.f;
}
// 아이콘의 자세 (발끝은 늘 땅에 닿아 있다). 상대는 자기 절반에 실려 화면 밖에서 날아온다. from이 있으면(나) 서 있던
// 자리(배율 fromScale)에서 물러섰다가 뛰어든다.
inline Pose fighter(Stage const& stage, float side, float t, Vec const* from = nullptr, float fromScale = kHeldZoom) {
    float const k = stage.k(), enter = entered(t), lunge = charge(t, kLunge), wide = stretch(t), bend = lean(side, t),
                kick = unit(since(t) / .2f);
    Pose pose{0.f, 0.f, -side * bend, stage.scale};
    float away = apart(stage, t) + mix(kRide, kClose, lunge) * k;
    if (from) {
        away = mix(mix(side * from->x, kWait * k, enter), kClose * k, lunge);
        pose.scale = mix(fromScale, stage.scale, enter);
    }
    pose.y = stage.floor() + kIcon / 2.f * pose.scale *
                                 ((1.f - wide) * std::cos(bend * kRadian) + (1.f + wide) * std::sin(bend * kRadian));
    if (from) pose.y = mix(from->y, pose.y, enter);
    pose.x = side * (away + (4.f * std::sin(kPi * kick) + .7f * strain(t, side)) * k) + push(stage, t);
    return pose;
}
// 칼의 자세 (좌표는 손잡이). 뒤로 젖혔다가 뛰어들면서 크게 휘둘러, 두 얼굴 사이에서 상대의 칼과 맞댄다. 밀어붙이는 쪽의
// 칼은 상대 얼굴 쪽으로 넘어가고, 밀리는 쪽의 칼은 선다. 내 칼은 라운지에서 들고 있던 자리, 기울기, 크기에서 이어진다.
inline Pose sword(Stage const& stage, float side, float t, Pose const& body) {
    float const k = body.scale / kFull, enter = entered(t), lunge = charge(t, kLunge), u = since(t);
    Vec ready{-side * kReadyX * k, -kReadyY * k};
    float turn = side * (kReadyTurn + kWindUp * smooth((t - kClash + kRush) / (kRush - kLunge))), size = 1.f;
    if (side == kMine) {
        ready = {mix(kHeldX * body.scale, ready.x, enter), mix(0.f, ready.y, enter)};
        turn = mix(kHeldTurn, turn, smooth((t - kIn) / kStep));
        size = mix(kHeldLength * body.scale / (kLength * stage.k()), 1.f, enter);
    }
    float const lock = -side * (kLockTurn + 9.f * force(side, t) + 5.f * std::exp(-12.f * u) * std::sin(u * 30.f));
    return {body.x + mix(ready.x, -side * kLockX * k, lunge), body.y + mix(ready.y, -kLockY * k, lunge),
            mix(turn, lock, lunge) + 1.4f * strain(t, 2.f + side), size};
}
// 두 칼이 엇갈리는 자리 (left는 상대의 칼, right는 내 칼).
inline Vec crossing(Pose const& left, Pose const& right) {
    float const a = std::tan(left.rotation * kRadian), b = std::tan(-right.rotation * kRadian),
                rise = (right.x - left.x) / std::max(.1f, a + b);
    return {left.x + rise * a, (left.y + right.y) / 2.f + rise};
}

// 카메라: 확대 배율과 높이. 부딪쳐도 흔들리지 않는다: 노려보는 동안 천천히 다가가다가 암전과 함께 조금 더 다가간다.
struct Camera {
    float zoom = 1.f, y = 0.f;
};
inline Camera camera(Stage const& stage, float t) {
    float const zoom = 1.3f - .3f * smooth((t - kIn) / .36f) + .18f * smooth((t - kClash) / (kDark - kClash)) +
                       .25f * smooth((t - kDark) / .36f);
    return {zoom, (1.f - zoom) * 15.f * stage.k()}; // (다가갈수록 두 얼굴의 높이가 화면 가운데로 온다)
}
}
