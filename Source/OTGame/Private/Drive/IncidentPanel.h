#pragma once
#include "Disruption.h"
#include <string>

// What to do about an incident, asked while the train stands. The picture and
// the pointer share this layout; the wording is chosen here so it can be tested.
namespace ot::incident {
using Option=game::Disruption::Option;
struct Panel {
    static constexpr float Wide=660,Top=196,Head=86,RowH=58,Gap=6,Side=18,Foot=38;
    static constexpr float high(int rows){return Head+rows*(RowH+Gap)+Foot;}
    static constexpr float rowTop(int i){return Head+i*(RowH+Gap);}
};
// Row under a point measured from the top left corner of the panel, or -1.
inline int touch(float x,float y,int rows){
    if(x<Panel::Side || x>=Panel::Wide-Panel::Side)return -1;
    for(int i=0;i<rows;++i)if(y>=Panel::rowTop(i) && y<Panel::rowTop(i)+Panel::RowH)return i;
    return -1;
}
struct Words { std::string name,note; };
inline Words words(const game::Disruption& now,const Option& o){
    using Act=Option::Act;
    const bool ahead=now.event() && now.event()->kind==game::Disruption::Kind::Injury;
    switch(o.act){
    case Act::Wait:return {ahead?"運転の再開を待つ":now.event() && now.event()->kind==game::Disruption::Kind::Gale?"風が弱まるのを待って再開":"安全の確認を待って再開","カウントダウンが終わると徐行で再開し、終点まで運転します"};
    case Act::Slow:return {"徐行で先へ進む","待ち時間は約半分。徐行する区間は長くなります"};
    case Act::Change:return {"新横浜へ行く","羽沢横浜国大で東急線直通の列車に乗り換えて運転します"};
    case Act::End:
        if(o.place=="新横浜")return {"新横浜まで行く","新横浜で運転を打ち切ります"};
        return {o.place+"で運転を打ち切る",ahead?"見合わせ区間の手前まで運転し、"+o.place+"止まりにします":"この列車は"+o.place+"止まりになります"};
    }
    return {};
}
} // namespace ot::incident
