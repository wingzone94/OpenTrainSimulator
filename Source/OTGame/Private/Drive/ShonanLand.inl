namespace shonan_scene {
struct StripCover {
    std::string data;
    Surrounding region;
    explicit StripCover(const Corridor& c):data(size_t(c.length()/25)*5,'.'),region{c.key,nullptr,c.length()/25}{
        const bool back=reverse(c.route);
        for(const auto& s:spans(c)){
            for(int m=s.start;m<s.end;m+=25){
                const int x=back?s.end-m-25:m-s.start;
                const size_t j=size_t(m/25)*5;
                for(int i=0;i<4;++i)data[j+i]=side(s,x,back?(i^2):i);
                if(s.feature!='t' && m>=s.centre-s.half && m<s.centre+s.half)data[j+4]=s.feature;
            }
        }
        region.bands=data.c_str();
    }
};
inline const Surrounding& fields(Route r){
    static const StripCover one(*game::expansion::get(Route::ShonanTakasakiOdawara));
    static const StripCover two(*game::expansion::get(Route::ShonanOdawaraTakasaki));
    static const StripCover three(*game::expansion::get(Route::ShonanUtsunomiyaZushi));
    static const StripCover four(*game::expansion::get(Route::ShonanZushiUtsunomiya));
    return (r==Route::ShonanTakasakiOdawara?one:r==Route::ShonanOdawaraTakasaki?two:r==Route::ShonanUtsunomiyaZushi?three:four).region;
}
} // namespace shonan_scene
