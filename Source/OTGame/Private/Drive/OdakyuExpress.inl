// Game-only stopping pattern over the existing four corridors. Keep every
// vertex and both junction dwell times. Reclaim only skipped station dwell.
template<std::size_t N>
constexpr auto odakyuTrialStops(const Stop (&local)[N]){
    std::array<Stop,N> stops{};
    int saved=0;
    for(std::size_t i=0;i<N;++i){
        auto& s=stops[i];
        s=local[i];
        const std::string_view name=s.name;
        if(i==0 || i+1==N || name=="代々木上原" || name=="下北沢" || name=="経堂" ||
           name=="成城学園前" || name=="登戸" || name=="向ヶ丘遊園" || name=="新百合ヶ丘" ||
           name=="町田" || name=="相模大野" || name=="中央林間" || name=="大和" ||
           name=="湘南台" || name=="藤沢" || name=="本鵠沼" || name=="鵠沼海岸" ||
           name=="栗平" || name=="小田急永山" || name=="小田急多摩センター"){
            s.arrive-=saved;
            s.depart-=saved;
        }else{
            saved+=s.depart-s.arrive;
            s.arrive=s.depart=-1;
        }
    }
    return stops;
}
inline constexpr auto TrialShinjukuSea=odakyuTrialStops(ShinjukuSeaStops);
inline constexpr auto TrialSeaShinjuku=odakyuTrialStops(SeaShinjukuStops);
inline constexpr auto TrialShinjukuTama=odakyuTrialStops(ShinjukuTamaStops);
inline constexpr auto TrialTamaShinjuku=odakyuTrialStops(TamaShinjukuStops);
