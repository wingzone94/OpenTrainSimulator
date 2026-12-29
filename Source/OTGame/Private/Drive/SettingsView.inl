// System settings: four pages, at most eight rows, one line about the row.
{
    using Panel=ot::settings::Panel;
    using namespace ot::settings;
    const float X=(Width-Panel::Wide)*.5f,Y=(Height-Panel::High)*.5f;
    const int Page=pageOf(D.SettingsRow);
    const auto& G=D.DraftGraphics;
    const FLinearColor Lit(.035f,.185f,.213f,.98f),Dim=Muted*.37f;
    Box(X,Y,Panel::Wide,Panel::High,21,Ink);
    Label(TEXT("システム設定"),X+25,Y+14,Paper,1.77f);
    Box(X+Panel::OkX,Y+Panel::ButtonY,Panel::ButtonW,Panel::ButtonH,9,Teal);
    Center(TEXT("決定   Enter"),X+Panel::OkX+Panel::ButtonW*.5f,Y+Panel::ButtonY+16,Ink,1.2f);
    Box(X+Panel::NoX,Y+Panel::ButtonY,Panel::ButtonW,Panel::ButtonH,9,Lit);
    Center(TEXT("取消   Esc"),X+Panel::NoX+Panel::ButtonW*.5f,Y+Panel::ButtonY+16,Paper,1.2f);
    for(int i=0;i<PageCount;++i) {
        const float TX=X+Panel::TabX+i*(Panel::TabW+Panel::TabGap);
        Box(TX,Y+Panel::TabY,Panel::TabW,Panel::TabH,9,i==Page?Lit:FLinearColor(.012f,.045f,.062f,.95f));
        Center(U(Pages[i].name),TX+Panel::TabW*.5f,Y+Panel::TabY+16,i==Page?Paper:Muted,1.3f);
        if(i==Page)Rect(TX+14,Y+Panel::TabY+Panel::TabH-3,Panel::TabW-28,3,Teal);
    }
    const TCHAR* AAs[]={TEXT("オフ"),TEXT("FXAA"),TEXT("TAA")};
    const TCHAR* Ref[]={TEXT("オフ"),TEXT("環境"),TEXT("高精細")};
    const auto Yes=[](bool B){return FString(B?TEXT("オン"):TEXT("オフ"));};
    const auto CapText=[](int F){return F?FString::FromInt(F)+TEXT(" fps"):FString(TEXT("無制限"));};
    const auto& Screen=D.Display.current();
    const TCHAR *RowName=TEXT(""),*Hint=TEXT("");FString RowValue;
    const auto Read=[&](int R) {
        switch(R) {
        case Goal: {
            const int T=targetOf(G);
            RowName=TEXT("おすすめの組み合わせ");RowValue=T<0?FString(TEXT("自分で調整")):U(Targets[T].name);
            Hint=TEXT("解像度・内部解像度・フレーム上限をまとめて選びます。");break;}
        case Resolution: RowName=TEXT("出力解像度");RowValue=D.ResolutionName(G.Resolution);Hint=TEXT("画面へ送る大きさ。文字と輪郭の細かさが決まります。");break;
        case Inner: RowName=TEXT("内部解像度");RowValue=FString::Printf(TEXT("%d%%"),G.ScreenPercentage);Hint=TEXT("景色を描く大きさ。下げるほど軽くなり、出力まで拡大します。");break;
        case AutoInner: RowName=TEXT("内部解像度の自動調整");RowValue=Yes(G.AutoInner);Hint=TEXT("重い場面だけ内部解像度を下げ、フレーム上限を保ちます。");break;
        case Cap: RowName=TEXT("フレーム上限");RowValue=CapText(G.MaxFps);Hint=TEXT("1秒間に描く枚数の上限。画面のHzを超えた分は映りません。");break;
        case ot::settings::Screen: RowName=TEXT("表示方法");RowValue=G.FullScreen?TEXT("全画面"):TEXT("ウィンドウ");Hint=TEXT("全画面では、画面の縦横比に合わせて出力します。");break;
        case Sync: RowName=TEXT("垂直同期");RowValue=Yes(G.VSync);Hint=TEXT("画面の横ずれを防ぎます。操作の反応は少し遅くなります。");break;
        case HoldOnChange: RowName=TEXT("画面が変わったら一時停止");RowValue=Yes(D.DraftHold!=0);Hint=TEXT("外付けの抜き差しや、別の画面への移動でポーズします。");break;
        case Quality: RowName=TEXT("クオリティモード");RowValue=QualityName(G.Preset);Hint=TEXT("この画面の項目と、出力解像度・フレーム上限をまとめて選びます。F4 でも切り替わります。");break;
        case Distance: RowName=TEXT("描画距離");RowValue=FString::FromInt(G.ViewDistanceTiles*500)+TEXT(" m");Hint=TEXT("どこまで先の沿線を描くかを決めます。");break;
        case Shadow: RowName=TEXT("影");RowValue=D.World.UsesBakedShadows()?FString(TEXT("固定陰影")):Yes(G.Shadows);Hint=D.World.UsesBakedShadows()?TEXT("このMacのGPUでは、負荷を抑えるため固定の陰影を使います。"):TEXT("太陽の影をその場で計算します。重い項目です。");break;
        case Reflection: RowName=TEXT("反射");RowValue=Ref[G.Reflections];Hint=TEXT("車体・水面・濡れた路面への映り込みです。");break;
        case Smooth: RowName=TEXT("アンチエイリアス");RowValue=upsamples(G)?TEXT("TAAU（拡大つき）"):AAs[G.AntiAliasing];Hint=TEXT("輪郭のギザギザを抑えます。内部解像度を下げるときはTAAが必要です。");break;
        case Texture: RowName=TEXT("テクスチャ");RowValue=Textures[G.TextureQuality];Hint=TEXT("表面の模様の細かさ。メモリを使います。");break;
        case Rain: RowName=TEXT("雨粒・雪片");RowValue=Yes(G.RainDrops);Hint=TEXT("雨と雪の日に、降る粒を描きます。");break;
        case Plants: RowName=TEXT("植生");RowValue=G.Foliage==2?TEXT("高密度"):G.Foliage?TEXT("標準"):TEXT("オフ");Hint=TEXT("木や草の量です。");break;
        case HudPlace: RowName=TEXT("運転情報の配置");RowValue=Location;Hint=TEXT("速度と制限の表示を、画面のどこに出すかを選びます。");break;
        case MapInk: {const TCHAR* V[]={TEXT("ナイト"),TEXT("モノクロ"),TEXT("航空写真")};RowName=TEXT("ナビの地図");RowValue=V[D.DraftMapStyle];Hint=TEXT("ナビの地図の見た目です。");break;}
        case Units: {const TCHAR* V[]={TEXT("標準（自動）"),TEXT("km 固定"),TEXT("m 固定")};RowName=TEXT("残距離の単位");RowValue=V[D.DraftDistanceUnit];Hint=TEXT("標準では、1 km未満になるとmに変わります。");break;}
        case English: RowName=TEXT("英語との交互表示");RowValue=Yes(D.DraftNavEnglish!=0);Hint=TEXT("ナビの駅名などを、4秒ごとに英語へ切り替えます。");break;
        case Bright: RowName=TEXT("HDR出力（試験）");RowValue=!ot::hdr::Offered()?FString(TEXT("この画面では使えません")):Yes(D.DraftHdr!=0);Hint=TEXT("対応画面で、白より明るい光を出します。起動のたびにオフへ戻ります。");break;
        case NavInk: {const TCHAR* V[]={TEXT("初期色"),TEXT("GTA VI カラーリング"),TEXT("カスタム")};RowName=TEXT("ナビの色");RowValue=V[D.DraftNavTheme.kind];Hint=TEXT("カスタムでは、右の色見本から選べます。");break;}
        case Voice: {const TCHAR* V[]={TEXT("女声＋男声"),TEXT("女声"),TEXT("男声"),TEXT("オフ")};RowName=TEXT("車内放送");RowValue=V[D.DraftAnnouncementMode];Hint=TEXT("女声＋男声では、発車後を女声、到着前を男声で流します。");break;}
        case ot::settings::Radio: RowName=TEXT("輸送障害の会話音声");RowValue=Yes(D.DraftRadio!=0);Hint=TEXT("運転士、指令、車掌の会話を声で流します。オフでも字幕は出ます。");break;
        case ot::settings::Pointing: RowName=TEXT("運転士の指差喚呼");RowValue=Yes(D.DraftPointing!=0);Hint=TEXT("「出発、進行」「次駅、停車」など、運転士の確認の声を流します。");break;
        case ReadLimit: RowName=TEXT("制限速度の読み上げ");RowValue=Yes(D.DraftReadLimit!=0);Hint=TEXT("制限が変わる前と、変わったときに声で知らせます。");break;
        case ot::settings::Wheel: {const TCHAR* V[]={TEXT("オフ"),TEXT("上で力行"),TEXT("下で力行")};RowName=TEXT("マスコンのホイール操作");RowValue=V[D.DraftWheel];Hint=TEXT("マウスのホイールでノッチを動かします。");break;}
        case Incident: {const TCHAR* V[]={TEXT("なし"),TEXT("ときどき"),TEXT("多い")};RowName=TEXT("輸送障害");RowValue=V[D.DraftIncidents];Hint=TEXT("抑止や徐行などの出来事。次の運転から変わります。");break;}
        case ot::settings::Measure: RowName=TEXT("走行ベンチマーク");RowValue=TEXT("F8    武蔵小杉 → 西大井");Hint=TEXT("実際に走らせて速さを測ります。Enter で始まります。");break;
        default:RowName=TEXT("ナビの色");Hint=TEXT("← → で色を細かく変えられます。");break;
        }
    };
    const float Wide=Panel::listW(Page);
    for(int i=0;i<Pages[Page].count;++i) {
        const int R=Pages[Page].rows[i];
        const float RX=X+Panel::ListX,RY=Y+Panel::ListY+i*Panel::RowH;
        const bool On=R==D.SettingsRow;
        Read(R);
        if(On)Box(RX,RY,Wide,Panel::RowH-4,8,Lit);
        else Rect(RX+14,RY+Panel::RowH-3,Wide-28,1,Dim*.6f);
        Label(RowName,RX+16,RY+9,On?Paper:Muted,1.3f);
        const float Mid=RX+Wide*.73f;
        Center(RowValue,Mid,RY+19,On?Teal:Paper,1.26f);
        if(On) {
            Center(TEXT("‹"),RX+Wide*.49f,RY+18,Teal,1.8f);
            Center(TEXT("›"),RX+Wide*.97f,RY+18,Teal,1.8f);
        }
    }
    Read(D.SettingsRow);
    Rect(X+Panel::ListX+14,Y+Panel::HintY,3,34,Teal);
    FitField(Hint,X+Panel::ListX+28,Y+Panel::HintY+17,1.18f,Wide-40,Paper,Mode->CaptionFont);
    Center(TEXT("Q E  ページ      ↑ ↓  選択      ← →  変更      BS  画質を初期値に"),X+Panel::Wide*.5f,Y+Panel::High-20,Muted,1.12f);
    if(Page==0) {
#include "ResolutionGuide.inl"
    }
    if(Page==2) {
#include "NavPickerView.inl"
    }
}
