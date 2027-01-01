            // Roof supports and lighting are anchored to the same platform
            // slabs as the gate faces, including the centre road at Shin-
            // Yokohama. Do not carry any roof past the last station bay.
            if(ot::rail::sagami::modernGates(StopId) && (NakaSO || HiyoshiSO || ShinYokoSO)){
                for(int TokyuBay=0;TokyuBay<Sections;++TokyuBay){
                    const float XTK=StopX-20.f*TokyuBay;
                    if(ShinYokoSO){
                        // Join the pairs of lit ceiling soffits over the
                        // shared turnback road without adding a fourth track.
                        for(float DxTK:{-5.f,5.f}){
                            Place(TC_Viaduct,XTK+DxTK,Central,6.94f,0,.49f,Width-.42f,.54f);
                            Place(TC_Trim,XTK+DxTK,Central,6.61f,0,.61f,Width-.5f,.13f);
                        }
                    }
                    for(int IsleTK=0;IsleTK<Layout.platforms;++IsleTK){
                        const float YTK=float(Layout.slabs[IsleTK]);
                        if(ShinYokoSO){
                            for(float DyTK:{-1.4f,1.4f})
                                Place(TC_Trim,XTK,YTK+DyTK,6.265f,0,20.01f,.18f,.11f);
                            continue;
                        }
                        // Lighting underneath the Hiyoshi deck, braced
                        // transverse ribs under the Nakameguro canopy.
                        const float HeightTK=HiyoshiSO?6.14f:5.53f;
                        for(float DyTK:{-2.11f,2.11f})
                            Place(TC_LED,XTK,YTK+DyTK,HeightTK,0,19.46f,.094f,.062f);
                        for(float DxTK:{-5.f,5.f})
                            Place(TC_Trim,XTK+DxTK,YTK,HeightTK+.225f,0,.185f,5.17f,.324f);
                        if(NakaSO){
                            // The paired tracks between these islands are
                            // the Hibiya Line. Its silver fascia faces inward.
                            const float InnerTK=IsleTK?-1.f:1.f;
                            Place(TC_Inox,XTK,YTK+2.35f*InnerTK,5.645f,0,20.f,.234f,.142f);
                            Place(TC_Tobu,XTK,YTK-2.35f*InnerTK,5.645f,0,20.f,.234f,.142f);
                        }
                    }
                }
            }
