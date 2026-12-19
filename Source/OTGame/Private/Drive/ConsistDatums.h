#pragma once
#include "CarLayout.h"
#include <vector>
#include <cmath>

namespace ot::game {
// Visual positions are relative to the leading coupling plane. Old replays,
// stopping logic and coupling transactions retain their physical odometer.
struct RenderCar {
    CarLayout layout;
    float nose,centre,tail;
    float halfBase() const {return layout.geometry().bogieCentres*.5f;}
    float door(int number) const {
        return centre+(layout.reverse?-1.f:1.f)*layout.geometry().doors[number];
    }
};
inline std::vector<RenderCar> renderConsist(const std::vector<data::PhysicalCar>& cars) {
    std::vector<RenderCar> result;
    result.reserve(cars.size());
    float next=0;
    for(const auto& car:cars) {
        const auto shape=carLayout(car);
        const float pitch=shape.geometry().pitch;
        result.push_back({shape,next,next-pitch*.5f,next-pitch});
        next-=pitch;
    }
    return result;
}
// 195 metres of usable platform between the two tunnel mouths. This
// shared interval also protects the trailing part of fictional 15-car runs.
inline constexpr float tauraBegin=-220.f, tauraEnd=-25.f;
inline bool tauraHasPlatform(float doorCentre,float halfOpening) {
    return doorCentre-halfOpening>=tauraBegin && doorCentre+halfOpening<=tauraEnd;
}
} // namespace ot::game
