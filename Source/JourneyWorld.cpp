#include "VeilfallWorld.h"
#include "Valley.h"
#include "Glitchless.h"
#include "Camera/CameraComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if defined(PLATFORM_WASM) && PLATFORM_WASM
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>
#endif

void AVeilfallWalker::ReadJourney()
{
    if(bBattleProof||Scenic()||FParse::Param(FCommandLine::Get(),TEXT("VeilFresh")))return;
    int32 Packed=0;
#if defined(PLATFORM_WASM) && PLATFORM_WASM
    Packed=MAIN_THREAD_EM_ASM_INT({
        try{return Number(localStorage.getItem("veilfall.bell.v2"))|0;}catch(e){return 0;}
    });
#else
    FString File;
    if(FFileHelper::LoadFileToString(File,*(FPaths::ProjectSavedDir()/TEXT("BellJourney.txt"))))
        LexTryParseString(Packed,*File);
#endif
    int Mask=0;
    if(!Book.Load(Packed,Mask,bHeardSena,Patrol.Restored))return;
    for(int I=0;I<3;++I)Patrol.Scouts[I].Defeated=!!(Mask&(1<<I));
    if((bHeardSena||Mask||Book.Tracked==1)&&Book.Tracked!=2)VisitLandmark(0);
    if(Book.Tracked==2)VisitLandmark(1);
    FGlitchless::Track(TEXT("journey_resumed"),FGlitchlessAttributes().Add(TEXT("guardians"),Patrol.Cleared()).Add(TEXT("lanterns"),Book.Lit()));
    Announce(TEXT("JOURNEY RESUMED"),TEXT("U   Quests"));
}

void AVeilfallWalker::SaveJourney() const
{
    if(bBattleProof||bProof||FParse::Param(FCommandLine::Get(),TEXT("VeilFresh")))return;
    int Mask=0;
    for(int I=0;I<3;++I)if(Patrol.Scouts[I].Defeated)Mask|=1<<I;
    // The final rejoinder can still be on screen when the tab closes.
    if(Trial.bField&&Trial.Memory<0&&Trial.Stage<3&&Trial.Shell<=0)Mask|=1<<Trial.Stage;
    const int32 Packed=Book.Pack(Mask,bHeardSena,Patrol.Restored||Trial.Homecoming());
#if defined(PLATFORM_WASM) && PLATFORM_WASM
    MAIN_THREAD_ASYNC_EM_ASM({
        try{localStorage.setItem("veilfall.bell.v2",String($0));}catch(e){}
    },Packed);
#else
    FFileHelper::SaveStringToFile(FString::FromInt(Packed),*(FPaths::ProjectSavedDir()/TEXT("BellJourney.txt")));
#endif
}

void AVeilfallWalker::Announce(const FString& Title,const FString& Caption)
{
    Book.Notice=Title;Book.Detail=Caption;Book.NoticeTime=4.4f;
}

void AVeilfallWalker::Award(int Slot)
{
    if(!Book.Give(Slot))return;
    Announce(Book.Item(Slot),Book.Wearing(Slot)?TEXT("Equipped   /   I   Inventory"):TEXT("I   Equip in inventory"));
    FGlitchless::Track(TEXT("relic_found"),FString(Book.Item(Slot)));
    UE_LOG(LogTemp,Display,TEXT("Relic earned %s"),Book.Item(Slot));
}

void AVeilfallWalker::QuestWin()
{
    if(Trial.Memory==0)Award(4);
    else if(Trial.Memory>0)
    {
        Book.Lamps|=1<<(Trial.Memory-1);
        FGlitchless::Track(TEXT("lantern_lit"),FString::FromInt(Trial.Memory));
        if(Book.Lamps==7){Award(6);Book.Tracked=0;}
        else
        {
            Book.Tracked=2;
            Announce(TEXT("THE NIGHT WATCH"),FString::Printf(TEXT("%d / 3 lanterns lit"),Book.Lit()));
        }
    }
    else if(Trial.bField)
    {
        Award(Trial.Stage==3?7:1+Trial.Stage);
        if(Trial.Homecoming())Book.Tracked=3;
    }
    else if(Trial.bUndertow&&Trial.Ended())
    {
        Book.DeepClear=true;Book.Tracked=0;
        Announce(TEXT("UNDERTOW BROKEN"),FString::Printf(TEXT("Guards shattered    %d / 3"),Trial.SealsBroken));
        FGlitchless::Track(TEXT("undertow_clear"),FGlitchlessAttributes().Add(TEXT("seconds"),Trial.Elapsed).Add(TEXT("seals_broken"),Trial.SealsBroken));
    }
    SaveJourney();
}

int AVeilfallWalker::NearLantern() const
{
    if(Trial.Active()||Scenic()||Jump.InAir()||Speech>=0||Book.Running())return -1;
    if(Book.CanSpar(Feet,Yaw))
    {
        FSunTrial Probe;
        Probe.Blockers=&Obstacles;Probe.bField=true;Probe.Memory=0;
        if(Probe.Clear(Probe.Local(Feet),Probe.Local(Book.Shrine(0))))return 0;
    }
    for(int I=1;I<=3;++I)
    {
        if(Book.Lamps&(1<<(I-1)))continue;
        if(FVector::DistSquared2D(Feet,Book.Shrine(I))<16.)return I;
    }
    return -1;
}

