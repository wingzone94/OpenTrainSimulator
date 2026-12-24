                // Pointer: tabs, rows, their two arrows and the colour field.
                bool Accept=false;
                if(!Scripted && FSlateApplication::IsInitialized()) {
                    using ColourField=ot::nav::Picker;
                    using Panel=ot::settings::Panel;
                    const bool Holding=PC->IsInputKeyDown(EKeys::LeftMouseButton) ||
                        FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
                    const bool Began=Holding && !D.MenuButtonDown;
                    float PX=0,PY=0;
                    if(!Holding)D.PickerDrag=ColourField::None;
                    else if(FOTDrive::Pointer(Client,PX,PY) || D.PickerDrag!=ColourField::None) {
                        const FIntPoint Pixels=Client->Viewport->GetSizeXY();
                        const float Unit=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
                        const float LX=PX/Unit-(Pixels.X/Unit-Panel::Wide)*.5f,LY=PY/Unit-(Pixels.Y/Unit-Panel::High)*.5f;
                        const int Page=ot::settings::pageOf(D.SettingsRow);
                        if(Page==2 && Custom) {
                            if(Began)D.PickerDrag=ColourField::hit(LX-Panel::SideX,LY-Panel::SideY);
                            ColourField::drag(D.DraftNavTheme,D.PickerDrag,LX-Panel::SideX,LY-Panel::SideY);
                        }
                        if(Began && D.PickerDrag==ColourField::None) {
                            using Touch=ot::settings::Touch;
                            const auto Hit=ot::settings::touch(Page,LX,LY);
                            if(Hit.what==Touch::Tab)D.SettingsRow=ot::settings::rowAt(Hit.index,0);
                            if(Hit.what==Touch::Row || Hit.what==Touch::Less || Hit.what==Touch::More)
                                D.SettingsRow=ot::settings::rowAt(Page,Hit.index);
                            if(Hit.what==Touch::Less)Delta=-1;
                            if(Hit.what==Touch::More)Delta=1;
                            if(Hit.what==Touch::Accept)Accept=true;
                            if(Hit.what==Touch::Close) {
                                D.MenuButtonDown=true;D.SettingsOpen=false;D.HudPref.open();return;
                            }
                        }
                    }
                    D.MenuButtonDown=Holding;
                }
