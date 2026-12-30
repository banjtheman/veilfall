// Use the same inlaid brass and letter atlas as the observatory. All hot
// zones share the paint layout, including the narrow portrait arrangement.
namespace Sanctuary
{
static C ArtColor(int I)
{
    static const C Tints[]={Gold,C(.32,.85,1),C(1,.29,.43),C(.69,.52,1),Gold,Sea,C(1,.66,.77),Gold};
    return Tints[I];
}
static FTile ArtIcon(int I)
{
    static const FTile Tiles[]={Blade,Plume,Gleam,Ward,Orbit,Wing,Gem,Heron};
    return Tiles[I];
}
struct FBookLayout
{
    float S,X,Y,Right;
    bool Small;
    FBookLayout(float W,float H)
    {
        Small=W/H<1.22f;
        S=FMath::Min(H/(Small?936.f:780.f),W/(Small?462.f:1050.f));
        X=Small?W/(2*S):FMath::Max(260.f,W/(2*S)-290.f);
        Right=Small?X:W/(2*S)+236;
        Y=H/(2*S);
    }
    float Top()const{return Y-(Small?394:302);}
    float Row(int I)const{return Top()+177+I*86;}
    int Hit(float U,float V,bool Log) const
    {
        const float L=U/S-X, H=V/S;
        if(FMath::Abs(H-Top())<=33&&FMath::Abs(L)<212)return L<0?8:9;
        if(FMath::Abs(H-(Y+(Small?414:311)))<29&&FMath::Abs(L)<221)return L<0?10:11;
        if(Log)
        {
            if(FMath::Abs(L)<211)for(int I=0;I<4;++I)if(FMath::Abs(H-Row(I))<=39)return I;
        }
        else for(int I=0;I<8;++I)
            if(FMath::Abs(H-Row((I/4)*2))<=48&&FMath::Abs(L-((I%4)-1.5f)*103)<49)return I;
        return -1;
    }
};
static void RelicIcon(FBrush& B,int Slot,float X,float Y,float Size,C Hue)
{
    if(Slot==4)
    {
        // A golden knot, with the same two strands as the return trail.
        for(float D:{-1.f,1.f})
        {
            B.Circle(X+D*.175f*Size,Y-D*.108f*Size,.253f*Size,1,Hue,.047f*Size);
            B.Circle(X+D*.175f*Size,Y-D*.108f*Size,.177f*Size,1,Wash(Hue,.74f),.019f*Size);
        }
        B.Star(X,Y,Size*.57f,Hue);
    }
    else B.Draw(ArtIcon(Slot),X,Y,Size,Size*(Slot==5||Slot==7?.69f:1.f),Hue);
}
static void PromptRift(FBrush& B,float X,float Y,float Time)
{
    B.Mist(X,Y,291,63);
    B.Type(TEXT("RIFT    /    MOVE"),X,Y,15,Coral,true,.5,1.6);
    B.Box(X,Y+17,174*Time/1.48,2,Coral);
}
}

