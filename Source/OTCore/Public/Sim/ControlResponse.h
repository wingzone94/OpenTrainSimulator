#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>

namespace ot::sim {
// Jerk-limited effort between the master controller and the wheels. The times
// are game values for a full 0-to-1 change, not measured data for any type.
// Linear ramps settle exactly, so replays never depend on a decaying tail.
struct ControlResponse {
	double powerRiseS = 1.5;
	double powerFallS = .6;
	double brakeRiseS = .9;
	double brakeFallS = .7;

	static ControlResponse of(data::TrainSeries series) {
		using data::TrainSeries;
		switch (series) {
		// Electro-pneumatic straight air brake and stepped resistor control.
		case TrainSeries::Series113:
		case TrainSeries::Series113_Okayama:
		case TrainSeries::Series115_Okayama:
		case TrainSeries::Series115_Shinano:
		case TrainSeries::Series115_Nagano:
		case TrainSeries::Series115_Shonan:
		case TrainSeries::Series113_Shonan:
		case TrainSeries::Series185:
		case TrainSeries::Series103_Tsurumi:
		case TrainSeries::Series101_Nambu:
		case TrainSeries::Series113_Kansai:
		case TrainSeries::Series189: return {2.1,.5,1.5,1.3};
		// Electrically commanded brake, resistor or field-chopper traction.
		case TrainSeries::Series211_5000:
		case TrainSeries::Series211_3000:
		case TrainSeries::Series215:
		case TrainSeries::Series311:
		case TrainSeries::Series205_Yamanote:
		case TrainSeries::Series201:
		case TrainSeries::Series205_1100:
		case TrainSeries::Series205_1000:
		case TrainSeries::Series211_Nagano:
		case TrainSeries::Series221:
		case TrainSeries::SeriesHOT7000:
		case TrainSeries::SeriesKiHa11_300:
		case TrainSeries::Series205_Yokohama: return {1.8,.5,1.1,.9};
		default: return {};
		}
	}
	static double approach(double now, double goal, double riseS, double fallS, double dt) {
		return goal > now ? std::min(goal, now + dt / riseS) : std::max(goal, now - dt / fallS);
	}
};
} // namespace ot::sim
