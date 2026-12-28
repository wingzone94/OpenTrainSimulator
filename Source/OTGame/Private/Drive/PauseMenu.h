#pragma once
#include <iterator>

// The pause menu in three groups. A row keeps the number it always had; the
// scripted checks and the shortcuts rely on it. Only the order is new.
namespace ot::pause {
enum Row { Resume=0,HudPlace=1,Settings=2,Automatic=3,Timetable=4,Map=5,Rate=6,Title=7,Quit=8,ScreenMode=9,NavMode=10,RowCount=11 };
struct Item { Row row; const char* name; const char* hint; bool value; };
struct Group { const char* name; int first,count; };
inline constexpr Item Items[RowCount]={
    {Resume,"運転に戻る","止めたところから、そのまま続けます。",false},
    {Automatic,"自動運転","加速と制動を任せます。レバーを動かすと手動に戻ります。",true},
    {Rate,"走行速度","最大12倍。停車駅の手前で自動的に等速へ戻ります。",true},
    {Timetable,"運転時刻表","この列車の停車駅と時刻を見ます。",false},
    {Map,"広域路線図","今の位置を確かめます。別の駅へ移ることもできます。",false},
    {HudPlace,"運転情報の配置","速度と制限の表示を、画面のどこに出すかを選びます。",true},
    {ScreenMode,"表示方法","全画面とウィンドウを切り替えます。",true},
    {NavMode,"左下ナビ","常時表示と、停車・通過時のみの表示を切り替えます。",true},
    {Settings,"システム設定","画面・画質・ナビ・音・操作を変えます。",false},
    {Title,"タイトルへ戻る","運転は残ります。タイトルの「運転を再開」で続けられます。",false},
    {Quit,"ゲームを終了","OpenTrain Simulator を閉じます。",false}
};
inline constexpr Group Groups[]={{"運転",0,5},{"表示と設定",5,4},{"終わる",9,2}};
inline constexpr int GroupCount=int(std::size(Groups));
inline int indexOf(int row){for(int i=0;i<RowCount;++i)if(Items[i].row==row)return i;return 0;}
inline int step(int row,int delta){return Items[((indexOf(row)+delta)%RowCount+RowCount)%RowCount].row;}

// Panel in 1280x720 units, shared by the picture and the pointer.
struct Panel {
    static constexpr float Wide=560,High=662,ListX=20,ListTop=70,HeadH=27,RowH=39,HintY=588,ValueX=286;
    static constexpr float ListW=Wide-2*ListX;
};
inline float headTop(int group){
    float y=Panel::ListTop;
    for(int g=0;g<group;++g)y+=Panel::HeadH+Groups[g].count*Panel::RowH;
    return y;
}
inline float rowTop(int index){
    for(int g=0;g<GroupCount;++g)if(index<Groups[g].first+Groups[g].count)
        return headTop(g)+Panel::HeadH+(index-Groups[g].first)*Panel::RowH;
    return 0.f;
}
// x and y start at the left top corner of the panel. A row with a value has
// two halves on the right, one for each arrow.
struct Hit { int row=-1,delta=0; };
inline Hit touch(float x,float y){
    x-=Panel::ListX;
    if(x<0 || x>=Panel::ListW)return {};
    for(int i=0;i<RowCount;++i){
        const float top=rowTop(i);
        if(y<top || y>=top+Panel::RowH-3)continue;
        const float value=x-(Panel::ValueX-Panel::ListX);
        return {Items[i].row,!Items[i].value || value<0?0:value<(Panel::ListW+Panel::ListX-Panel::ValueX)*.5f?-1:1};
    }
    return {};
}
} // namespace ot::pause
