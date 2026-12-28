// Where the keys are: a drawing of the keyboard, and one of the controller.
// Arrow keys or L1 / R1 turn the page. The credits stay below both.
{
    const FLinearColor DriveInk(.105f,.86f,.75f,1.f),ViewInk(.30f,.66f,1.f,1.f),OtherInk(1.f,.72f,.22f,1.f);
    const FLinearColor Cap(.022f,.062f,.09f,.97f),Idle(.012f,.03f,.045f,.9f);
    const float PW=1080.f,PH=640.f,X=(Width-PW)*.5f,Y=(Height-PH)*.5f;
    const bool Pad=D.HelpPage==1;
    Rect(0,0,Width,Height,FLinearColor(0.f,.004f,.013f,.47f));
    Box(X,Y,PW,PH,21,FLinearColor(.006f,.017f,.034f,.97f));
    Label(TEXT("操作案内"),X+28,Y+16,Paper,1.77f);
    const TCHAR* Tabs[]={TEXT("キーボード"),TEXT("コントローラー")};
    for(int i=0;i<2;++i) {
        const bool On=i==int(Pad);
        const float TX=X+182+i*158;
        Box(TX,Y+18,150,32,9,On?FLinearColor(.035f,.185f,.213f,.98f):Idle);
        Center(Tabs[i],TX+75,Y+34,On?Paper:Muted,1.18f);
        if(On)Rect(TX+14,Y+47,122,3,Teal);
    }
    const struct {const TCHAR* Name;FLinearColor Ink;} Groups[]={{TEXT("運転"),DriveInk},{TEXT("表示"),ViewInk},{TEXT("そのほか"),OtherInk}};
    for(int i=0;i<3;++i) {
        Box(X+786+i*84,Y+28,12,12,3,Groups[i].Ink);
        Label(Groups[i].Name,X+804+i*84,Y+23,Paper,1.12f);
    }
    if(!Pad) {
        // Unit is one key with its gap. A key without a job keeps its place.
        constexpr float Unit=70.f,Row=61.f;
        const float KX=X+30,KY=Y+72;
        const auto Key=[&](float At,int Line,float Wide,const TCHAR* Name,const TCHAR* Job,int Group) {
            const float A=KX+At*Unit,B=KY+Line*Row,L=Wide*Unit-6;
            Box(A,B,L,Row-6,7,Job?Cap:Idle);
            if(!Job) {if(*Name)Label(Name,A+8,B+5,Muted*.5f,1.f);return;}
            Rect(A+9,B+Row-10,L-18,2,Groups[Group].Ink);
            Label(Name,A+8,B+4,Groups[Group].Ink,1.16f);
            FitField(Job,A+8,B+37,1.04f,L-12,Paper,Mode->CaptionFont);
        };
        struct Entry {const TCHAR* Name;const TCHAR* Job;int Group;};
        const Entry Top[]={{TEXT("Esc"),TEXT("ポーズ"),2},{TEXT("F1"),TEXT("運転時刻表"),1},{TEXT("F2"),TEXT("表示を消す"),1},{TEXT("F3"),TEXT("計測"),1},
            {TEXT("F4"),TEXT("画質"),1},{TEXT("F5"),TEXT("保存"),2},{TEXT("F6"),TEXT("再生"),2},{TEXT("F7"),TEXT("倍速"),0},{TEXT("F8"),nullptr,0},
            {TEXT("F9"),TEXT("復帰"),2},{TEXT("F10"),nullptr,0},{TEXT("F11"),nullptr,0},{TEXT("F12"),nullptr,0}};
        for(int i=0;i<13;++i)Key(i*(14.5f/13.f),0,14.5f/13.f,Top[i].Name,Top[i].Job,Top[i].Group);
        const Entry A1[]={{TEXT("Q"),nullptr,0},{TEXT("W"),TEXT("最大力行"),0},{TEXT("E"),nullptr,0},{TEXT("R"),TEXT("やり直す"),0},{TEXT("T"),TEXT("時間帯"),1},
            {TEXT("Y"),TEXT("天気"),1},{TEXT("U"),D.World.Quiet?TEXT("音を出す"):TEXT("消音"),2},{TEXT("I"),nullptr,0},{TEXT("O"),TEXT("設定"),2},{TEXT("P"),nullptr,0},
            {TEXT("@"),nullptr,0},{TEXT("["),nullptr,0}};
        Key(0,1,1.5f,TEXT("Tab"),TEXT("次の便"),2);
        for(int i=0;i<12;++i)Key(1.5f+i,1,1,A1[i].Name,A1[i].Job,A1[i].Group);
        Key(13.5f,1,1,TEXT(""),nullptr,0);
        const Entry A2[]={{TEXT("A"),TEXT("ATC"),2},{TEXT("S"),TEXT("最大制動"),0},{TEXT("D"),TEXT("自動運転"),0},{TEXT("F"),nullptr,0},{TEXT("G"),nullptr,0},
            {TEXT("H"),TEXT("操作案内"),1},{TEXT("J"),TEXT("連結"),0},{TEXT("K"),TEXT("発車まで"),0},{TEXT("L"),nullptr,0},{TEXT(";"),nullptr,0},{TEXT(":"),nullptr,0}};
        Key(0,2,1.75f,TEXT(""),nullptr,0);
        for(int i=0;i<11;++i)Key(1.75f+i,2,1,A2[i].Name,A2[i].Job,A2[i].Group);
        Key(12.75f,2,1.75f,TEXT("Enter"),TEXT("ポーズ・決定"),2);
        const Entry A3[]={{TEXT("Z"),nullptr,0},{TEXT("X"),nullptr,0},{TEXT("C"),TEXT("運転台"),1},{TEXT("V"),TEXT("視点"),1},{TEXT("B"),TEXT("BVE取込"),2},
            {TEXT("N"),TEXT("ナビ"),1},{TEXT("M"),TEXT("路線図"),1},{TEXT(","),nullptr,0},{TEXT("."),nullptr,0},{TEXT("/"),nullptr,0}};
        Key(0,3,2.25f,TEXT("Shift"),nullptr,0);
        for(int i=0;i<10;++i)Key(2.25f+i,3,1,A3[i].Name,A3[i].Job,A3[i].Group);
        Key(12.5f,3,1,TEXT("↑"),TEXT("力行側へ"),0);
        Key(3.25f,4,6,TEXT("Space"),TEXT("警笛"),0);
        Key(11.5f,4,1,TEXT("←"),nullptr,0);Key(12.5f,4,1,TEXT("↓"),TEXT("制動側へ"),0);Key(13.5f,4,1,TEXT("→"),nullptr,0);
        const TCHAR* Notes[]={TEXT("↑ と ↓ を同時に押すと、中立に戻ります。W と S は、押している間だけ効きます。"),
            D.WheelMode==1?TEXT("マウスのホイールは、上で力行、下で制動です（手動運転中のみ）。"):
            D.WheelMode==2?TEXT("マウスのホイールは、下で力行、上で制動です（手動運転中のみ）。"):
            TEXT("連結では、↑ で力行、↓ で制動。15秒以内に、ゆっくり接触させます。J は、連結ゲームのある停車駅で使えます。"),
            TEXT("停止位置を過ぎたときは、R で合わせ直せます。")};
        for(int i=0;i<3;++i)FitField(Notes[i],X+36,Y+400+i*25,1.12f,PW-72,Muted,Mode->CaptionFont);
    } else {
        const bool Switch=D.HelpPad>=0?D.HelpPad==1:D.PadNow.nintendo;
        const float CX=X+PW*.5f,CY=Y+236;
        const FLinearColor Shell(.034f,.075f,.105f,1.f),Part(.008f,.022f,.036f,1.f);
        // Triggers, shoulders, then the body over them.
        for(int Side:{-1,1}) {
            Box(CX+Side*150-46,CY-136,92,34,12,Shell*.8f);
            Box(CX+Side*150-52,CY-104,104,22,9,Shell);
            Box(CX+Side*166-52,CY-10,104,150,48,Shell);
        }
        Box(CX-216,CY-90,432,172,64,Shell);
        // Sticks and the cross change places between the two families.
        const float StickLX=Switch?CX-146:CX-72,StickLY=Switch?CY-30:CY+36;
        const float CrossX=Switch?CX-72:CX-146,CrossY=Switch?CY+36:CY-26;
        const float StickRX=CX+72,StickRY=CY+36,FaceX=CX+146,FaceY=CY-26;
        for(const FVector2D& At:{FVector2D(StickLX,StickLY),FVector2D(StickRX,StickRY)}) {
            Box(At.X-29,At.Y-29,58,58,29,Part);Box(At.X-20,At.Y-20,40,40,20,Shell*1.5f);
        }
        Box(CrossX-29,CrossY-10,58,20,4,Part);Box(CrossX-10,CrossY-29,20,58,4,Part);
        const TCHAR* Letters[]={Switch?TEXT("X"):TEXT("△"),Switch?TEXT("A"):TEXT("○"),Switch?TEXT("B"):TEXT("×"),Switch?TEXT("Y"):TEXT("□")};
        const FVector2D Around[]={{0,-30},{30,0},{0,30},{-30,0}};
        for(int i=0;i<4;++i) {
            Box(FaceX+Around[i].X-14,FaceY+Around[i].Y-14,28,28,14,Part);
            Center(Letters[i],FaceX+Around[i].X,FaceY+Around[i].Y,Paper,1.14f);
        }
        const float SmallY=CY-62;
        Box(CX-62,SmallY-6,26,12,6,Part);Box(CX+36,SmallY-6,26,12,6,Part);
        // One line of text per part, and a thin line to it.
        const auto Note=[&](bool Left,int Line,const TCHAR* Name,const TCHAR* Job,int Group,float TX,float TY) {
            const float A=Left?X+36:X+PW-36-268,B=Y+80+Line*50;
            Box(A,B,268,42,9,Cap);
            Rect(Left?A+264:A,B+8,4,26,Groups[Group].Ink);
            const float In=A+(Left?12:16);
            FitField(Name,In,B+21,1.12f,92.f,Groups[Group].Ink,Mode->BodyFont);
            FitField(Job,In+98,B+21,1.12f,152.f,Paper,Mode->CaptionFont);
            const float Edge=Left?A+268:A,Turn=Left?FMath::Min(TX-10.f,Edge+26.f):FMath::Max(TX+10.f,Edge-26.f);
            const FLinearColor Thin=Groups[Group].Ink*FLinearColor(1,1,1,.55f);
            DrawLine(Edge*Scale,(B+21)*Scale,Turn*Scale,(B+21)*Scale,Thin,1.5f*Scale);
            DrawLine(Turn*Scale,(B+21)*Scale,TX*Scale,TY*Scale,Thin,1.5f*Scale);
        };
        Note(true,0,Switch?TEXT("ZL"):TEXT("L2"),Switch?TEXT("制動側へ1段"):TEXT("制動"),0,CX-190,CY-120);
        Note(true,1,Switch?TEXT("L"):TEXT("L1"),TEXT("メニューのページ"),2,CX-198,CY-93);
        Note(true,3,TEXT("十字 上・下"),TEXT("力行側・制動側へ1段"),0,CrossX-26,CrossY);
        Note(true,4,TEXT("十字 右"),TEXT("発車まで進める"),0,CrossX-4,CrossY+20);
        // The two small buttons carry their text on the body.
        for(int Side:{0,1}) {
            const float BX=Side?CX+49:CX-49;
            Center(Side?(Switch?TEXT("＋"):TEXT("OPTIONS")):(Switch?TEXT("−"):TEXT("CREATE")),BX,SmallY+19,Groups[2].Ink,1.f);
            Center(Side?TEXT("ポーズ"):TEXT("設定"),BX,SmallY+37,Paper,1.06f);
        }
        Note(false,0,Switch?TEXT("ZR"):TEXT("R2"),Switch?TEXT("力行側へ1段"):TEXT("力行"),0,CX+190,CY-120);
        Note(false,1,Switch?TEXT("R"):TEXT("R1"),TEXT("メニューのページ"),2,CX+198,CY-93);
        // From top to bottom on the pad and in the list, so no lines cross.
        const TCHAR* EastJob=Switch?TEXT("停止位置の修正・決定"):TEXT("警笛・メニューで戻る");
        const TCHAR* SouthJob=Switch?TEXT("警笛・メニューで戻る"):TEXT("停止位置の修正・決定");
        Note(false,2,Letters[0],TEXT("視点"),1,FaceX+12,FaceY-34);
        Note(false,3,Letters[1],EastJob,0,FaceX+42,FaceY+6);
        Note(false,4,Letters[2],SouthJob,0,FaceX+12,FaceY+36);
        Note(false,5,Letters[3],TEXT("自動運転"),0,FaceX-28,FaceY+14);
        Note(false,6,TEXT("右スティック"),TEXT("見渡す・押して運転台"),1,StickRX+22,StickRY+18);
        FitField(D.PadNow.connected?TEXT("右スティックを上下に倒して戻すと、運転台の表示が順に切り替わります。"):
            TEXT("コントローラーはつながっていません。つなぐと、その機種の並びで表示します。"),X+36,Y+449,1.12f,PW-72,Muted,Mode->CaptionFont);
    }
    Rect(X+28,Y+486,PW-56,1,Muted*.37f);
    Center(FString::Printf(TEXT("%s   %d 両   %s 行    %s / %s    %s    %s"),*RunModel,int(S.carCount),*Destination,Hours[int(D.TimeOfDay)],*WeatherName,
        Views[FMath::Clamp(D.View,0,4)],*QualityName(D.Graphics.Preset)),X+PW*.5f,Y+505,Teal,1.1f);
    Center(TEXT("音声　AivisSpeech:  morioki  /  fumifumi  /  阿井田 茂  /  yukyu"),X+PW*.5f,Y+534,Muted,1.02f);
    Center(TEXT("地図　© OpenStreetMap contributors    ODbL 1.0    openstreetmap.org/copyright    ·    OpenFreeMap    ·    © OpenMapTiles"),X+PW*.5f,Y+556,Muted,1.02f);
    Center(TEXT("航空写真　国土地理院「全国最新写真」を加工して使用"),X+PW*.5f,Y+578,Muted,1.02f);
    Center(TEXT("← →  キーボード / コントローラー      H・Esc  閉じる"),X+PW*.5f,Y+PH-24,Paper,1.12f);
}
