// Preserve all path vertices, original calls and replay indices. Only the
// appended game services have new calls. All times below are simulation offsets.
inline constexpr bool sotetsuLimited(std::string_view p){
    return p=="so_ltd" || p=="so_ltd_rapid";
}
inline constexpr bool saikyoRapid(std::string_view p){
    return p=="so_ltd_rapid" || p=="so_local_rapid";
}
template<size_t N>
inline constexpr std::array<Stop,N> connectionCalls(const Stop (&base)[N],bool fast,bool rapid){
    std::array<Stop,N> calls{};
    int saved=0;
    bool onSotetsu=true;
    for(size_t i=0;i<N;++i){
        auto t=base[i];
        const std::string_view id=t.id;
        if(id=="sk_hazawa")onSotetsu=false;
        if(i && i+1<N && fast && onSotetsu && id!="sk_yamato" && id!="sk_izumino" &&
           id!="sk_futamatagawa" && id!="sk_nishiya"){
            if(t.arrive>=0)saved+=t.depart-t.arrive+15;
            t.arrive=t.depart=-1;
        }else if(rapid && id=="sk_todakoen" && t.arrive<0){
            // The older trial skips this station. Add a call inside that gap.
            int l=int(i)-1,r=int(i)+1;
            while(l>0 && base[l].depart<0)--l;
            while(r<int(N)-1 && base[r].arrive<0)++r;
            t.arrive=base[l].depart+(base[r].arrive-base[l].depart)*(t.m-base[l].m)/(base[r].m-base[l].m);
            t.depart=t.arrive+30;
            t.arrive-=saved;t.depart-=saved;
            saved-=60;
        }else if(t.arrive>=0){t.arrive-=saved;t.depart-=saved;}
        calls[i]=t;
    }
    return calls;
}
inline constexpr auto LtdEo=connectionCalls(EbinaOgawaStops,true,false);
inline constexpr auto LtdYo=connectionCalls(ShonanOgawaStops,true,false);
inline constexpr auto LtdEk=connectionCalls(EbinaKawagoeStops,true,true);
inline constexpr auto LtdYk=connectionCalls(ShonanKawagoeStops,true,true);
inline constexpr auto RapidEk=connectionCalls(EbinaKawagoeStops,false,true);
inline constexpr auto RapidYk=connectionCalls(ShonanKawagoeStops,false,true);
inline const Stop* connectionPattern(const Working& w){
    const std::string_view p=w.pattern;
    if(p=="so_ltd" && w.route==Route::EbinaOgawa)return LtdEo.data();
    if(p=="so_ltd" && w.route==Route::ShonanOgawa)return LtdYo.data();
    if(saikyoRapid(p) && w.route==Route::EbinaKawagoe)return sotetsuLimited(p)?LtdEk.data():RapidEk.data();
    if(saikyoRapid(p) && w.route==Route::ShonanKawagoe)return sotetsuLimited(p)?LtdYk.data():RapidYk.data();
    return nullptr;
}

// callIndex advances on an established stop and stays there until the next stop.
inline const char* connectionClass(Route route,std::string_view pattern,
                                   const data::Service& service,std::size_t callIndex){
    const bool jr=sotokyuJr(route);
    const char* label=sotetsuLimited(pattern)?"特急":"各駅停車";
    for(std::size_t i=0;i<=callIndex && i<service.calls.size();++i){
        const auto& node=service.calls[i].nodeId;
        if(!jr && node=="sk_shinyokohama")label="急行";
        if(jr && (node=="sk_hazawa" || node=="sk_omiya"))label="各駅停車";
        if(jr && node=="sk_osaki" && saikyoRapid(pattern))label="快速";
    }
    return label;
}
