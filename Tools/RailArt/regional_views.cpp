// Emit only CPU inspection streams for cloud_views.py. No game files are changed.
#include "RegionalBody.h"
#include <fstream>
#include <string>

namespace art = ot::game::regional;
namespace ex = ot::game::expansion;

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    for (const char* key : {"HK100","HK681","HK683","OT120","OT52","OT127","KB75",
                            "HR413","HR415","HR475","HR485","HR489","HR81"}) {
        const auto model = art::identify(key);
        int index = 0;
        while (index < ex::StockCount && std::string_view(ex::Drivers[index].mesh) != key) ++index;
        if (index == ex::StockCount || model == art::Model::None) return 3;
        for (std::string_view role : {"End", "Pan", "EndPan", "Mid"}) {
            if (role == "Pan" && !(art::express(model) || art::jnr(model) || art::limited(model))) continue;
            if (role == "EndPan" && model != art::Model::Alpine127) continue;
            if (role == "Mid" && model != art::Model::Sleeper81) continue;
            const auto& geometry = ot::game::BranchGeometry[index][role == "Pan" || role == "Mid"];
            art::Car car(model, geometry);
            car.build(role);
            std::ofstream out(std::string(argv[1]) + "/" + key + "_" + std::string(role) + ".bin",
                              std::ios::binary);
            for (size_t m = 0; m < car.triangles.size(); ++m) {
                const auto& data = car.triangles[m];
                const auto rgb = car.paint[m].rgb;
                if (data.size() % 18) return 4;
                for (size_t i = 0; i < data.size(); i += 6) {
                    const float vertex[] = {data[i] * .001f, data[i+1] * .001f, data[i+2] * .001f,
                                            data[i+3] / 32767.f, data[i+4] / 32767.f, data[i+5] / 32767.f,
                                            float(rgb >> 16), float((rgb >> 8) & 255), float(rgb & 255)};
                    out.write(reinterpret_cast<const char*>(vertex), sizeof vertex);
                }
            }
            out.close();
            if (!out) return 5;
        }
    }
}
