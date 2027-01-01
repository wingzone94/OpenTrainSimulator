#pragma once
#include "BranchServices.h"
#include "SkyLicense.h"
#include "Data/OTDataValidator.h"
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace ot::game {
// The display destination may be beyond the last drivable station.
inline const char* passengerClass(int slot,const std::string& id,std::string_view serviceClass) {
    if(id=="svc_b3_x2_through" || id=="svc_b3_x3_through" ||
       id=="svc_b3_x4_through" || id=="svc_b3_x5_through")return "架空運転";
    if(slot>=sotetsu::First && sotetsu::active(id))return sotetsu::Types[sotetsu::kindOf(slot)];
    if(const auto* run=expansion::working(id)){
        if(expansion::pilot(run->route))return run->pattern;
        if(run->route==expansion::Route::Negishi)return "各駅停車";
        if(run->route==expansion::Route::Airport)return "快速";
        if(expansion::sotokyu(run->route))return expansion::sotetsuLimited(run->pattern)?"特急":"各駅停車";
        if(expansion::freight(run->route))return "各駅停車";
        if(expansion::shonanTrialRoute(run->route) || expansion::city(run->route))return expansion::cityClass(*run);
        if(expansion::tokaido(run->route) || expansion::kosei(run->route))return expansion::tokaidoClass(*run);
        return expansion::express(*run)?"特急":"普通";
    }
    if(hapi::active(id))return slot==hapi::Rapid?"快速":"普通";
    if(serviceClass=="local_yokosuka")return "各駅停車";
    return serviceClass=="yokosuka_sobu_rapid" || serviceClass.substr(0,6)=="rapid_"?"快速":"普通";
}
// Slot is the existing Switch() / replay bundle index. This is the menu order
// only. Train, stop and journey time fields are read from the validated pack.
struct Departure {
    int slot=-1,series=0,cars=0,stops=0,seconds=0;
    bool mixed=false;
    int departure=0;
    std::string serviceId,origin,end,node,serviceClass;
    std::vector<std::string> calls; // station names in order
    std::vector<int> times; // departure at each, the arrival at the last
    std::vector<data::PhysicalCar> stock; // the cars from the leading cab back
    const char* kind()const{return passengerClass(slot,serviceId,serviceClass);}
    const char* destination()const{
        const auto* run=expansion::working(serviceId);
        return run?run->destination:end.c_str();
    }
    const char* corridor() const {
        if(expansion::shonanTrial(serviceId))return "湘南新宿ライン";
        if(node=="narita_airport")return "横須賀線・総武快速線・成田線";
        if (const auto* c=expansion::serviceInfo(serviceId))return c->name;
        if (hapi::active(serviceId))return "ハピラインふくい";
        if (sotetsu::active(serviceId))return "相鉄本線";
        if (node=="chiba")return "総武快速";
        if (node=="kashima_jingu")return "鹿島線";
        if (node=="kimitsu" || node=="tateyama")return "内房線";
        if (node=="kurihama")return "横須賀線";
        if (node=="ofuna" || node=="zushi" || node=="tokyo")return "横須賀線";
        return "外房線";
    }
};
struct DepartureBoard {
    enum class Page { Drive, Title, Routes, Showroom };
    // The title: one or two wide cards, then two by two tiles.
    enum class Entry { Resume, Routes, Showroom, Coupling, Sounds, Settings };
    static constexpr int cardsTop=218,wideHeight=76,wideStep=84,tileStep=216,tileWidth=208,tileHeight=88,tileRow=96;
    // Four steps from left to right: the company, its lines, the trains of one
    // line, and the route map on which the start station is pointed at. The two
    // columns move on with the cursor, so a step always shows the next one. The
    // card with the weather and the start button stays on the right.
    enum class Pane { Companies, Lines, Trains, Stations };
    enum class Zone { None, Crumb, Area, Line, Train, Weather, Start, Back, Earlier, Later, Station };
    struct Hit { Zone zone=Zone::None; int index=-1; };
    enum RouteGroup { East, BosoUchi, BosoSoto, Kashima, Abiko, Sagami, SotokyuTokyu, ToyokoMain, MeguroMain, SaikyoSotetsu,
        Takasaki, Usui, Shinano, Myoko, Shinetsu, Gotenba, Fukui, Uno,
        TokaidoEast, TokaidoShizuoka, TokaidoNagoya, TokaidoSanyo, SagamiJr, TsurumiLine,
        KoseiJr, YamatojiJr, Johoku,
        Keihin, Yamanote, YokohamaJr, ChuoRapidJr, ChuoMain, ShinonoiJr, ChuoWestJr, OmeJr, ChuoSobu, TozaiToyo, NambuJr,
        OdakyuMain, OdakyuEno, OdakyuTama, ChiyodaLocal, JobanRapid, ShonanLiner, ShonanCommuter, TrialGroup0, TrialGroup1, TrialGroup2, TrialGroup3, TrialGroup4, TrialGroup5, TrialGroup6, Groups };
    // Rows of companies[]. A line worked by several is listed under each of them.
    enum Company { AllLines, JrEast, JrCentral, JrWest, OdakyuCo, MetroCo, SotetsuCo, TokyuCo, ShinanoCo, EchigoCo, FukuiCo, JohokuCo, HokuhokuCo, Areas };
    struct LineInfo { const char* name; const char* span; unsigned companies; unsigned rgb; };
    inline static constexpr LineInfo info[Groups]={
        {"横須賀線・総武快速線","久里浜・逗子 ⇔ 東京・千葉・成田空港",1u<<JrEast,0x1069b4},
        {"内房線直通","横須賀線 ⇔ 君津・館山",1u<<JrEast,0x00a0d2},
        {"外房線直通","横須賀線 ⇔ 上総一ノ宮・大原・勝浦",1u<<JrEast,0xdb4028},
        {"鹿島線直通","横須賀線 ⇔ 鹿島神宮",1u<<JrEast,0xb06a34},
        {"成田線　我孫子支線","我孫子 → 成田",1u<<JrEast,0x36ae6c},
        {"相鉄本線","海老名 ⇔ 横浜",1u<<SotetsuCo,0x2b5fa8},
        {"相鉄・東急直通線","海老名・湘南台 → 小川町",1u<<SotetsuCo|1u<<TokyuCo,0xd8345f},
        {"東急東横線・みなとみらい線","渋谷 ⇔ 元町・中華街／桜木町（廃線）",1u<<TokyuCo,0xda2f4a},
        {"東急目黒線","目黒 ⇔ 日吉",1u<<TokyuCo,0x009cd2},
        {"埼京線・相鉄・JR直通線","海老名・湘南台 → 川越／新宿 → 藤沢",1u<<JrEast|1u<<SotetsuCo,0x12a07f},
        {"高崎線","上野 → 高崎",1u<<JrEast,0xee7b1a},
        {"信越本線","高崎 → 軽井沢",1u<<JrEast,0x7d9a3a},
        {"信越本線（しなの鉄道線）","軽井沢 → 長野",1u<<ShinanoCo,0xc3383b},
        {"信越本線（えちごトキめき鉄道線）","長野 → 直江津",1u<<ShinanoCo|1u<<EchigoCo,0x3a6fc0},
        {"特急あさま","上野 → 直江津",1u<<JrEast|1u<<ShinanoCo|1u<<EchigoCo,0xb0893a},
        {"御殿場線","国府津 → 沼津",1u<<JrCentral,0xef6b20},
        {"ハピラインふくい","敦賀 → 福井・大聖寺",1u<<FukuiCo,0xd65a8c},
        {"宇野みなと線","岡山 ⇔ 宇野",1u<<JrWest,0x45b9d7},
        {"東海道線","東京 → 熱海",1u<<JrEast,0xf28c1e},
        {"東海道線（静岡）","熱海 → 浜松",1u<<JrCentral,0xf28c1e},
        {"東海道線（名古屋）","浜松 → 米原",1u<<JrCentral,0xf28c1e},
        {"東海道線・山陽線","大垣 → 米原 → 姫路 → 岡山 → 広島 → 下関",1u<<JrCentral|1u<<JrWest,0x2a6fc4},
        {"相模線","茅ケ崎 → 橋本・八王子",1u<<JrEast,0x009793},
        {"鶴見線","鶴見 → 扇町・海芝浦",1u<<JrEast,0xd9b300},
        {"湖西線","京都 → 近江塩津",1u<<JrWest,0x2aa6c9},
        {"大和路線（関西本線）","加茂 ⇔ 奈良 ⇔ 天王寺 ⇔ JR難波",1u<<JrWest,0x2f9e54},
        {"城北線","勝川 → 枇杷島",1u<<JohokuCo,0xe8741e},
        {"京浜東北線・根岸線","大宮 ⇔ 横浜 ⇔ 大船",1u<<JrEast,0x00a7e3},
        {"山手線","外回り・内回り",1u<<JrEast,0x8fc31f},
        {"横浜線","東神奈川 → 八王子",1u<<JrEast,0x7fc342},
        {"中央線快速","東京 ⇔ 高尾 ⇔ 大月",1u<<JrEast,0xf15a22},
        {"中央本線（中央東線）","東京・高尾 → 松本",1u<<JrEast,0x2a5caa},
        {"篠ノ井線","塩尻 → 長野",1u<<JrEast,0xc46a1b},
        {"中央西線","名古屋 → 塩尻",1u<<JrCentral,0xe8741e},
        {"青梅線","立川 → 奥多摩",1u<<JrEast,0xf15a22},
        {"中央・総武線（各駅停車）","三鷹 → 千葉",1u<<JrEast,0xffd400},
        {"東西線","三鷹 → 西船橋 → 津田沼・東葉勝田台",1u<<JrEast|1u<<MetroCo,0x009bbf},
        {"南武線（浜川崎支線）","尻手 → 浜川崎",1u<<JrEast,0xffd400},
        {"小田急小田原線","新宿 ⇔ 小田原・藤沢・片瀬江ノ島・唐木田",1u<<OdakyuCo,0x1f7fcd},
        {"小田急江ノ島線","新宿 ⇔ 藤沢 ⇔ 片瀬江ノ島",1u<<OdakyuCo,0x1f7fcd},
        {"小田急多摩線","新宿 ⇔ 唐木田",1u<<OdakyuCo,0x1f7fcd},
        {"千代田線・常磐線各駅停車","取手 ⇔ 代々木上原（架空直通あり）",1u<<OdakyuCo|1u<<MetroCo|1u<<JrEast,0x00a650},
        {"常磐線快速","上野 ⇔ 取手",1u<<JrEast,0x00b48d},
        {"特急湘南・湘南ライナー","新宿・東京 ⇔ 小田原",1u<<JrEast,0xf28c1e},
        {"湘南新宿ライン","高崎 ⇔ 小田原・宇都宮 ⇔ 逗子",1u<<JrEast,0xe35730},
        {"京葉線","東京 ⇔ 蘇我・勝浦・成東",1u<<JrEast,0xc62746},
        {"武蔵野線","府中本町 ⇔ 西船橋・東京 ／ 八王子 ⇔ 大宮",1u<<JrEast,0xf15a22},
        {"関西本線","名古屋 ⇔ 亀山 ⇔ 加茂",1u<<JrCentral|1u<<JrWest,0x5a9950},
        {"高山本線（試走）","名古屋・岐阜 ⇔ 高山 ⇔ 富山",1u<<JrCentral|1u<<JrWest,0xe8741e},
        {"旧北陸本線（架空直通）","米原 ⇔ 金沢 ⇔ 直江津",1u<<JrWest|1u<<FukuiCo|1u<<EchigoCo,0x2875bb},
        {"ほくほく線","越後湯沢 ⇔ 犀潟 ⇔ 直江津 ⇔ 金沢",1u<<HokuhokuCo|1u<<JrEast|1u<<JrWest,0x7a96c5},
        {"大糸線","松本 ⇔ 南小谷 ⇔ 糸魚川",1u<<JrEast|1u<<JrWest,0x8d77c6}};
    struct CompanyInfo { const char* name; const char* note; unsigned rgb; };
    inline static constexpr CompanyInfo companies[]={
        {"すべての会社","路線をまとめて見る",0x8fa3b5},{"JR東日本","首都圏・中央本線・信越",0x1f9d49},{"JR東海","静岡・名古屋・御殿場線",0xf77f00},
        {"JR西日本","京阪神・山陽・湖西線",0x0072ba},{"小田急電鉄","小田原線・江ノ島線・多摩線",0x1f7fcd},{"東京メトロ","千代田線・東西線（東葉高速線直通）",0x00a3d9},
        {"相模鉄道","本線・都心直通",0x22418f},{"東急電鉄","新横浜線・東横線・目黒線方面",0xe60012},
        {"しなの鉄道","軽井沢・長野・妙高高原",0xc3383b},{"えちごトキめき鉄道","妙高高原・直江津",0x3a6fc0},{"ハピラインふくい","敦賀・福井・大聖寺",0xd65a8c},
        {"東海交通事業","城北線",0xe8741e},{"北越急行","ほくほく線・はくたか",0x7a96c5}};
    static_assert(std::size(companies)==Areas,"a name for each company");
    static constexpr int Crumbs=4;
    static constexpr float crumbWidth(){return 155.f;}
    // Canvas and pointer share these coordinates in the 1280x720 layout.
    static constexpr int width=620,areaTop=112,areaHeight=32,stepTop=150,stepHeight=24,listTop=178;
    static constexpr int lineWidth=250,lineHeight=46,lineRows=10;
    static constexpr int trainLeft=262,trainHeight=66,trainRows=7;
    static constexpr int backLeft=520,backTop=70,backHeight=34;
    // The card of the selected train hangs on the right edge of the window.
    static constexpr int cardTop=354,cardHeight=284,cardInset=20,stationTop=434,stationHeight=32,stationLeft=84,arrow=38;
    static constexpr int trackTop=470,trackHeight=22,trackInset=30;
    static constexpr int weatherTop=514,weatherHeight=30,weatherRow=33,weatherColumns=5;
    static constexpr int startTop=584,startHeight=44;
    static constexpr int taskTop=298,taskHeight=46,taskWidth=316; // coupling practice, above the card
    static float weatherStep(float cardWidth){return (cardWidth-stationLeft-cardInset)/weatherColumns;}
    // Middle of a weather button, from the left edge of the card.
    static float weatherX(int i,float cardWidth){return stationLeft+(i%weatherColumns+.5f)*weatherStep(cardWidth);}
    static float weatherY(int i){return weatherTop+i/weatherColumns*weatherRow+.5f*weatherHeight;}

    Page page=Page::Drive;
    Pane pane=Pane::Companies;
    std::vector<Departure> services=std::vector<Departure>(TokyoSlot+1);
    int choice=0,selection=0,area=0;
    int from=0; // call at which the player takes over
    bool resume=false;
    EOTWeather forecast=EOTWeather::Clear;
    // With guided weather the game draws it, and the player may only take one
    // that has been driven. The checks run without it and choose freely.
    bool guided=false,automatic=false;
    EOTWeather drawn=EOTWeather::Clear;
    weather::License license;
    int refused=-1; // row of a locked weather that was just asked for
    bool open(EOTWeather w)const{return !guided || license.has(w);}
    void guide(const weather::License& known,EOTWeather today){
        guided=automatic=true;license=known;drawn=forecast=today;refused=-1;
    }
    // Row Count stands for the weather picked by the game.
    void takeWeather(int row){
        refused=-1;
        if(row==weather::Count){if(guided){automatic=true;forecast=drawn;}return;}
        if(row<0 || row>weather::Count)return;
        if(!open(weather::Choices[row].kind)){refused=row;return;}
        automatic=false;forecast=weather::Choices[row].kind;
    }
    // The last train looked at on each line, by slot.
    std::array<int,Groups> remembered=fresh();
    static std::array<int,Groups> fresh(){std::array<int,Groups> a{};a.fill(-1);return a;}

    int rowFor(int slot) const {
        for(size_t i=0;i<services.size();++i)if(services[i].slot==slot)return int(i);
        return 0;
    }
    int wide() const {return resume?2:1;}
    int count() const {return wide()+4;}
    Entry entry(int i) const {return Entry(i+(resume?0:1));}
    void select(Entry e){choice=std::clamp(int(e)-(resume?0:1),0,count()-1);}
    // Move over the cards as they lie on the screen.
    void nudge(int dx,int dy){
        const int w=wide();
        if(choice<w){
            if(dy>0)++choice;
            else if(dy<0)choice=choice?choice-1:w+2;
            return;
        }
        int tile=choice-w;
        if(dx)tile^=1;
        if(dy){tile+=2*dy;if(tile<0){choice=w-1;return;}if(tile>3){choice=0;return;}}
        choice=w+tile;
    }
    struct Card { float x,y,w,h; };
    Card card(int i) const {
        const int w=wide();
        if(i<w)return {0.f,float(cardsTop+i*wideStep),float(tileStep+tileWidth),float(wideHeight)};
        const int tile=i-w;
        return {float(tile%2*tileStep),float(cardsTop+w*wideStep+tile/2*tileRow),float(tileWidth),float(tileHeight)};
    }
    int cardAt(float x,float y) const {
        for(int i=0;i<count();++i){const auto c=card(i);if(x>=c.x && x<c.x+c.w && y>=c.y && y<c.y+c.h)return i;}
        return -1;
    }
    bool routes() const {return page==Page::Routes;}
    bool showroom() const {return page==Page::Showroom;}
    bool active() const {return page!=Page::Drive;}
    bool expanded()const{return services.size()==expansion::Last+1 || services.size()==expansion::LastTrial+1;}
    const Departure& current() const {return services[selection];}
    void home(bool resumable) {resume=resumable;choice=0;page=Page::Title;}
    void routesPage(EOTWeather previous=EOTWeather::Clear){page=Page::Routes;pane=Pane::Companies;area=companyOf(line());refused=-1;forecast=guided && automatic?drawn:previous;}
    void leave(){page=Page::Drive;resume=false;}

    // Place of a train between Ogaki and Shimonoseki, or -1 for other lines.
    // The way back from Maibara to Ogaki comes last.
    static int section(const expansion::Working& run){
        using R=expansion::Route;
        switch(run.route){
            case R::TokaidoNagoya:return std::string_view(run.pattern)=="ogaki"?0:-1;
            case R::TokaidoKansai:return 1;
            case R::SanyoHimeji:return 2;
            case R::SanyoOkayama:return 3;
            case R::SanyoHiroshima:return 4;
            case R::OgakiUp:return 5;
            default:return -1;
        }
    }
    static RouteGroup routeOf(const Departure& d){
        if(const auto* run=expansion::atSlot(d.slot)){
            using R=expansion::Route;
            if(expansion::shonanTrial(run->id))return ShonanCommuter;
            if(expansion::sotokyu(run->route))return expansion::sotokyuJr(run->route)?SaikyoSotetsu:SotokyuTokyu;
            switch(run->route){
            #include "PilotGroups.inl"
                case R::Uno:case R::UnoUp:return Uno;
                case R::Abiko:return Abiko;
                case R::Airport:return East;
                case R::Negishi:return Keihin;
                case R::Gotemba:return Gotenba;
                case R::Takasaki:return Takasaki;
                case R::Usui:case R::AsamaUp:return Usui;
                case R::Shinano:return Shinano;
                case R::Myoko:return Myoko;
                case R::Shinetsu:return Shinetsu;
                case R::SagamiLine:return SagamiJr;
                case R::TsurumiMain:case R::TsurumiSea:return TsurumiLine;
                case R::KoseiLine:return KoseiJr;
                case R::YamatojiLine:return YamatojiJr;
                case R::JohokuLine:return Johoku;
                case R::FreightFujisawa:return SaikyoSotetsu;
                case R::KeihinTohoku:case R::KeihinRefresh:case R::KeihinNorth:return Keihin;
                case R::YamanoteOuter:case R::YamanoteInner:case R::YamanoteRefresh:return Yamanote;
                case R::YokohamaLine:return YokohamaJr;
#include "ThroughGroups.inl"
                case R::ChuoRapid:return ChuoRapidJr;
                case R::ChuoExpress:case R::ChuoEast:case R::ChuoKofu:return ChuoMain;
                case R::ShinonoiLine:return ShinonoiJr;
                case R::ChuoWest:case R::ChuoKiso:return ChuoWestJr;
                case R::OmeLine:case R::OkutamaLine:return OmeJr;
                case R::ChuoLocal:return ChuoSobu;
                case R::TozaiThrough:case R::ToyoThrough:return TozaiToyo;
                case R::NambuBranch:return NambuJr;
                case R::OdakyuDown:case R::OdakyuUp:return OdakyuMain;
                case R::EnoshimaDown:case R::EnoshimaUp:case R::EnoshimaSea:case R::EnoshimaBack:return OdakyuEno;
                case R::TamaDown:case R::TamaUp:return OdakyuTama;
                case R::ToyokoDown:case R::ToyokoUp:case R::ToyokoOldDown:case R::ToyokoOldUp:return ToyokoMain;
                case R::MeguroDown:case R::MeguroUp:return MeguroMain;
                case R::ChiyodaJoban:case R::JobanChiyoda:return ChiyodaLocal;
                case R::JobanDown:case R::JobanUp:return JobanRapid;
                case R::ShonanShinjuku:case R::ShonanShinjukuUp:case R::ShonanTokyo:case R::ShonanTokyoUp:case R::ShonanSobuUp:return ShonanLiner;
                case R::SagamiHachioji:return SagamiJr;
                case R::TokaidoEast:return TokaidoEast;
                case R::TokaidoShizuoka:return TokaidoShizuoka;
                default:
                    // Ogaki to Shimonoseki is one entry, whatever the section.
                    if(section(*run)>=0)return TokaidoSanyo;
                    if(run->route==R::TokaidoNagoya)return TokaidoNagoya;
            }
        }
        if(hapi::active(d.serviceId))return Fukui;
        if(sotetsu::active(d.serviceId))return Sagami;
        if(d.node=="narita_airport")return East;
        if(d.node=="kashima_jingu" || d.origin=="鹿島神宮")return Kashima;
        if(d.node=="kimitsu" || d.node=="tateyama" || d.origin=="君津" || d.origin=="館山")return BosoUchi;
        if(d.node=="kazusa_ichinomiya" || d.node=="ohara" || d.origin=="上総一ノ宮" || d.origin=="大原" ||
            std::string_view(d.corridor())=="外房線")return BosoSoto;
        return East;
    }
    // One canonical row per slot for saves, exports and route audits.
    // The main line also shows shortcuts to the two branches in the menu.
    bool odakyuShortcut=false;
    static const char* odakyuConnection(const Departure& d){
        using R=expansion::Route;
        if(const auto* w=expansion::atSlot(d.slot)){
            if(expansion::fujisawaRapid(w->route) || w->route==R::ShinjukuSea || w->route==R::SeaShinjuku)return "江ノ島線直通";
            if(w->route==R::ShinjukuTama || w->route==R::TamaShinjuku)return "多摩線直通";
        }
        return nullptr;
    }
    RouteGroup line()const{return odakyuShortcut && odakyuConnection(current())?OdakyuMain:routeOf(current());}
    std::vector<int> menuTrains(RouteGroup g)const{
        auto rows=trains(g);
        if(g==OdakyuMain)for(size_t i=0;i<services.size();++i)
            if(odakyuConnection(services[i]))rows.push_back(int(i));
        return rows;
    }
    // Rows into services: one direction after the other, then by time.
    std::vector<int> trains(RouteGroup g)const{
        std::vector<int> rows;
        for(size_t i=0;i<services.size();++i)if(services[i].slot>=0 && !services[i].origin.empty() && routeOf(services[i])==g)rows.push_back(int(i));
        std::vector<std::string> first;
        for(int row:rows)if(std::find(first.begin(),first.end(),services[row].origin)==first.end())first.push_back(services[row].origin);
        const auto way=[&](int row)->int{
            if(g==TokaidoSanyo)if(const auto* run=expansion::atSlot(services[row].slot))return section(*run);
            return int(std::find(first.begin(),first.end(),services[row].origin)-first.begin());
        };
        std::stable_sort(rows.begin(),rows.end(),[&](int a,int b){
            return way(a)!=way(b)?way(a)<way(b):services[a].departure<services[b].departure;
        });
        return rows;
    }
    std::vector<RouteGroup> lines(int within)const{
        std::array<bool,Groups> any{};
        for(const auto& d:services)if(d.slot>=0 && !d.origin.empty())any[routeOf(d)]=true;
        std::vector<RouteGroup> out;
        for(int i=0;i<Groups;++i)if(any[i] && (!within || (info[i].companies>>within&1u)))out.push_back(RouteGroup(i));
        return out;
    }
    std::vector<RouteGroup> lines()const{return lines(area);}
    template<class List,class Item> static int place(const List& list,Item item){
        const auto it=std::find(list.begin(),list.end(),item);
        return it==list.end()?0:int(it-list.begin());
    }
    int lineRow()const{return place(lines(),line());}
    int trainRow()const{return place(menuTrains(line()),selection);}
    static int scroll(int at,int total,int shown){return std::clamp(at-shown/2,0,std::max(0,total-shown));}
    int firstLine()const{return scroll(lineRow(),int(lines().size()),lineRows);}
    int firstTrain()const{return scroll(trainRow(),int(menuTrains(line()).size()),trainRows);}

    void choose(int row,RouteGroup context=Groups){
        if(row<0 || row>=int(services.size()) || services[row].slot<0)return;
        if(row!=selection)from=0;
        odakyuShortcut=context==OdakyuMain && odakyuConnection(services[row]);
        selection=row;remembered[line()]=services[row].slot;
    }
    void pick(int slot){choose(rowFor(slot));if(area && !(info[line()].companies>>area&1u))area=companyOf(line());pane=Pane::Trains;}
    // The first company that works a line.
    static int companyOf(RouteGroup g){if(g==TozaiToyo)return MetroCo;if(g==TrialGroup5)return HokuhokuCo;for(int i=1;i<Areas;++i)if(info[g].companies>>i&1u)return i;return 0;}
    void chooseLine(RouteGroup g){
        if(g==line())return;
        const auto rows=menuTrains(g);
        if(rows.empty())return;
        int row=rows.front();
        for(int i:rows)if(services[i].slot==remembered[g])row=i;
        choose(row,g);
    }
    void chooseArea(int next){
        area=(next%Areas+Areas)%Areas;pane=std::min(pane,Pane::Lines);
        const auto list=lines();
        if(!list.empty() && std::find(list.begin(),list.end(),line())==list.end())chooseLine(list.front());
    }
    // Every stop except the last one.
    int lastStart()const{return std::max(0,int(current().calls.size())-2);}
    void startAt(int call){from=std::clamp(call,0,lastStart());}
    void step(int delta){pane=Pane(std::clamp(int(pane)+delta,0,int(Pane::Stations)));}
    // Which two columns are shown: companies and lines, lines and trains, or the map.
    int stage()const{return pane<=Pane::Lines?0:pane==Pane::Trains?1:2;}
    int firstArea()const{return scroll(area,Areas,lineRows);}
    // The route map: every station of the line on a single scrolling axis.
    // Stations the train passes are drawn but cannot be chosen (call is -1).
    struct Halt { std::string name; int call; };
    static constexpr int mapWidest=7;
    static constexpr float mapLeft=52.f,mapTop=374.f;
    std::vector<Halt> halts()const{
        std::vector<Halt> out;
        const auto& calls=current().calls;
        if(const auto* c=expansion::serviceInfo(current().serviceId)){
            int next=0;
            for(int i=0;i<c->count;++i){
                const bool here=next<int(calls.size()) && calls[next]==c->stops[i].name;
                if(next>0 || here)out.push_back({c->stops[i].name,here?next++:-1});
                if(next==int(calls.size()))break;
            }
            if(next!=int(calls.size()))out.clear();
        }
        if(out.empty())for(size_t i=0;i<calls.size();++i)out.push_back({calls[i],int(i)});
        return out;
    }
    static int mapColumns(int n){return std::min(n,mapWidest);}
    static float mapPitch(int n){return (width-2.f*mapLeft-7.f)/std::max(1,mapColumns(n)-1);}
    static float mapRow(int){return 92.f;}
    struct Spot { float x,y; };
    static Spot haltAt(int i,int n){return {mapLeft+i*mapPitch(n),mapTop};}
    static int mapFirst(int at,int n){return std::clamp(at-mapWidest/2,0,n-mapColumns(n));}
    int mapIndex(const std::vector<Halt>& list)const{
        for(int i=0;i<int(list.size());++i)if(list[i].call==from)return i;
        return 0;
    }
    // One step on the map with an arrow key, to the next station that is a call.
    void mapMove(int dx,int dy){
        if(dx)startAt(from+dx);
        else if(dy)startAt(from+dy*(mapWidest-1));
    }
    void changeWeather(int delta){
        if(!guided){forecast=weather::Choices[(weather::row(forecast)+weather::Count+delta)%weather::Count].kind;return;}
        const int all=weather::Count+1;
        int at=automatic?weather::Count:weather::row(forecast);
        for(int i=0;i<all;++i){
            at=(at+all+(delta<0?-1:1))%all;
            if(at==weather::Count || open(weather::Choices[at].kind))break;
        }
        const bool stays=automatic && at==weather::Count;
        takeWeather(at);
        // Nothing to turn to yet: say how the first one is earned.
        if(stays)refused=weather::row(drawn);
    }
    void move(int delta) {
        if(!routes()){choice=(choice+count()+delta)%count();return;}
        if(pane==Pane::Companies)chooseArea(area+delta);
        else if(pane==Pane::Lines){
            const auto list=lines();const int n=int(list.size());
            if(n)chooseLine(list[((lineRow()+delta)%n+n)%n]);
        }else if(pane==Pane::Stations)startAt(from+delta);
        else{
            const auto list=menuTrains(line());const int n=int(list.size());
            if(n)choose(list[((trainRow()+delta)%n+n)%n],line());
        }
    }
    Hit hit(float x,float y)const{
        if(x>=backLeft && x<width && y>=backTop && y<backTop+backHeight)return {Zone::Back,0};
        if(x<0 || x>=width)return {};
        if(y>=areaTop && y<areaTop+areaHeight)return {Zone::Crumb,std::min(Crumbs-1,int(x/crumbWidth()))};
        if(stage()==2){
            const auto list=halts();const int n=int(list.size());
            const int first=mapFirst(mapIndex(list),n);
            for(int i=first;i<first+mapColumns(n);++i){
                const auto p=haltAt(i-first,n);
                if(std::abs(x-p.x)<=.5f*std::min(mapPitch(n),120.f) && y>=p.y-.3f*mapRow(n) && y<p.y+.7f*mapRow(n))
                    return list[i].call>=0 && list[i].call<=lastStart()?Hit{Zone::Station,list[i].call}:Hit{};
            }
            return {};
        }
        const bool left=x<lineWidth,right=x>=trainLeft;
        if(y<listTop || (!left && !right))return {};
        if(stage()==0 ? true : left){
            if(y>=listTop+lineRows*lineHeight)return {};
            const int row=int((y-listTop)/lineHeight);
            if(stage()==0 && left){const int i=firstArea()+row;return i<Areas?Hit{Zone::Area,i}:Hit{};}
            const int i=firstLine()+row;
            return i<int(lines().size())?Hit{Zone::Line,i}:Hit{};
        }
        if(y<listTop+trainRows*trainHeight){
            const int i=firstTrain()+int((y-listTop)/trainHeight);
            return i<int(menuTrains(line()).size())?Hit{Zone::Train,i}:Hit{};
        }
        return {};
    }
    // The card, measured from its own left edge.
    Hit cardHit(float x,float y,float cardWidth)const{
        if(x<0 || x>=cardWidth)return {};
        if(y>=stationTop && y<stationTop+stationHeight){
            if(x>=stationLeft && x<stationLeft+arrow)return {Zone::Earlier,0};
            if(x>=cardWidth-20-arrow && x<cardWidth-20)return {Zone::Later,0};
            if(x>=stationLeft && x<cardWidth-20)return {Zone::Station,from};
        }
        if(guided && x>=cardInset && x<stationLeft-6 && y>=weatherTop+weatherRow && y<weatherTop+weatherRow+weatherHeight)
            return {Zone::Weather,weather::Count};
        if(y>=weatherTop && x>=stationLeft && x<cardWidth-cardInset){
            const int line=int((y-weatherTop)/weatherRow),i=line*weatherColumns+std::clamp(int((x-stationLeft)/weatherStep(cardWidth)),0,weatherColumns-1);
            if(i<weather::Count && y<weatherTop+line*weatherRow+weatherHeight)return {Zone::Weather,i};
        }
        if(y>=startTop && y<startTop+startHeight && x>=cardInset && x<cardWidth-cardInset)return {Zone::Start,0};
        const int legs=int(current().calls.size())-1;
        if(legs>0 && y>=trackTop && y<trackTop+trackHeight)
            return {Zone::Station,std::clamp(int((x-trackInset)/(cardWidth-2*trackInset)*legs+.5f),0,lastStart())};
        return {};
    }
    // True when the pointer asks for a departure. Back is left to the caller.
    bool apply(const Hit& h){
        if(h.zone==Zone::Area)chooseArea(h.index);
        else if(h.zone==Zone::Crumb)pane=Pane(h.index);
        // A chosen line at once shows its trains.
        else if(h.zone==Zone::Line){chooseLine(lines()[h.index]);pane=Pane::Trains;}
        else if(h.zone==Zone::Train){pane=Pane::Trains;choose(menuTrains(line())[h.index],line());}
        else if(h.zone==Zone::Earlier || h.zone==Zone::Later){pane=Pane::Stations;startAt(from+(h.zone==Zone::Later?1:-1));}
        else if(h.zone==Zone::Station){pane=Pane::Stations;startAt(h.index);}
        else if(h.zone==Zone::Weather)takeWeather(h.index);
        return h.zone==Zone::Start;
    }
    bool read(const data::ScenarioBundle& bundle,bool branch) {
        const auto n=bundle.services.size();
        if (branch?n!=1:(n!=TokyoSlot && n!=TokyoSlot+ChibaCount && n!=DownSlot+DownCount-1 && n!=hapi::Rapid && n!=sotetsu::ThroughLast && n!=expansion::Last && n!=expansion::LastTrial && n!=sotetsu::First+sotetsu::Count-1))return false;
        if (!branch) {services.resize(n+1);selection=std::min(selection,int(n));}
        for (size_t i=0;i<bundle.services.size();++i) {
            const auto& service=bundle.services[i];
            if (service.calls.empty())return false;
            Departure d;
            d.slot=branch?0:int(i)+1;
            d.serviceId=service.id;
            d.serviceClass=service.serviceClass;
            d.stops=int(service.calls.size());
            d.departure=int(service.calls.front().depS);
            d.seconds=int(service.calls.back().arrS-service.calls.front().depS);
            d.node=service.calls.back().nodeId;
            for (const auto& node:bundle.nodes) {
                if (node.id==service.calls.front().nodeId)d.origin=node.name;
                if (node.id==d.node)d.end=node.name;
            }
            for(const auto& call:service.calls)for(const auto& node:bundle.nodes)if(node.id==call.nodeId){
                d.calls.push_back(node.name);d.times.push_back(int(d.calls.size()<service.calls.size()?call.depS:call.arrS));break;}
            for (const auto& group:bundle.formations) if (group.id==service.formationId) {
                data::ResolvedFormation made;std::vector<data::Diagnostic> notes;
                if(!data::composeFormation(group,bundle.units,bundle.carSpecs,bundle.fictionalMix,0,made,notes))return false;
                d.stock=std::move(made.cars);
                for (const auto& ref:group.units) {
                    const auto unit=std::find_if(bundle.units.begin(),bundle.units.end(),
                        [&](const auto& car){return car.id==ref.unitId;});
                    if(unit==bundle.units.end())return false;
                    if (!d.cars)d.series=int(unit->series);
                    else d.mixed=d.mixed || int(unit->series)!=d.series;
                    d.cars+=int(unit->carIds.size());
                }
            }
            if (!d.cars || d.seconds<=0 || d.origin.empty() || d.end.empty() || d.series<0 || d.series>=int(data::TrainSeries::Count))return false;
            // Keep the slice at 8 and Tokyo last so Up from Ofuna stays Tokyo.
            const int row=branch?8:d.slot>=sotetsu::First?d.slot:d.slot==8?0:d.slot==TokyoSlot?std::min(int(n),sotetsu::First-1):
                          d.slot>=ChibaSlot?d.slot-1:d.slot;
            services[row]=d;
        }
        return true;
    }
};
// Shared by the drawing and the pointer. Both work in layout units.
inline float cardWidth(float window,float right){
    const float left=window-right;
    return std::min(520.f,right-(left+DepartureBoard::width+22.f+18.f));
}
} // namespace ot::game