bool AVeilfallHUD::BookInput(AVeilfallWalker& H,FKey K)
{
    using namespace Sanctuary;
    const bool Log=Page==EPage::Journal;
    auto& J=H.Book;
    int Command=-1;
    const int Prev=FocusRow;
    if(K==EKeys::LeftMouseButton)
    {
        int32 W=0,V=0;
        PlayerOwner->GetViewportSize(W,V);
        if(!W||!V||!PlayerOwner->GetMousePosition(MouseU,MouseV))return true;
        Command=FBookLayout(W,V).Hit(MouseU,MouseV,Log);
        if(Command<0)return true;
        if(Command<8)
        {
            FocusRow=Command;
            if(Prev==FocusRow)Command=10;
        }
    }
    if(K==EKeys::Escape||K==EKeys::BackSpace||K==EKeys::RightMouseButton||
        (K==EKeys::I&&!Log)||(K==EKeys::U&&Log)||Command==11)
    {
        MenuPage(FromPause?EPage::Pause:EPage::None,FromPause?3:0);
        return true;
    }
    if(K==EKeys::U||K==EKeys::I||Command==8||Command==9)
    {
        const bool Journal=K==EKeys::U||Command==9;
        MenuPage(Journal?EPage::Journal:EPage::Relics,Journal?J.Tracked:J.Spell);
        return true;
    }
    const int DX=K==EKeys::Left||K==EKeys::A?-1:K==EKeys::Right||K==EKeys::D?1:0;
    const int DY=K==EKeys::Up||K==EKeys::W?-1:K==EKeys::Down||K==EKeys::S?1:0;
    if(Log)FocusRow=(FocusRow+DY+DX+4)%4;
    else if(DY)FocusRow=(FocusRow+4)%8;
    else if(DX)FocusRow=4*(FocusRow/4)+(FocusRow+DX+4)%4;
    if(K==EKeys::Enter||K==EKeys::SpaceBar||Command==10)
    {
        if(Log)
        {
            if(FocusRow==3)
            {
                if(!H.Patrol.Restored||H.Trial.Active()||H.Speech>=0)return true;
                H.bEnterDeep=true;
            }
            else if(FocusRow==2&&J.Lamps==7)return true;
            H.MarkQuest(FocusRow);
            MenuPage(EPage::None);
            return true;
        }
        if(!J.Equip(FocusRow))return true;
        H.SaveJourney();
        H.Book.NoticeTime=0;
        H.Effect(SunwellSound::Bell,1.28f,.36f,true);
        FGlitchless::Track(TEXT("relic_equipped"),FString(J.Item(FocusRow)));
        UE_LOG(LogTemp,Display,TEXT("Equipped %s"),J.Item(FocusRow));
    }
    if(Prev!=FocusRow)H.Effect(SunwellSound::Navigate,.95f,.26f,true);
    Changed=FPlatformTime::Seconds();
    return true;
}

