// Isolated title-to-cab exercise. Give every change to SelectDeparture and
// DriveMenu through a key edge. Do not set a selection or a timetable directly.
D.ScriptKey=EKeys::Invalid;
int TargetTrip=ot::game::hapi::Rapid;
FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),TargetTrip);
namespace soTarget=ot::game::sotetsu;
const bool TargetHP=TargetTrip==ot::game::hapi::First || TargetTrip==ot::game::hapi::Rapid;
const int Picks[]={TargetHP?3:1+soTarget::direction(TargetTrip),
    TargetHP?TargetTrip-ot::game::hapi::First:soTarget::kindOf(TargetTrip),
    TargetHP?0:soTarget::modelOf(TargetTrip)};
auto MenuShot=[&](const TCHAR* FileName){
    const bool OpenTrip=D.Home.routes() && D.DeparturesLoaded;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"chooser\",\"screen\":\"%s\",\"selection\":%d,\"field\":%d,\"list\":%d,\"index\":%d,\"paused\":%d,\"map\":%d,\"auto\":%d,\"channels\":%d}"),
        FileName,OpenTrip?D.Home.current().slot:-1,D.Home.field,D.Home.open,D.Index,int(D.PauseOpen),D.MapRow,
        int(D.Run->automatic()),D.World.Audio.Playing()));
    if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))
        RequestShot(*FString::Printf(TEXT("%s.png"),FileName));
};
// Allow the eight-car / ten-car submenu enough input frames to scroll.
const int ChooserTick=D.TestTicks<56?D.TestTicks:D.TestTicks<59?0:D.TestTicks-3;
switch(ChooserTick){
case 8:MenuShot(TEXT("01_title"));break;
case 10:case 14:case 24:case 30:case 40:case 46:case 56:case 71:case 97:
    D.ScriptKey=EKeys::Enter;break;
case 18:case 19:case 20:
    if(D.TestTicks-18<Picks[0])D.ScriptKey=EKeys::Down;
    break;
case 22:MenuShot(TEXT("02_line"));break;
case 27:case 43:case 59:D.ScriptKey=EKeys::Down;break;
case 33:case 34:case 35:
    if(D.TestTicks-33<Picks[1])D.ScriptKey=EKeys::Down;
    break;
case 38:MenuShot(TEXT("03_class"));break;
case 49:case 50:case 51:case 52:case 53:case 54:case 55:
    if(D.TestTicks-49<Picks[2])D.ScriptKey=EKeys::Down;
    break;
case 0:if(D.TestTicks==57)MenuShot(TEXT("04_train"));break;
case 69:MenuShot(TEXT("05_departure"));break;
case 83:MenuShot(TEXT("06_cab"));break;
case 84:D.ScriptKey=EKeys::D;break;
case 94:MenuShot(TEXT("07_automatic"));break;
case 100:MenuShot(TEXT("08_pause"));D.CheckIndex=int(D.PauseOpen);break;
case 101:D.ScriptKey=EKeys::M;break;
case 105:MenuShot(TEXT("09_map"));D.PassIndex=int(D.MapRow>=0);break;
case 107:case 109:D.ScriptKey=EKeys::Escape;break;
case 115:MenuShot(TEXT("10_resume"));break;
case 119:{
    const bool ValidTrip=!D.Home.active() && D.Index==TargetTrip && D.Run->automatic() && !D.PauseOpen &&
        D.MapRow<0 && D.CheckIndex && D.PassIndex && !D.World.Audio.Missing && !D.World.Fleet.Missing;
    D.FinishTestAndExit(ValidTrip?TEXT("chooser_report.json"):TEXT("chooser_failed_report.json"));return;
}
default:break;
}
