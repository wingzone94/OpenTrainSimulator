    if(D.Benchmark.active()) {
        const auto& B=D.Benchmark;
        using Phase=FOTMenuBenchmark::Phase;
        const float X=Width*.5f-484,Y=Height*.5f-262;
        if(B.driving()) {
            const bool Live=B.phase==Phase::Measure;
            const float T=float(B.course.position());
            const float Left=Width*.5f-318.f;
            Box(Left,22,636,74,10,Pane);
            Label(FString::Printf(TEXT("%d / 5     %s"),B.index+1,*B.label(B.index)),Left+19,32,Paper,1.52f);
            const auto I=B.inner(B.index),Out=B.outer(B.index);
            Label(FString::Printf(TEXT("%d × %d   →   %d × %d     %d / 3"),I.X,I.Y,Out.X,Out.Y,B.repetition+1),
                Left+20,62,Muted,1.14f);
            const auto& O=B.option();
            const float Progress=Live?FMath::Clamp((T-18460.f)/1590.f,0.f,1.f):
                B.phase==Phase::Approach?T/18460.f:0.f;
            const FString Stage=Live?FString::Printf(TEXT("測定中    %.0f m  /  1,590 m"),Progress*1590.f):
                B.phase==Phase::Approach?TEXT("出発位置を準備中"):TEXT("出力と初回描画を確認中");
            Label(Stage,Left+368,35,Teal,1.29f);
            Label(FString::Printf(TEXT("目標 %d fps     Esc  取消"),O.fps()),Left+368,62,Muted,1.14f);
            Rect(Left+11,93,614*Progress,3,Teal);
            return;
        }
        Rect(0,0,Width,Height,FLinearColor(.002f,.007f,.014f,.73f));
        Box(X,Y,968,524,18,FLinearColor(.009f,.019f,.033f,.981f));
        Label(TEXT("走行ベンチマーク"),X+39,Y+29,Paper,2.24f);
        Label(TEXT("武蔵小杉   →   西大井      ／      昼・晴天・運転席"),X+552,Y+42,Teal,1.24f);
        Rect(X+40,Y+91,887,1,Muted*.41f);
        if(B.phase==Phase::Offer) {
            Label(TEXT("運転を一時保留し、同じ区間を15回走ります"),X+42,Y+116,Paper,1.72f);
            Label(TEXT("各3回の実提示を測定します。所要時間は約60分です。"),X+42,Y+161,Muted,1.34f);
            for(int j=0;j<3;++j) {
                const auto& ModeInfo=OTQualityModes[j];
                const auto Size=B.outer(j==0?0:j==1?1:3);
                const float LineY=Y+218+j*40;
                Label(UTF8_TO_TCHAR(ModeInfo.Label),X+44,LineY,Paper,1.48f);
                Label(FString::Printf(TEXT("%d × %d    /    %d fps"),Size.X,Size.Y,ModeInfo.MaxFps),X+255,LineY,Paper,1.33f);
                Label(j?TEXT("TAA 100%     ＋     TAAU 80%"):TEXT("TAA 100%"),X+551,LineY,Teal,1.34f);
            }
            Label(TEXT("測定中は上限を解除します。ウィンドウの移動・サイズ変更・撮影は避けてください。"),X+43,Y+362,Muted,1.23f);
            Label(D.World.UsesBakedShadows()?TEXT("このMacでは全モードで固定陰影を使用します。負荷が高まると保護停止します。"):
                  TEXT("キャンセルすると現在の設定と運転に戻ります。結果を選択したときだけ保存します。"),X+43,Y+393,Muted,1.23f);
            Box(X+41,Y+450,228,47,9,FLinearColor(.047f,.235f,.244f));
            Center(TEXT("Enter    測定開始"),X+155,Y+473,Teal,1.39f);
            Label(TEXT("Esc    設定に戻る"),X+309,Y+461,Paper,1.24f);
        } else if(B.phase==Phase::Review) {
            const TCHAR* Names[]={TEXT("平均 fps"),TEXT("1% Low"),TEXT("p95 ms"),TEXT("p99 ms"),TEXT("点数"),TEXT("判定")};
            for(int k=0;k<6;++k)Center(Names[k],X+348+96*k,Y+123,Muted,1.16f);
            for(int j=0;j<ot::bench::Count;++j) {
                if(!B.board.results[j])continue;
                const auto& Out=*B.board.results[j];
                const float LineY=Y+168+j*45;
                if(B.row==j)Box(X+27,LineY-20,913,41,7,FLinearColor(.035f,.167f,.194f));
                Label(B.label(j),X+43,LineY-11,B.row==j?Teal:Paper,1.21f);
                auto Value=[&](float K,double N,bool Ok){
                    Center(FString::Printf(TEXT("%.2f"),N),X+348+96*K,LineY,Ok?Paper:Gold,1.23f);
                };
                Value(0,Out.median.mean,Out.mean);Value(1,Out.median.low,Out.low);
                Value(2,Out.median.p95,Out.p95);Value(3,Out.median.p99,Out.p99);
                Center(FString::Printf(TEXT("%.1f"),Out.score),X+732,LineY,Paper,1.31f);
                Center(!Out.stable?TEXT("停止あり"):!Out.pass()?TEXT("未達"):!B.board.measured(j)?TEXT("比較未達"):
                       B.board.eligible(j)?TEXT("合格"):TEXT("画質未確認"),X+828,LineY,
                       B.board.eligible(j)?Teal:Gold,1.16f);
            }
            const int Best=B.board.best();
            Label(Best>=0?FString(TEXT("おすすめ    "))+B.label(Best):
                B.board.anyMeasured()?FString(TEXT("画質の確認を待っています")):FString(TEXT("目標未達")),
                X+43,Y+399,Best>=0?Teal:Gold,1.51f);
            if(!B.reason.IsEmpty())Label(B.reason,X+390,Y+401,Red,1.17f);
            Label(TEXT("↑ ↓  選択       Q  画質の確認       Enter  合格した構成を保存       Esc  変更せず戻る"),X+43,Y+464,Paper,1.18f);
        } else if(B.phase==Phase::Visual) {
            Label(B.label(B.row),X+41,Y+115,Teal,1.62f);
            Label(TEXT("別撮りの走行映像で確認できた項目だけを選択してください。"),X+40,Y+165,Muted,1.26f);
            const TCHAR* Items[]={TEXT("架線とレールの細線が消えたりちらついたりしない"),
                TEXT("並走車の窓枠や柱に残像がない"),TEXT("信号が欠けず、標識と停止位置目標を判読できる"),
                TEXT("橋とトンネルで反射や明るさが急変せず、500 m境界で輪郭が跳ねない"),
                TEXT("昼晴天・夕曇り・夜雨の映像とこのモードの陰影を確認した")};
            for(int k=0;k<5;++k) {
                if(k==B.question)Box(X+32,Y+209+k*41,874,39,6,FLinearColor(.032f,.145f,.18f));
                Label(B.checked[B.row]&(1<<k)?TEXT("確認済"):TEXT("未確認"),X+46,Y+217+k*41,
                    B.checked[B.row]&(1<<k)?Teal:Gold,1.2f);
                Label(Items[k],X+151,Y+217+k*41,Paper,1.26f);
            }
            Label(TEXT("↑ ↓  選択       Enter  確認を切り替え       Esc  結果に戻る"),X+43,Y+464,Paper,1.18f);
        } else {
            const bool Reset=B.phase==Phase::Restore;
            Label(Reset?TEXT("元の運転を復元しています"):B.protectedStop?TEXT("保護停止"):TEXT("測定無効"),
                X+42,Y+154,Reset?Teal:Gold,2.21f);
            if(!Reset) {
                Label(B.reason,X+44,Y+230,Paper,1.47f);
                Label(TEXT("この走行は採点と推薦に使いません。設定は変更していません。"),X+44,Y+281,Muted,1.35f);
                Label(TEXT("Enter    設定に戻る"),X+44,Y+457,Teal,1.36f);
            }
        }
        return;
    }
