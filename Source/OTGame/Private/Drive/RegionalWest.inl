    // Included inside regional::Car. Share the apertures, lights, wheel
    // axles, materials and OTD3 writer rather than duplicating coach bodies.
    void westRoof(bool pan){
        if(model==Model::Kasuga75){
            for(double s:{-1.,1.}){
                box(Iron,4.*s,0,3.69,2.62,1.67,.18);
                box(Metal,4.*s,0,3.822,2.55,1.625,.177);
                for(int i=-4;i<=4;++i)box(Iron,4.*s+i*.228,0,3.92,.073,1.34,.018);
            }
            rod(Iron,{6.02,-.572,3.568},{6.02,-.572,3.934},.095,8);
            return;
        }
        if(night){
            for(double s:{-1.,1.}){
                box(Iron,s*7.44,0,3.734,2.19,1.82,.211);
                box(Metal,s*7.44,0,3.898,2.1,1.79,.132);
                for(int j=-3;j<=3;++j)box(Iron,s*7.44+.222*j,0,3.979,.087,1.48,.016);
            }
            return;
        }
        const bool dispersed=limited(model) || model==Model::Hok475;
        const int count=dispersed?(pan?3:5):1;
        for(int k=0;k<count;++k){
            const double x=dispersed?(k-1.9)*2.22+(pan?1.9:0.):0.;
            const double l=dispersed?1.06:4.24;
            box(Iron,x,0,3.684,l,1.44,.109);
            box(Metal,x,0,3.825,l-.07,1.375,.21);
            for(int j=-1;j<=1;++j)box(Iron,x,.283*j,3.942,l*.75,.108,.019);
        }
        if(pan){
            diamond(-5.71);
            if(limited(model))diamond(5.72);
            for(int k=0;k<3;++k){
                rod(Body,{-3.96+k*.41,.339,3.604},{-3.96+k*.41,.339,4.06},.104,8);
                rod(Iron,{-3.96+k*.41,.339,4.06},{-3.96+k*.41,.339,4.121},.076,6);
            }
        }
    }
    void diamond(double x,double drop=0.){
        for(double s:{-1.,1.}){
            for(double y:{-.454,.454}){
                rod(Body,{x+s*.817,y,3.586-drop},{x+s*.817,y,3.929-drop},.082);
                rod(Iron,{x+s*.182,y,3.922-drop},{x+s*1.063,y,4.456},.037);
                rod(Iron,{x+s*1.063,y,4.456},{x+s*.137,y,5.004},.031);
            }
            box(Iron,x,s*.454,3.903-drop,2.03,.083,.086);
            box(Seal,x+s*.14,0,5.034,.083,1.722,.057);
        }
    }
    // Panoramic end windows turn around the front corners on the older
    // dual-voltage units. The 75 has a recessed black mask and rectangular
    // clusters below the orange belt instead of the two round JNR housings.
    void westFace(bool head){
        const bool jr=model==Model::Kasuga75;
        const double x=half-.39;
        const auto point=[&](double y,double z){
            const double f=std::abs(y/width);
            const double recess=std::clamp((z-1.835)*.063,0.,.1);
            return Pt{x+(jr?.158:.214)*(1.-f*f*f*f)-recess*(1.-f),y,z};
        };
        const auto area=[&](Finish m,double a,double b,double lo,double hi){
            quad(m,point(a,lo),point(a,hi),point(b,hi),point(b,lo),Ax,m!=Pane);
        };
        const double low=jr?1.94:1.978,cap=jr?3.02:2.984;
        const Finish mask=jr?Seal:model==Model::Hok475?Stripe:Body;
        for(double s:{-1.,1.}){
            const double cut[]={0.,.326,.391,.445,.93,1.16,1.32,width};
            for(int k=0;k<7;++k){
                const double l=cut[k]*s,r=cut[k+1]*s;
                area(Body,l,r,1.,1.38);
                area(model==Model::Hok413?Stripe:Body,l,r,1.38,1.625);
                area(jr || model==Model::Hok413?Stripe:Body,l,r,1.625,1.781);
                area(mask,l,r,1.781,low);
                area(!k || (k>=3 && k<6)?Pane:mask,l,r,low,cap);
                area(mask,l,r,cap,3.1);
                area(jr?Accent:Body,l,r,3.1,3.34);
                if(k>=3 && k<6)for(double h:{low,cap})
                    rod(Seal,point(l,h)+Ax*.012,point(r,h)+Ax*.012,.024);
            }
            for(double y:{.394*s,1.32*s})rod(Seal,point(y,low)+Ax*.012,point(y,cap)+Ax*.012,.021);
            rod(Metal,point(.399*s,1.211)+Ax*.024,point(.399*s,1.771)+Ax*.024,.019);
            rod(Seal,point(.549*s,low)+Ax*.036,point(1.14*s,low+.144)+Ax*.031,.016);
            rod(Seal,point(.94*s,low+.071)+Ax*.039,point(1.239*s,low+.188)+Ax*.034,.021);
            for(int k=0;k<6;++k){
                const auto l=shoulder(x,s,k),r=shoulder(x,s,k+1);
                const auto a=point(l.y,3.34),b=point(r.y,3.34);
                const auto u=Pt{a.x,l.y,l.z},v=Pt{b.x,r.y,r.z};
                quad(Body,l,r,v,u,Az);quad(Body,a,b,v,u,Ax,true);
            }
            const double ly=jr?.998:1.087;
            const auto lens=point(s*ly,jr?1.502:1.542);
            if(jr)box(Seal,lens.x+.015,lens.y,lens.z,.121,.484,.202);
            for(double k:{-.090,.09}){
                const double tint=jr?1.:0.;
                if(!jr && k>0.)continue;
                const Pt at=lens+Pt{.064*tint,k*s*tint,0.};
                // 475 kept large incandescent lamps; 413/415-800 use
                // smaller sealed-beam units in the same panoramic face.
                const double housing=jr?.082:model==Model::Hok475?.146:.118;
                rod(Seal,at-Ax*.018,at+Ax*.049,housing,12);
                rod(head?Head:Metal,at+Ax*.048,at+Ax*.056,
                    jr?.07:model==Model::Hok475?.104:.084,12);
            }
            const auto mark=point(s*1.098,1.218);
            rod(Seal,mark,mark+Ax*.048,.087,10);
            rod(head?Seal:Tail,mark+Ax*.046,mark+Ax*.059,.064,10);
            quad(Iron,point(s*.34,1.045),point(s*1.354,1.045),{x,s*1.224,.304},{x+.12,s*.365,.304},Ax,true);
            if(!jr)rod(Body,{x+.154,s*.512,.353},{x+.018,s*1.23,.353},.033);
        }
        box(Seal,x+.182,0.,3.108,.154,.812,.192);
        box(Metal,x+.233,0.,1.05,.201,.91,.065);
        if(model==Model::Hok413)box(Seal,x-.689,width+.008,3.124,.558,.037,.171);
    }
    // KuHa 481-200 / 489-200 gangway ends. The driver looks over the
    // recessed gangway cover, through the pair of elevated windscreens.
    void highCab(double join,bool head){
        const double x=half-.284;
        const bool yokokawa=model==Model::Limited489;
        const auto corner=[&](double y,double z){
            const double yy=std::abs(y)/width;
            const double recess=.48*std::clamp((z-2.675)/1.01,0.,1.);
            return Pt{x-recess-.431*yy*yy*yy,y,z};
        };
        for(double s:{-1.,1.}){
            const double cut[]={0.,.049,.453,.855,1.129,1.287,width};
            for(int i=0;i<6;++i){
                const double l=s*cut[i],r=s*cut[i+1];
                const auto face=[&](Finish m,double lo,double hi){
                    quad(m,corner(l,lo),corner(r,lo),corner(r,hi),corner(l,hi),Ax,m!=Pane);
                };
                face(Iron,.418,1.072);
                face(Body,1.072,1.306);
                face(Stripe,1.306,1.664);
                face(Body,1.664,2.566);
                face(Stripe,2.566,2.803);
                face(i==0 || i==5?Body:Pane,2.803,3.703);
                face(Body,3.703,3.838);
                for(double h:{2.803,3.703})rod(Seal,corner(l,h)+Ax*.008,corner(r,h)+Ax*.008,.034);
            }
            // Tapered side cheeks and crew access.
            const auto sideWall=[&](Finish m,double lo,double hi){
                quad(m,{join,width*s,lo},corner(width*s,lo),corner(width*s,hi),{join,width*s,hi},Ay*s,m!=Pane);
            };
            sideWall(Body,1.028,1.231);sideWall(Stripe,1.231,1.39);sideWall(Body,1.39,2.803);
            sideWall(Pane,2.803,3.684);sideWall(Body,3.684,3.838);
            for(double t:{.26,1.04})box(Body,join+t,s*(width-.01),2.471,.067,.057,2.59);
            for(int j=0;j<6;++j){
                const auto a=shoulder(join,s,j),b=shoulder(join,s,j+1);
                quad(Metal,a,b,corner(b.y,3.838),corner(a.y,3.838),Az,true);
            }
            const auto lamp=corner(s*1.035,1.578);
            box(Seal,lamp.x+.015,lamp.y,lamp.z,.166,.432,.246);
            for(double d:{-.085,.085}){
                const auto p=lamp+Pt{.094,s*d,0.};
                rod(d<0.?(head?Head:Metal):(head?Seal:Tail),p,p+Ax*.023,.081,12);
            }
            rod(Seal,corner(.26*s,2.824)+Ax*.037,corner(1.032*s,2.942)+Ax*.037,.018);
            rod(Metal,{x+.032,.431*s,1.094},{x+.032,.431*s,2.591},.019);
            if(yokokawa)for(int j=0;j<3;++j)rod(Seal,{x+.018,s*(.613+.16*j),.997},{x-.041,s*(.693+.16*j),.456},.039);
        }
        box(Seal,x+.03,0,1.884,.097,.788,.74);
        box(Light,x+.086,0,1.884,.016,.696,.586);
        box(Stripe,x+.099,0,1.91,.014,.56,.067);
        box(Body,x-.695,0,3.869,.846,.659,.221);
        for(double s:{-1.,1.})rod(head?Head:Metal,{x-.279,.146*s,3.87},{x-.238,.146*s,3.87},.086,10);
        box(Iron,join+1.05,0,1.819,2.12,2.44,.186);
    }
    void machineRoom(){
        // EF81: end cab on both sides, centre equipment room and three
        // two-axle trucks. Coach portals must never be cut into this shell.
        const double a=half-.401;
        box(Iron,0,0,1.111,a*2,2.771,.214);
        box(Accent,0,0,1.393,a*2,2.869,.351);
        box(Accent,0,0,3.312,a*2,2.87,.276);
        for(double s:{-1.,1.}){
            for(int j=0;j<6;++j){
                quad(Metal,shoulder(-a,s,j),shoulder(a,s,j),shoulder(a,s,j+1),
                    shoulder(-a,s,j+1),{0,s,1},true);
                for(double d:{-1.,1.})
                    triangle(Accent,{d*a,0,3.34},shoulder(d*a,s,j),shoulder(d*a,s,j+1),Ax*d);
            }
            const double y=s*width;
            box(Accent,0,y-s*.033,2.384,12.34,.064,1.77);
            for(int j=-3;j<=3;++j){
                const double x=1.674*j;
                box(Iron,x,y,2.225,1.237,.036,1.175);
                for(int k=-5;k<=5;++k)box(Accent,x,y+s*.041,2.225+.097*k,1.182,.052,.046);
                box(Seal,x,y,3.014,1.115,.045,.306);
            }
            for(double d:{-1.,1.}){
                const double x=(a+6.17)*.5*d;
                const double len=a-6.17;
                box(Accent,x,y-s*.028,1.897,len,.063,.764);
                box(Accent,x,y-s*.028,3.212,len,.063,.163);
                for(double p:{6.21,7.061,7.557,a-.051})box(Accent,p*d,y-s*.024,2.723,.116,.066,1.025);
                plane(Pane,{x,y-s*.033,2.707},Ax*(len*.5),Az*.443,Ay*s);
                rod(Metal,{6.829*d,y+s*.049,1.311},{6.829*d,y+s*.049,2.168},.017);
            }
            const double f=s*a;
            box(Accent,f,0,1.729,.076,width*2.,1.106);
            box(Body,f+.044*s,0,2.185,.036,width*2.,.136);
            box(Accent,f,0,3.223,.087,width*2.,.271);
            for(double col:{0.,width-.097,-width+.097})box(Accent,f,col,2.689,.088,col==0.?.075:.192,.876);
            for(double d:{-1.,1.}){
                plane(Pane,{f,.694*d,2.688},Ay*.657,Az*.4,Ax*s);
                box(Seal,f+.016*s,.713*d,3.157,.185,1.214,.067);
                rod(Seal,{f+.063*s,.234*d,2.334},{f+.063*s,1.16*d,2.471},.019);
                const Pt lens={f+.053*s,1.026*d,3.415};
                rod(Seal,lens-Ax*(.183*s),lens+Ax*(.046*s),.146,12);
                rod(s>0.?Head:Metal,lens+Ax*(.042*s),lens+Ax*(.058*s),.106,12);
                rod(Seal,{f,1.045*d,1.561},{f+.093*s,1.045*d,1.561},.089,10);
                box(Iron,f+.084*s,.932*d,.68,.276,.91,.706);
                box(Metal,f+.123*s,.879*d,1.124,.283,1.048,.106);
            }
            diamond(5.944*s);
            for(int i=0;i<3;++i)rod(Body,{s*(3.89-.46*i),.35,3.53},{s*(3.89-.46*i),.35,4.049},.107,8);
            box(Iron,0,.451*s,3.794,4.58,.766,.361);
            for(int j=-9;j<=9;++j)box(Metal,j*.217,.451*s,3.989,.084,.704,.037);
        }
        wheels();
        for(double side:{-1.,1.}){
            box(Iron,0,.935*side,.716,3.094,.437,.388);
            for(double x:{-1.251,1.251}){
                rod(Iron,{x,.531*side,.49},{x,.689*side,.49},.49,16);
                rod(Metal,{x,.689*side,.49},{x,.7*side,.49},.38,12);
                rod(Seal,{x,.781*side,.49},{x,1.221*side,.49},.132,10);
            }
        }
    }
    void west(std::string_view role){
        if(night && role=="End"){machineRoom();return;}
        const bool head=role=="End",tail=role=="Rear",cab=head || (tail && !night);
        const double a=-half+.39,b=cab && limited(model)?half-3.21:half-.39;
        saloon(a,b,cab,false);
        endWall(-1.,false,false,false);
        if(cab){
            if(limited(model))highCab(b,head);
            else westFace(head);
        }else{
            endWall(1.,false,false,false);
            if(night && tail){
                box(Body,b+.183,0,2.137,.182,.881,2.014);
                box(Seal,b+.277,0,2.505,.022,.601,.765);
                box(Light,b+.293,0,1.623,.043,.648,.278);
                for(double y:{-.984,.984})rod(Tail,{b,y,1.416},{b+.089,y,1.416},.081,10);
            }
        }
        wheels();
        westRoof(role=="Pan");
    }
