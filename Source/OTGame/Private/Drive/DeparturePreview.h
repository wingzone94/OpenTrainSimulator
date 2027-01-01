#pragma once

namespace ot::game {
// Relative to the leading coupler in cm. Keep the face above the departure
// card (or its extra practice button), with a visible length of the flank.
struct DeparturePreview {
    float back,side,height,yaw,pitch,fov;
    static constexpr DeparturePreview frame(bool practice,float roofCm) {
        // High-voltage equipment on a powered cab may reach 5 m above rail.
        const float angle=roofCm>430.f?56.5f:51.f;
        return practice ? DeparturePreview{1980.f,1500.f,319.f,19.9f,10.95f,angle}
                        : DeparturePreview{1745.f,1310.f,319.f,20.5f,9.65f,angle};
    }
};
}