bool AVeilfallWalker::AtFlag() const
{
    return !Trial.Active()&&!Scenic()&&Speech<0&&!Jump.InAir()&&!Book.Running()&&
        FVector::DistSquared2D(Feet,Book.GateAt(0))<3.6*3.6;
}

void AVeilfallWalker::StartMemory(int I,bool Retry)
{
    if(!Retry){ReturnAngles={Yaw,Pitch};MemoryEntry=Feet;}
    const FVector2D Start=FSunTrial::Local(MemoryEntry);
    const FVector2D Center=FSunTrial::Local(Book.Shrine(I));
    const int Kind[]={1,0,1,2};
    FVector2D Ahead=(Center-Start).GetSafeNormal();
    if(Ahead.IsNearlyZero())Ahead=FVector2D(0,-1);
    const double Reach=3.87;
    FSunTrial Probe;
    Probe.Blockers=&Obstacles;Probe.Memory=I;Probe.bField=true;
    FVector2D Foe=Center;
    // The grove figure is already visible. Keep it exactly on its seal.
    if(I>0)for(double Angle:{0.,40.,-40.,87.,-87.,135.,-135.,180.})
    {
        const FVector2D Spot=Start+Ahead.GetRotated(Angle)*Reach;
        if(Probe.Clear(Start,Spot)&&FMath::Abs(Probe.Ground(Spot).Z-Probe.Ground(Start).Z)<.94)
        {Foe=Spot;break;}
    }
    Trial.StartField(Kind[I],Start,Foe,Obstacles,I);
    if(I==0)
    {
        Trial.State=FSunTrial::EState::Duel;
        if(bThird)Pitch-=10.f;
    }
    Feet=Trial.Ground(Start,true);
    Book.Burst=0;Book.NoticeTime=0;
    Wake.Reset();History.Clear();Echo={};
    Velocity=FVector2D::ZeroVector;
    bRestartMusic=I!=0;
    if(Retry){bSnap=true;Lens->NotifyCameraCut();}
    if(I!=0)Cue(SunwellSound::Bell,.87f,.59f);
    UE_LOG(LogTemp,Display,TEXT("Memory %d at %.2f %.2f"),I,Feet.X,Feet.Y);
}

void AVeilfallWalker::CancelRun()
{
    if(!Book.Running())return;
    Book.Gate=-1;Book.Tracked=0;
    SaveJourney();
    FGlitchless::Count(TEXT("run_abandoned"));
}
void AVeilfallWalker::BeginHighRun()
{
    Book.BeginRun();Book.NoticeTime=0;
    const auto Target=Book.GateAt(1);
    Yaw=Valley::Unreal(Target-Feet).Rotation().Yaw;
    Pitch=-4;Velocity=FVector2D::ZeroVector;
    bSnap=true;Lens->NotifyCameraCut();
    Cue(SunwellSound::Signal,1.32f,.72f);
    FGlitchless::Count(TEXT("run_began"));
}
void AVeilfallWalker::MarkQuest(int Page)
{
    if(Page==3&&!Patrol.Restored)return;
    if(Page!=1)CancelRun();
    Book.Tracked=Page;
    SaveJourney();
    FGlitchless::Track(TEXT("quest_tracked"),FString(Book.Quest(Page)));
}

bool AVeilfallWalker::JourneyInput(APlayerController* PC,float Dt,bool Strike,bool Quick)
{
    if(Trial.Active())return false;
    auto Tap=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Quick||Scenic()||Tap(EKeys::R)||Tap(EKeys::T)||Tap(EKeys::L)||Tap(EKeys::B)||
        Tap(EKeys::One)||Tap(EKeys::Two)||Tap(EKeys::Three)||Tap(EKeys::Four)||Tap(EKeys::Five)||
        Tap(EKeys::Six)||Tap(EKeys::Seven)||Tap(EKeys::Eight)||Tap(EKeys::Nine)||Tap(EKeys::Zero))
    {CancelRun();return false;}
    if(Book.Running())
    {
        if(Tap(EKeys::Q)){CancelRun();return true;}
        const int Result=Book.Race(Dt,Feet);
        if(Result>0)Cue(SunwellSound::Bell,1.f+(Book.Gate%5)*.12f,.40f);
        if(Result==2)
        {
            FGlitchless::Track(TEXT("run_clear"),FGlitchlessAttributes().Add(TEXT("seconds"),Book.Limit-Book.TimeLeft));
            Announce(TEXT("THE HIGH RUN"),FString::Printf(TEXT("Finish   %.1f s"),Book.Limit-Book.TimeLeft));
            Award(5);
            Book.Detail=FString::Printf(TEXT("%.1f s     /     I   Inventory"),Book.Limit-Book.TimeLeft);
            SaveJourney();
        }
        else if(Result<0)
        {
            FGlitchless::Count(TEXT("run_timeout"));
            Announce(TEXT("TIME'S UP"),TEXT("Return to the spillway flag to retry"));
        }
        return false;
    }
    const int I=NearLantern();
    if(I==0&&Strike){StartMemory(I,false);return false;}
    if(I>0&&Tap(EKeys::E)){StartMemory(I,false);return true;}
    if(AtFlag()&&Tap(EKeys::E)){BeginHighRun();return true;}
    return false;
}