void AVeilfallHUD::DrawBook(AVeilfallWalker& H)
{
    using namespace Sanctuary;
    const auto& J=H.Book;
    const bool Log=Page==EPage::Journal;
    const FBookLayout L(Canvas->SizeX,Canvas->SizeY);
    const float X=L.X,Y=L.Y,D=L.Right;
    const bool Slim=L.Small;
    const double Now=FPlatformTime::Seconds();
    float U,V;
    if(PlayerOwner->GetMousePosition(U,V)&&(FMath::Abs(MouseU-U)>1||FMath::Abs(MouseV-V)>1))
    {
        MouseU=U;MouseV=V;
        const int Hover=L.Hit(U,V,Log);
        if(Hover>=0&&Hover<8&&Hover!=FocusRow){FocusRow=Hover;Changed=Now;}
    }
    const int Chosen=FocusRow;
    const bool Complete=Log&&(Chosen==0?H.Patrol.Restored:Chosen==1?J.Has(5):Chosen==2?J.Lamps==7:J.DeepClear);
    const bool Known=Log?Chosen!=3||H.Patrol.Restored:J.Has(Chosen);
    const bool Selected=Log?J.Tracked==Chosen:J.Wearing(Chosen);
    const int Slot=Log?(Chosen==0?7:Chosen==1?5:Chosen==2?6:3):Chosen;
    FBrush B(*this,Inlay,Canvas,L.S);
    const float Open=FMath::SmoothStep(0.,.23,Now-Opened);
    const float F=FMath::SmoothStep(0.,.18,Now-Changed);
    const C Tint=Known?ArtColor(Slot):C(.44,.58,.57);
    B.Box(B.W/2,Y,B.W,B.H,Wash(Ink,.84f));
    B.Draw(Fade,B.W*.45,Y,B.W*1.1,B.H,Wash(Ink,.97f));
    B.Draw(Ripples,B.W/2,B.H-99,B.W,303,Wash(Sea,.23f));
    B.Draw(Light,X,Y-144,897,851,C(.005,.17,.137,.31f));
    B.A=.6f+.4f*Open;
    for(int I=0;I<2;I++)
    {
        const float At=X+(I?109:-109);
        const bool Here=I==int(Log);
        B.Keycap(I?TEXT("U"):TEXT("I"),At-84,L.Top(),34,32,Here?Gold:Parchment);
        B.Type(I?TEXT("QUESTS"):TEXT("INVENTORY"),At+(I?3:22),L.Top(),20,Here?Gold:Wash(Parchment,.7f),true,.5,.65,154);
        if(Here)B.Draw(Lace,At,L.Top()+36,209,22);
    }
    if(!Slim)
    {
        B.Box(X+245,Y,1,544,Wash(Gold,.28f));
        for(int Side:{1,-1})B.Star(X+245,Y+Side*276,15,Gold);
    }
    if(!Log)
    {
        for(int Row=0;Row<2;++Row)
        {
            const float Line=L.Row(2*Row);
            B.Type(Row?TEXT("CHARMS"):TEXT("SPELLS"),X-190,Line-76,16,Gold,true,0,2);
            const int Worn=Row?J.Charm+4:J.Spell;
            B.Type(Row&&J.Charm<0?TEXT("None"):J.Item(Worn),X+190,Line-76,16,Sea,false,1,.12,212);
            for(int I=0;I<4;++I)
            {
                const int Id=4*Row+I;
                const float At=X+(I-1.5f)*103;
                const bool Hot=Id==Chosen;
                const C Hue=J.Has(Id)?ArtColor(Id):Wash(Parchment,.35f);
                if(Hot)B.Draw(Light,At,Line,164,164,Wash(Gold,.4f));
                B.Draw(Socket,At,Line,102,102);
                if(Hot)B.Draw(Orbit,At,Line,105,105,Parchment,Now*4.);
                RelicIcon(B,Id,At,Line,50,Hue);
                if(J.Wearing(Id)){B.Mark(At,Line+35,22,Sea);B.Star(At,Line+35,14,Parchment);}
                if(Hot)B.Star(At,Line-43,17,Gold);
            }
        }
    }
    else
    {
        for(int I=0;I<4;++I)
        {
            const float At=L.Row(I);
            const bool Hot=I==Chosen;
            B.Draw(Hot?Select:Shade,X,At,426,73,Hot?C::White:Wash(Ink,.73f));
            B.Draw(ArtIcon(I==0?7:I==1?5:I==2?6:3),X-164,At,39,I<2?28:39,Hot?Ink:Gold);
            B.Type(J.Quest(I),X-125,At,19,Hot?Ink:Parchment,false,0,.35,243,!Hot);
            if(J.Tracked==I)B.Mark(X+161,At,24,Sea);
        }
    }
    const float Mid=Slim?Y+119:Y-99;
    const float R=Slim?73:159;
    B.Draw(Light,D,Mid,4.8*R,4.8*R,Wash(Tint,.19f+.04f*sin(Now*2)));
    B.Draw(Orbit,D,Mid,R*2.1,R*2.1,Wash(Gold,.54f),Now*3.4);
    B.Draw(Orbit,D,Mid,R*1.68,R*1.68,Wash(Tint,.53f),-Now*4.1);
    for(int I=0;I<8;I++)
    {
        const float T=I*UE_PI/4.f+Now*.0593f;
        B.Star(D+R*cos(T),Mid+R*sin(T),I%2?9:15,Gold);
    }
    const float Size=R*(1.06f+.11f*(1-F));
    RelicIcon(B,Slot,D,Mid+3*sin(Now*1.6),Size,Tint);
    const float Base=Slim?Y+229:Y+106;
    B.Type(Log?J.Quest(Chosen):J.Item(Chosen),D,Base,Slim?25:31,Parchment,true,.5,1.5,417);
    B.Draw(Lace,D,Base+32,332,28,Wash(Gold,.78f));
    FString Detail,State,Action;
    if(Log)
    {
        const int Count=H.Patrol.Cleared();
        switch(Chosen)
        {
            case 0:
                State=H.Patrol.Restored?TEXT("Bell restored"):FString::Printf(TEXT("%d / 3 guardians"),Count);
                Detail=H.Patrol.Restored?TEXT("The echo stays with you."):Count==3?TEXT("Call the Heron at the lake."):
                    H.bHeardSena||Count?TEXT("Recover the notes at Sunwell Lake."):TEXT("Find Sena beneath the crystal.");
                break;
            case 1:
                State=TEXT("14 gates   /   39 seconds");
                Detail=TEXT("Start at the spillway. Burst with K.");break;
            case 2:
                State=FString::Printf(TEXT("%d / 3 lanterns"),J.Lit());
                Detail=Complete?TEXT("The valley is bright again."):TEXT("Defeat the shade at each blue flame.");break;
            default:
                State=Complete?TEXT("Undertow broken"):TEXT("Four battles   /   Living rifts");
                Detail=Known?TEXT("Dodge the rifts between strikes."):TEXT("Restore the last bell to enter.");break;
        }
        Action=Chosen==3?(Known?(H.Trial.Active()||H.Speech>=0?TEXT("Busy"):TEXT("Begin")):TEXT("Locked")):
            Chosen==2&&Complete?TEXT("Complete"):TEXT("Track");
    }
    else
    {
        State=Known?(Selected?TEXT("Equipped"):TEXT("Owned")):TEXT("Locked");
        Detail=Known?J.Effect(Chosen):J.Hint(Chosen);
        Action=!Known?TEXT("Locked"):Selected?TEXT("Equipped"):TEXT("Equip");
    }
    B.Type(State,D,Base+67,17,Sea,false,.5,.38,405);
    B.Type(Detail,D,Base+108,17,Parchment,false,.5,.15,Slim?412:524);
    if(Log)
    {
        const TCHAR* Reward[]={TEXT("Heron Crown"),TEXT("Wind Anklet"),TEXT("Moon Lily")};
        if(Chosen<3)
            B.Type(FString(Complete?TEXT("Earned   /   "):TEXT("Reward   /   "))+Reward[Chosen],D,Base+149,14,Gold,false,.5,.65,399);
    }
    else if(Known)
    {
        const TCHAR* Line=Chosen<4?TEXT("E   Cast    /    Hits and parries recharge"):TEXT("Passive while equipped");
        B.Type(Line,D,Base+149,14,Gold,false,.5,.48,404);
    }
    const float Bottom=Y+(Slim?414:311);
    B.Keycap(TEXT("Enter"),X-158,Bottom,76,34);
    B.Type(Action,X-107,Bottom,15,Gold,false,0,.12,115);
    B.Keycap(TEXT("Esc"),X+81,Bottom,59,34);
    B.Type(FromPause?TEXT("Back"):TEXT("Close"),X+123,Bottom,15,Parchment,false,0);
}

