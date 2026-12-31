// Generate once for each independently selectable game corridor. Angle and
// level ease to zero at the station approaches, including reverse workings.
namespace shonan_scene {
struct Landscape {
    std::vector<SectionMark> samples;
    std::vector<RegionBore> tunnels;
    explicit Landscape(const Corridor& c):samples(c.length()/25+1){
        const bool back=reverse(c.route);
        for(const auto& s:spans(c)){
            if(s.feature=='t')tunnels.push_back({double(s.centre-s.half),double(s.centre+s.half),"架空区間のトンネル"});
            const int run=s.end-s.start-800;
            const double turn=(s.key&1?1.:-1.)*std::min(19000.,std::max(0,run)*8.);
            const double climb=(s.key&2?1.:-1.)*std::min(21000.,std::max(0,run)*2.5);
            for(int m=s.start;m<=s.end;m+=25){
                const int x=back?s.end-m:m-s.start;
                const double t=run>0?std::clamp(double(x-400)/run,0.,1.):0.;
                const double wave=std::sin(3.141592653589793*t);
                const double arc=wave*wave;
                const double bank=s.urban?9.:s.feature=='t'?210.:65.;
                const int a=int(bank*arc),b=int(bank*arc*(.7+.25*std::cos(6.283185307179586*t)));
                samples[m/25]={int(turn*arc*std::cos(3.141592653589793*t)),int(climb*arc),back?b:a,back?a:b};
            }
        }
    }
};
inline const Landscape& landscape(Route r){
    static const Landscape one(*game::expansion::get(Route::ShonanTakasakiOdawara));
    static const Landscape two(*game::expansion::get(Route::ShonanOdawaraTakasaki));
    static const Landscape three(*game::expansion::get(Route::ShonanUtsunomiyaZushi));
    static const Landscape four(*game::expansion::get(Route::ShonanZushiUtsunomiya));
    return r==Route::ShonanTakasakiOdawara?one:r==Route::ShonanOdawaraTakasaki?two:r==Route::ShonanUtsunomiyaZushi?three:four;
}
} // namespace shonan_scene
