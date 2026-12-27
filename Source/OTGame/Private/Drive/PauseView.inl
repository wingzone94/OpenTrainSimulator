// The pause menu: three named groups and one line about the chosen row.
{
    using namespace ot::pause;
    using Sheet=ot::pause::Panel;
    const float X=(Width-Sheet::Wide)*.5f,Y=(Height-Sheet::High)*.5f;
    const FLinearColor Lit(.035f,.185f,.213f,.98f);
    Box(X,Y,Sheet::Wide,Sheet::High,21,Ink);
    Label(TEXT("一時停止"),X+25,Y+16,Paper,1.77f);
    if(!D.PauseNote.IsEmpty())FitField(D.PauseNote,X+190,Y+33,1.12f,Sheet::Wide-214.f,Gold,Mode->CaptionFont);
    else FitField(FString::Printf(TEXT("%s   %d 両    %s 行    %s / %s"),*RunModel,int(S.carCount),*Destination,Hours[int(D.TimeOfDay)],*WeatherName),
        X+190,Y+33,1.08f,Sheet::Wide-214.f,Teal,Mode->CaptionFont);
    const bool AtApproach=ot::game::TravelRate::terminal(S);
    auto RowText=[&](int Id)->FString {
        switch(Id){
        case HudPlace:return Location;
        case ot::pause::NavMode:return D.NavigationAtStationsOnly?TEXT("停車・通過時のみ"):TEXT("常時表示");
        case ot::pause::ScreenMode:return D.Graphics.FullScreen?TEXT("全画面"):TEXT("ウィンドウ");
        case Automatic:return D.Run->replaying()?TEXT("再生中"):D.Run->automatic()?TEXT("オン"):TEXT("オフ");
        case Rate:return AtApproach?FString(TEXT("等速のみ")):D.Rate.factor==1?FString(TEXT("等速")):FString::Printf(TEXT("%d 倍"),D.Rate.factor);
        default:return FString();
        }
    };
    auto Shortcut=[](int Id)->const TCHAR* {
        switch(Id){
        case Resume:return TEXT("Esc");case Automatic:return TEXT("D");case Rate:return TEXT("F7");
        case Timetable:return TEXT("F1");case Map:return TEXT("M");case ot::pause::Settings:return TEXT("O");
        default:return TEXT("");
        }
    };
    for(int g=0;g<GroupCount;++g) {
        const float Top=Y+headTop(g);
        Label(UTF8_TO_TCHAR(Groups[g].name),X+Sheet::ListX+6,Top+5,Teal,1.06f);
        Rect(X+Sheet::ListX+112,Top+14,Sheet::ListW-118,1,Muted*.37f);
    }
    for(int i=0;i<RowCount;++i) {
        const auto& Item=Items[i];
        const float RX=X+Sheet::ListX,RY=Y+rowTop(i),RH=Sheet::RowH-3;
        const bool On=D.PauseRow==Item.row;
        if(On){Box(RX,RY,Sheet::ListW,RH,8,Lit);Rect(RX,RY+8,4,RH-16,Teal);}
        FitField(Item.row==Map && D.Index<0?FString(TEXT("路線図")):FString(UTF8_TO_TCHAR(Item.name)),RX+20,RY+RH*.5f,1.3f,200.f,Paper,Mode->BodyFont);
        FitField(Shortcut(Item.row),RX+222,RY+RH*.5f,1.02f,36.f,Muted,Mode->CaptionFont);
        const float From=X+Sheet::ValueX,Room=RX+Sheet::ListW-From,Mid=RY+RH*.5f;
        if(Item.value) {
            // A framed value with arrows can be changed on the spot.
            Box(From,RY+4,Room-8,RH-8,7,On?Ink:FLinearColor(.012f,.045f,.062f,.95f));
            Center(RowText(Item.row),From+(Room-8)*.5f,Mid,On?Teal:Paper,1.2f);
            Center(TEXT("‹"),From+16,Mid-1,On?Teal:Muted,1.7f);
            Center(TEXT("›"),From+Room-24,Mid-1,On?Teal:Muted,1.7f);
        } else Center(TEXT("›"),From+Room-24,Mid-1,On?Teal:Muted*.6f,1.7f);
    }
    Rect(X+Sheet::ListX+6,Y+Sheet::HintY,3,28,Teal);
    FitField(UTF8_TO_TCHAR(Items[indexOf(D.PauseRow)].hint),X+Sheet::ListX+20,Y+Sheet::HintY+14,1.16f,Sheet::ListW-30.f,Paper,Mode->CaptionFont);
    Center(Items[indexOf(D.PauseRow)].value?TEXT("↑ ↓  選ぶ      ← →  変更      Esc  運転に戻る"):TEXT("↑ ↓  選ぶ      Enter  決定      Esc  運転に戻る"),
        Width*.5f,Y+Sheet::High-20,Muted,1.12f);
}