void AVeilfallHUD::DrawJourney(const AVeilfallWalker& H)
{
    using namespace Sanctuary;
    FBrush B(*this,Inlay,Canvas);
    const auto& J=H.Book;
    const bool Slim=B.W<750;
    const float Mid=B.W*.5f;
    const int Find=H.NearLantern();
    const bool Run=J.Running();
    const int Lamp=J.NextLamp(H.Feet);
    const bool Flag=H.AtFlag();
    const bool Watching=J.Tracked==2&&Lamp>=0;
    if(Run||J.Tracked==1||Watching)
    {
        const FVector Goal=Watching?J.Shrine(Lamp):J.GateAt(Run?J.Gate+1:0);
        const FVector Delta=Valley::Unreal(Goal-H.Feet);
        const float Bearing=FMath::UnwindDegrees(float(Delta.Rotation().Yaw)-H.Yaw);
        // Ridge crests can hide the arch itself. Keep a small numbered
        // pennant in the sky above the correct gate, even in portrait.
        FVector2D Pin;
        if(Delta.Size2D()>356.&&PlayerOwner->ProjectWorldLocationToScreen(
            Valley::Unreal(Goal)+FVector(0,0,Run?393.:266.),Pin))
        {
            const float PX=FMath::Clamp(float(Pin.X/B.S),31.f,B.W-31);
            const float PY=FMath::Clamp(float(Pin.Y/B.S),Run?149.f:62.f,B.H*.37f);
            if(!(PX>B.W-218&&PY<230&&(!Run||!Slim)))
            {
                B.Draw(Light,PX,PY,101,101,Wash(Sea,.33f));
                B.Draw(Socket,PX,PY,57,57);
                if(Run)B.Type(FString::FromInt(J.Gate+1),PX,PY,17,Gold);
                else B.Star(PX,PY,27,Sea);
                B.Mark(PX,PY+31+3*sin(H.Age*4.),14,Gold);
            }
        }
        const float X=Slim?55:75,Y=B.H-62;
        B.Mist(165,Y,491,114,.89);
        B.Draw(Seal,X,Y,65,65);
        B.Draw(Arrow,X+39*sin(FMath::DegreesToRadians(Bearing)),Y-39*cos(FMath::DegreesToRadians(Bearing)),19,22,Sea,Bearing-90);
        const FString Name=Watching?TEXT("Night watch"):Run?
            FString::Printf(TEXT("Gate %d / %d"),J.Gate+1,J.Gates):TEXT("High run");
        B.Type(Name,X+63,Y-17,18,Gold,true,0,1.2,169);
        B.Type(FString::Printf(TEXT("%d m"),int32(FMath::CeilToInt(Delta.Size2D()*.01))),X+247,Y-17,15,Sea,false,0);
        const TCHAR* Site=Lamp==1?TEXT("Lily pond"):Lamp==2?TEXT("Veil cavern"):TEXT("Sky pavilion");
        B.Type(Watching?Site:Run?TEXT("Shift   Run     K   Burst     Q   Quit"):TEXT("Spillway flag"),X+63,Y+16,16,Sea,false,0,0,Slim?300:390);
        if(Run)
        {
            B.Mist(Mid,71,224,82);
            B.Type(FString::Printf(TEXT("%.1f s"),J.TimeLeft),Mid,71,27,J.TimeLeft<8?Coral:Gold);
        }
    }
    const float At=B.H-162;
    if(J.NoticeTime>0)
    {
        B.A=FMath::SmoothStep(0.f,.32f,J.NoticeTime);
        B.Mist(Mid,At,555,115,.98f);
        B.Type(J.Notice,Mid,At-17,21,Gold,true,.5,.84,390);
        B.Type(J.Detail,Mid,At+17,15,Parchment,false,.5,.31,391);
    }
    else if(Find>=0||Flag)
    {
        const bool First=Find==0;
        if(First)B.A=J.Invitation;
        B.Mist(Mid,At,476,First?104:75,.98f);
        B.Keycap(First?TEXT("LMB / J"):TEXT("E"),Mid-(First?100:91),At,First?87:45,35,Gold);
        B.Type(First?TEXT("Spar with the echo"):Flag?TEXT("Race the wind"):TEXT("Light lantern"),Mid-(First?45:57),At,17,Parchment,false,0,.35,224);
        if(First)B.Type(TEXT("Optional    /    Gilt Thread"),Mid,At+29,14,Gold,false,.5,.35);
        B.A=1;
    }
    if(!Slim&&H.Hints.Current==FTravelHints::EHint::None&&(H.bHeardSena||J.Has(4))&&!Run)
    {
        B.Mist(B.W-163,B.H-56,417,76,.7);
        B.Keycap(TEXT("I"),B.W-283,B.H-56,34,30);B.Type(TEXT("Inventory"),B.W-253,B.H-56,14,Gold,false,0);
        B.Keycap(TEXT("U"),B.W-130,B.H-56,34,30);B.Type(TEXT("Quests"),B.W-101,B.H-56,14,Gold,false,0);
    }
}
