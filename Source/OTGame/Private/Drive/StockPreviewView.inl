        if(D.SoundRow>=0){
            const float Left=(Width-1280.f)*.5f;
            const auto& FX=ot::audio::soundList[D.SoundRow];
            constexpr int N=int(std::size(ot::audio::soundList));
            TArray<int> Kept;
            for(int i=0;i<N;++i)if(ot::audio::soundIn(i,D.SoundArea))Kept.Add(i);
            const int KeptAt=FMath::Max(0,Kept.Find(D.SoundRow)),KeptAll=Kept.Num();
            const int Start=FMath::Clamp(KeptAt-4,0,FMath::Max(0,KeptAll-9));
            Rect(0,0,Width,Height,FLinearColor(.002f,.005f,.014f,.81f));
            Box(Left+85,Y+54,1110,608,21,Midnight);
            Label(TEXT("車両の音を聴く"),Left+116,Y+80,Paper,2.23f);
            Label(FString::Printf(TEXT("%d  /  %d"),KeptAt+1,KeptAll),Left+482,Y+93,Sea,1.39f);
            Box(Left+1006,Y+78,146,46,8,Lead);
            Center(TEXT("Esc   戻る"),Left+1079,Y+101,Paper,1.32f);
            for(int i=0;i<int(std::size(ot::audio::soundAreas));++i){
                const bool On=i==D.SoundArea;
                Box(Left+116+i*126,Y+126,120,34,8,On?Paper:Lead);
                Center(UTF8_TO_TCHAR(ot::audio::soundAreas[i]),Left+176+i*126,Y+143,On?Midnight:Secondary,1.06f);
            }
            for(int i=0;i<FMath::Min(9,KeptAll);++i){
                const bool Chosen=Start+i==KeptAt;
                Box(Left+116,Y+171+48*i,508,46,5,Chosen?Sea:Lead);
                FitField(UTF8_TO_TCHAR(ot::audio::soundList[Kept[Start+i]].name),Left+134,Y+194+48*i,1.32f,462,Chosen?Midnight:Paper,Mode->BodyFont);
            }
            if(KeptAll>9)Rect(Left+633,Y+171+430.f*Start/KeptAll,3,430.f*9/KeptAll,Secondary);
            Label(TEXT("選択中の車両"),Left+678,Y+177,Sea,1.2f);
            FitField(UTF8_TO_TCHAR(FX.name),Left+678,Y+242,1.85f,450,Paper,Mode->BodyFont);
            Box(Left+678,Y+310,214,67,9,Lead); Box(Left+910,Y+310,214,67,9,Lead);
            Center(TEXT("←   ドア開"),Left+785,Y+343,Paper,1.5f);
            Center(TEXT("ドア閉   →"),Left+1017,Y+343,Paper,1.5f);
            const bool On=D.World.Audio.HornRequested();
            Box(Left+678,Y+401,446,69,9,On?Sea:Lead);
            Center(TEXT("Space    警笛"),Left+901,Y+435,On?Midnight:Sea,1.66f);
            Label(D.World.Quiet?TEXT("音声オフ    U で音を出す"):TEXT("Space を押している間、警笛が鳴ります。"),Left+678,Y+496,Gold,1.21f);
            Label(TEXT("すべてゲーム用の合成音です。"),Left+678,Y+540,Secondary,1.15f);
            Label(TEXT("↑ ↓   車両を選択      Q E   地域      Page Up・Page Down   ページ移動"),Left+116,Y+618,Secondary,1.14f);
            return;
        }
