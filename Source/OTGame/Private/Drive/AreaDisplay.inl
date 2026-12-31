        // Render in the same final-output coordinates as the main HUD.
        // The public network and the actual, fictional stopping pattern stay
        // separate. All selection, confirmation and seek operations use Pick.
        namespace ar=ot::game::area;
        const float X=(Width-1280.f)*.5f,Y=(Height-720.f)*.5f;
        const FLinearColor Ground(.005f,.014f,.029f),Bottom(.010f,.030f,.052f);
        const FLinearColor Dim(.278f,.314f,.345f),Dead(.071f,.086f,.100f),Signal(.038f,.364f,.91f);
        const FLinearColor Quiet(.032f,.055f,.078f);
        Rect(0,0,Width,Height,Ground);
        Rect(X+25,Y+56,1230,1,Quiet);
        Rect(X+25,Y+580,1230,1,Quiet);
        Label(TEXT("広域路線図"),X+33,Y+11,Paper,1.84f);
        FitName(U(Station(0))+TEXT("  →  ")+U(Station(Last)),X+198,Y+31,1.31f,238.f);
        Center(FString::Printf(TEXT("停車  %d 駅     %.1f km"),Last+1,M(Last)/1000.),X+533,Y+29,Muted,1.15f);
        Rect(X+660,Y+15,1,28,Quiet);
        FitField(UTF8_TO_TCHAR(CurrentRegion.title),X+676,Y+29,1.14f,207.f,Signal,Mode->BodyFont);
        auto KeyDot=[&](int Pos,FLinearColor Tint,const TCHAR* Text) {
            Box(X+Pos,Y+26,10,10,5,Tint);
            Label(Text,X+Pos+16,Y+20,Tint,1.08f);
        };
        KeyDot(898,Teal,TEXT("現在駅"));
        KeyDot(987,Gold,TEXT("移動先"));
        KeyDot(1075,Paper,TEXT("停車"));
        KeyDot(1144,Dim,TEXT("移動不可"));
        auto Track=[&](float X0,float Y0,float X1,float Y1,bool Active=false,float Line=4.f) {
            DrawLine((X+X0)*Scale,(Y+Y0)*Scale,(X+X1)*Scale,(Y+Y1)*Scale,Active?Signal:Dead,Line*Scale);
        };
        auto InkAt=[&](int Number) {
            return Number<0?Dim:Number==Pick?Gold:Number==Here?Teal:Paper;
        };
        ar::LabelGrid Layout;
        struct FMapWord {
            FString Text;
            int Number;
            float X,Y,Size;
            bool Vertical,Below;
        };
        TArray<FMapWord> Words;
        auto Marker=[&](int Number,float Cx,float Cy) {
            Layout.marker(Cx,Cy);
            const auto Color=InkAt(Number);
            const bool Hot=Number==Pick || Number==Here;
            const int Radius=Hot?8:Number<0?4:6;
            if(Hot) {
                Box(X+Cx-12,Y+Cy-12,24,24,12,Ground);
                Box(X+Cx-11,Y+Cy-11,22,22,11,Number==Here?Teal:Gold);
                Box(X+Cx-9,Y+Cy-9,18,18,9,Ground);
            }
            Box(X+Cx-Radius,Y+Cy-Radius,2*Radius,2*Radius,Radius,Color);
            if(!Hot && Number>=0)Box(X+Cx-3,Y+Cy-3,6,6,3,Ground);
        };
        auto Upright=[&](ar::Point Point,int Number,float Cx,float Cy,float Z=1.10f,bool Below=false) {
            Words.Add(FMapWord{UTF8_TO_TCHAR(Point.name),Number,Cx,Cy,Z,true,Below});
        };
        auto PlaceName=[&](ar::Point P,float Cx,float Cy,float Z=1.10f,bool Below=false) {
            const int N=Network.call(P);
            Marker(N,Cx,Cy);
            Upright(P,N,Cx,Cy,Z,Below);
        };
        auto Flat=[&](ar::Point P,float Cx,float Cy,float Offset=-18.f) {
            const int N=Network.call(P);
            Marker(N,Cx,Cy);
            // Keep the split at Soga clear of its descending branch.
            const bool Split=std::string_view(P.id)=="soga";
            Words.Add(FMapWord{UTF8_TO_TCHAR(P.name),N,Cx-(Split?26.f:0.f),Cy+(Split?0.f:Offset),1.07f,false,false});
        };
        auto LowText=[&](const char* Word,float Cx,float Cy) {
            Words.Add(FMapWord{UTF8_TO_TCHAR(Word),-2,Cx,Cy,1.01f,false,false});
        };
        if(RegionalSheet) {
            CurrentRegion.draw(Network,Track,PlaceName,LowText);
            if(CurrentRegion.kind==ar::Region::Negishi)
                Words.Add(FMapWord{Destination+TEXT("行   運転は横浜まで"),-2,208,550,1.18f,false,false});
            if(CurrentRegion.kind!=ar::Region::Fukui && CurrentRegion.kind!=ar::Region::Uno &&
               CurrentRegion.kind!=ar::Region::Gotemba)LowText("周辺路線は主要駅を表示",1111,552);
        } else ar::draw(Network,Track,Upright,Marker,LowText,PlaceName,Flat);
        // Markers are all registered before placing type. Keep the layout
        // stable while the user moves the cursor between adjacent stops.
        for(int Pass:{2,0,1})for(const auto& Word:Words){
            if((Word.Number>=0?0:Word.Number==-1?1:2)!=Pass)continue;
            const bool Hot=Word.Number==Pick || Word.Number==Here;
            const auto MapWordInk=InkAt(Word.Number);
            auto Font=Face(Word.Size);
            ar::LabelSlot Position;
            float Cell=0.f;
            for(;;){
                const auto Bounds=Measure->Measure(Word.Text,Font,Dpi)/Scale;
                if(Word.Vertical){
                    Cell=FMath::Max(13.4f*Word.Size,Measure->Measure(FString(TEXT("駅")),Font,Dpi).X/Scale+1.f);
                    Position=Layout.vertical(Word.X,Word.Y,Cell,Word.Text.Len(),Word.Below);
                }else Position=Layout.horizontal(Word.X,Word.Y,Bounds.X,Bounds.Y);
                if(Position.valid || Font.Size<=6)break;
                --Font.Size;
            }
            if(!Position.valid)continue;
            const auto B=Position.box;
            Box(X+B.x,Y+B.y,B.w,B.h,4,Hot?(Word.Number==Pick?
                FLinearColor(.126f,.088f,.024f):FLinearColor(.012f,.096f,.105f)):Ground);
            auto Glyph=[&](const FString& Text,float A,float V){
                const auto Bounds=Measure->Measure(Text,Font,Dpi);
                WriteGlyphs(Text,(X+A)*Scale-Bounds.X*.5f,(Y+V)*Scale-Bounds.Y*.5f,MapWordInk,Font);
            };
            if(!Position.rows){
                Glyph(Word.Text,B.x+B.w*.5f,B.y+B.h*.5f);
                continue;
            }
            for(int i=0;i<Word.Text.Len();++i){
                const float A=B.x+B.w-2.5f-(i/Position.rows+.5f)*Cell;
                const float V=B.y+2.5f+(i%Position.rows+.5f)*Cell;
                if(Word.Text[i]==TEXT('ー'))Rect(X+A-.8f,Y+V-Cell*.35f,1.6f,Cell*.7f,MapWordInk);
                else Glyph(Word.Text.Mid(i,1),A,V);
            }
        }
        Rect(0,Y+584,Width,92,Bottom);
        const float LO=X+36.f;
        FitName(U(Station(Pick)),LO,Y+617,2.15f,256.f);
        Label(FString::Printf(TEXT("始発から   %.2f km"),M(Pick)/1000.),LO,Y+638,Muted,1.07f);
        Rect(X+306,Y+601,1,56,Quiet);
        FitName(Pick?U(Station(Pick-1))+TEXT("  →  ")+U(Station(Pick)):TEXT("始発駅から運転をやり直します"),
            X+335,Y+612,1.21f,279.f);
        const double Gap=M(Pick)-S.displayPathM;
        Label(FString::Printf(TEXT("駅間  %.2f km     %s  %.2f km"),(M(Pick)-M(FMath::Max(0,Pick-1)))*.001,
            Gap<0?TEXT("戻る"):TEXT("進む"),FMath::Abs(Gap)*.001),X+335,Y+637,Muted,1.06f);
        Rect(X+614,Y+601,1,56,Quiet);
        Center(Pick?TimeText(Stops[Pick].arrS)+TEXT(" 着"):TEXT("始発"),X+719,Y+612,Paper,1.29f);
        Center(Pick<Last?TimeText(Stops[Pick].depS)+TEXT(" 発"):TEXT("終着"),X+719,Y+649,Muted,1.12f);
        if (D.Travel.busy()) {
            const float Amount=float(D.Travel.progress());
            Center(FString::Printf(TEXT("移動中   %d%%"),int(Amount*100)),X+1032,Y+613,Teal,1.43f);
            Rect(X+840,Y+645,384,6,Quiet);
            if(Amount>0)Rect(X+840,Y+645,384*Amount,6,Teal);
        } else {
            Box(X+830,Y+594,408,40,9,D.MapConfirm?Gold:Quiet);
            Center(D.MapConfirm?TEXT("この駅に移動しますか？"):TEXT("移動する駅を選択"),
                X+1034,Y+614,D.MapConfirm?Ground:Teal,1.32f);
            Center(D.MapError?TEXT("移動できません。元の運転を保持しました"):
                D.Run->replaying()?TEXT("移動すると再生を終了し、運転に切り替えます"):
                Pick<=Here?TEXT("到着後の操作は取り消されます。保存はそのままです"):
                TEXT("この便が停車する駅だけに移動できます"),X+1034,Y+652,D.MapError?Red:Muted,1.01f);
        }
        Center(D.Travel.busy()?TEXT("Esc / 戻る   移動を中止"):D.MapConfirm?
            TEXT("Enter / 決定   移動する          Esc / 戻る   取消"):
            TEXT("↑ ↓ / ← →   停車駅順      PgUp / PgDn   9駅      Home / End   始発・終着      Enter   確認      Esc   戻る"),
            X+640,Y+694,Paper,1.14f);
        return;
