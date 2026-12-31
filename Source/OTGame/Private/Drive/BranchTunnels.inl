// GSI RailCL ranges projected onto N02. Airport hall uses the existing module.
struct TunnelSpan {BranchRoute route;int start,end;const char* name;};
inline constexpr TunnelSpan BranchTunnels[]={
    {BranchRoute::Gotemba,16973,17262,"箱根第1号トンネル"},
    {BranchRoute::Gotemba,17316,17884,"箱根第2号トンネル"},
    {BranchRoute::Gotemba,18880,19514,"箱根第3・4号トンネル"},
    {BranchRoute::Gotemba,20373,20666,"箱根第5号トンネル"},
    {BranchRoute::Gotemba,20962,21074,"箱根第6号甲トンネル"},
    {BranchRoute::Gotemba,21311,21571,"箱根第6号乙トンネル"},
    {BranchRoute::Gotemba,23274,23511,"箱根第7号トンネル"},
    {BranchRoute::Negishi,2639,2850,"大道トンネル"},
    {BranchRoute::Negishi,4036,4280,"鍛冶ケ谷トンネル"},
    {BranchRoute::Negishi,4656,5834,"日野第二トンネル"},
    {BranchRoute::Negishi,6094,6283,"日野第一トンネル"},
    {BranchRoute::Negishi,6452,6507,"港南台の覆い"},
    {BranchRoute::Negishi,7507,7708,"矢部野トンネル"},
    {BranchRoute::Negishi,7913,8022,"洋光台駅の覆い"},
    {BranchRoute::Negishi,8541,8857,"洋光台・新杉田間のトンネル"},
    {BranchRoute::Negishi,9245,9444,"洋光台・新杉田間のトンネル"},
    {BranchRoute::Negishi,9797,9994,"洋光台・新杉田間のトンネル"},
    {BranchRoute::Negishi,10228,10351,"洋光台・新杉田間のトンネル"},
    {BranchRoute::Negishi,16183,16861,"矢口台トンネル"},
    {BranchRoute::Negishi,17314,17376,"第2竹之丸トンネル"},
    {BranchRoute::Negishi,17392,17752,"第1竹之丸トンネル"},
    {BranchRoute::Negishi,17852,18154,"山手トンネル"},
    {BranchRoute::Uno,28539,29254,"児島トンネル"},
    {BranchRoute::UnoUp,3546,4261,"児島トンネル"},
    {BranchRoute::Airport,14490,14766,"寺崎トンネル"},
    {BranchRoute::Airport,21136,21333,"下台トンネル"},
    {BranchRoute::Airport,35255,35473,"成田空港支線のトンネル"},
    {BranchRoute::Airport,35890,36035,"成田空港支線のトンネル"},
    {BranchRoute::Airport,36346,36720,"成田空港支線のトンネル"},
    {BranchRoute::Airport,37337,37438,"成田空港支線のトンネル"},
    {BranchRoute::Airport,37474,37709,"成田空港支線のトンネル"},
    {BranchRoute::Airport,37793,38000,"成田空港支線のトンネル"},
#include "SotokyuTunnels.inl"
#include "TokaidoTunnels.inl"
#include "FujisawaTunnels.inl"
#include "KoseiTunnels.inl"
#include "CityTunnels.inl"
#include "ThroughTunnels.inl"
#include "ShinetsuTunnels.inl"
#include "AsamaUpTunnels.inl"
};
