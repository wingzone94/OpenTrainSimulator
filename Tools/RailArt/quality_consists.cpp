// Body modules only. Dump the actual role selection for independent
// diagnostics.
#include "BranchMeets.h"
#include "PassingStock.h"
#include <iostream>
#include <set>
#include <string>
using namespace ot;
int main() {
  namespace ex = game::expansion;
  for (const auto &d : ex::Drivers) {
    std::cout << "drive-" << d.code << "\t" << d.name;
    for (int i = 0; i < d.cars; i++) {
      data::PhysicalCar car;
      car.series = d.series;
      car.unitNumber = i + 1;
      auto c = game::carLayout(car);
      const std::string key = d.mesh;
      bool joint = false;
      if (d.series == data::TrainSeries::Odakyu60000) {
        const auto body = ex::m600Body(i, true);
        joint = body.joint;
        c.collector = body.collector;
      }
      const auto role = key=="W321" && c.collector && i==d.cars-1 ? "RearPan"
                        : key=="W285" && i>0 && i<6 ? ex::sunriseCoach(i,false)
                        : i == 0            ? "End"
                        : i == d.cars - 1 ? "Rear"
                        : joint           ? "Idle"
                        : c.collector && c.reserve && key=="KE5" ? "PanSpare"
                        : c.collector     ? "Pan"
                                          : "Mid";
      std::cout << "\t";
      if (c.green()) {
        const bool four = c.kind == game::CarKind::Green4;
        if (game::tokaidoGreen(c.branch))
          std::cout << "R113_" << key << "Green" << (four ? 4 : 5);
        else
          std::cout << "R113_"
                    << (four ? "SDeck"
                        : d.series == data::TrainSeries::Series211_3000
                            ? "MFlat"
                            : "SFlat");
      } else if (d.series == data::TrainSeries::Odakyu3000)
        std::cout << "Od3000_" << role;
      else
        std::cout << "RSO_B3" << key << "_" << role;
    }
    std::cout << "\n";
  }
  std::set<std::string> seen;
  for (const auto &train : ex::Traffic) {
    using P = ex::Passing;
    std::string key = train.mesh(P::Front);
    std::string name = key;
    if (train.model < ex::StockCount) {
      key = ex::Drivers[train.model].code;
      name = ex::Drivers[train.model].name;
    }
    if (auto *freight = ex::goods(train.model))
      key += "-" + std::string(freight->wagon);
    if (train.m600())
      key += train.route == ex::Route::OdakyuUp ? "-up" : "-down";
    if (!seen.insert(key).second)
      continue;
    std::cout << "branch-" << key << "\t" << name;
    for (int i = 0; i < train.cars(); i++) {
      auto part = train.part(i);
      const char *roles[] = {train.powered321Cab()?"EndPan":"End", "Mid",    "Pan",    "Rear", train.doubleDeckRole(), "",
                             "",    "Green4", "Green5", "",     "Idle", train.extraPowerRole()};
      static_assert(std::size(roles)==P::Pieces,"opposing body role count");
      if (train.model == ex::stock(data::TrainSeries::Odakyu3000)) {
        std::cout << "\tOd3000_" << roles[part];
        continue;
      }
      if (train.greens(i))
        std::cout << "\tR113_" << train.mesh() << roles[part];
      else
        std::cout << "\t" << train.maker() << train.mesh(part) << "_"
                  << roles[part];
    }
    std::cout << "\n";
  }
  using namespace traffic;
  for (int id = 0; id < Count; id++) {
    const auto &type = Types[id];
    std::cout << "meet-" << type.id << "\t" << type.name;
    for (int j = 0; j < type.count; j++) {
      if (const auto *model = newer(id)) {
        auto part = piece(id, j, false);
        if (part >= PGreen4)
          std::cout << "\tR113_" << model->mesh << PieceNames[part];
        else
          std::cout << "\tRSO_B3" << model->mesh << "_" << PieceNames[part];
      } else
        std::cout << "\tOpp" << type.id << "_" << Portions[shell(id, j, false)];
    }
    std::cout << "\n";
  }
}
