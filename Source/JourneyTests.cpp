#include "BellJourney.h"
#include "BellEcho.h"
#include "LakePatrol.h"
#include "Valley.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBellKitTest,"Veilfall.Journey.Inventory",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBellKitTest::RunTest(const FString& Parameters)
{
    FBellJourney J;
    TestFalse(TEXT("No locked spell"),J.Equip(1));
    TestFalse(TEXT("Reject invalid index"),J.Equip(-1)||J.Give(10));
    TestTrue(TEXT("Equip first charm"),J.Give(4)&&J.Wearing(4));
    TestFalse(TEXT("No duplicate item"),J.Give(4));
    for(int I=1;I<8;++I)J.Give(I);
    for(int Spell=0;Spell<4;++Spell)for(int Charm=4;Charm<8;++Charm)
    {
        FBellJourney Loaded;
        int Mask=0;bool Won=false,Seen=false;
        J.Equip(Spell);J.Equip(Charm);
        J.Lamps=7;J.DeepClear=true;
        TestTrue(TEXT("Versioned save"),Loaded.Load(J.Pack(7,true,true),Mask,Seen,Won)&&Seen&&Won&&Mask==7&&
            Loaded.DeepClear&&Loaded.Lit()==3&&Loaded.Wearing(Spell)&&Loaded.Wearing(Charm));
        TestFalse(TEXT("Truncated save"),Loaded.Load(7,Mask,Seen,Won));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBellArtTest,"Veilfall.Journey.Spells",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBellArtTest::RunTest(const FString& Parameters)
{
    for(int Hz:{20,30,60,75,144})
    {
        const float Dt=1.f/Hz;
        for(int I=0;I<4;++I)
        {
            FSunTrial R;
            R.Stage=1;R.Spawn();R.State=FSunTrial::EState::Duel;
            R.Life=41;R.Spell=I;
            R.Attack(FSunTrial::EMove::Rest,4);
            const double Before=R.Distance();
            R.Step(Dt,{},false,false,false,false,true);
            TestTrue(TEXT("Consume charge once"),R.Energy==0&&!R.Cast());
            if(I==0)TestEqual(TEXT("Lance"),R.Shell,R.MaxShell-42);
            if(I==1)TestTrue(TEXT("Close and prime"),R.Distance()<Before&&R.Chain==1&&R.ComboWindow>0);
            if(I==2)TestEqual(TEXT("Bloom"),R.Life,73.f);
            if(I==3)
            {
                R.DamageHero(18);
                TestTrue(TEXT("Ward spent"),R.Life==41&&R.Shell==R.MaxShell-62);
                R.DamageHero(11);
                TestEqual(TEXT("Second hit hurts"),R.Life,30.f);
            }
            FBellReturn E;
            TestTrue(TEXT("Magic never loops into a new echo"),E.Step(R,Dt)==FBellReturn::EBeat::Quiet);
            R.Wound(1);TestTrue(TEXT("Sword restores energy"),R.Energy>0);
        }
        FSunTrial R;
        R.Spawn();R.State=FSunTrial::EState::Duel;R.Charm=1;R.DashWait=.078f;
        R.Step(Dt,{},false,false,true);
        for(int N=0;N<Hz*.1;++N)R.Step(Dt,{},false,false,false);
        TestTrue(TEXT("Buffered dodge resolves after recovery"),R.Dash>0&&R.Dodges==1&&R.DashWait<=.48f);
        R.Charm=0;R.Life=86;R.Wound(2,false,true);
        TestEqual(TEXT("Gilt thread"),R.Life,95.f);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBellRaceTest,"Veilfall.Journey.TheHighRun",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBellRaceTest::RunTest(const FString& Parameters)
{
    FBellJourney J;
    J.BeginRun();
    TestFalse(TEXT("No skipping"),J.Race(1,J.GateAt(2))!=0);
    TestTrue(TEXT("Expire"),J.Race(J.Limit,J.GateAt(1))==-1&&!J.Running());
    for(int Hz:{20,30,75,120})
    {
        J.BeginRun();
        const float Dt=1.f/Hz;
        FVector P=J.GateAt(0);
        int Result=0;
        for(int Frame=0;Frame<Hz*39&&J.Running();++Frame)
        {
            const FVector Goal=J.GateAt(J.Gate+1);
            TestTrue(TEXT("Gate lies on map"),Valley::Inside(Goal.X,Goal.Y));
            P+=(Goal-P).GetSafeNormal2D()*(6.18*Dt);
            Result=J.Race(Dt,P);
        }
        TestTrue(TEXT("A sustained sprint completes course"),Result==2&&J.TimeLeft>0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroveVisit,"Veilfall.Journey.GroveApproach",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGroveVisit::RunTest(const FString& Parameters)
{
    const FVector Spawn(Valley::Path(24.),24,0);
    const FVector Bridge(Valley::Path(17.),17,0);
    for(int Hz:{20,30,60,75,144})
    {
        FBellJourney J;
        int Chimes=0;
        const float Dt=1.f/Hz;
        for(int I=0;I<Hz*8;++I)Chimes+=J.Approach(Dt,Spawn,true);
        TestTrue(TEXT("The grove stays quiet at spawn"),Chimes==0&&J.Unfurl==0&&!J.CanSpar(Spawn,0));
        for(int I=0;I<Hz/3;++I)Chimes+=J.Approach(Dt,Bridge,true);
        TestFalse(TEXT("No invisible opponent"),J.CanSpar(Bridge,0));
        for(int I=0;I<Hz;++I)Chimes+=J.Approach(Dt,Bridge,true);
        TestTrue(TEXT("The figure invites a challenge"),J.CanSpar(Bridge,0)&&Chimes==1);
        TestFalse(TEXT("The figure cannot engage from behind"),J.CanSpar(Bridge,180));
        TestFalse(TEXT("Walk straight past"),J.CanSpar(FVector(Valley::Path(13.),13.,0.),0));
        for(int I=0;I<Hz;++I)Chimes+=J.Approach(Dt,Spawn,true);
        for(int I=0;I<Hz;++I)Chimes+=J.Approach(Dt,Bridge,true);
        TestTrue(TEXT("Returning keeps the invitation without a second bell"),J.CanSpar(Bridge,0)&&Chimes==1);
        J.Give(4);
        J.Approach(Dt,Bridge,true);
        TestTrue(TEXT("The reward retires the encounter"),!J.CanSpar(Bridge,0)&&J.Unfurl==0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBellSealTest,"Veilfall.Journey.OpenerAndRifts",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBellSealTest::RunTest(const FString& Parameters)
{
    TArray<FVector> Empty;
    for(int Hz:{20,30,60,75,144})
    {
        FSunTrial R;FBellReturn Echo;
        const float Dt=1.f/Hz;
        R.StartField(1,{0,-36},{0,-38.54},Empty,0);
        R.State=FSunTrial::EState::Duel;
        bool Saw=false;
        for(int N=0;N<Hz*3&&R.Fighting();++N)
        {
            R.Step(Dt,{},N==0||N==Hz,false,false);
            Saw|=Echo.Step(R,Dt)==FBellReturn::EBeat::Hit;
        }
        TestTrue(TEXT("The first return hits before the second swing finishes the lesson"),Saw&&R.Shell==0);
        FLakePatrol P;
        TestFalse(TEXT("An independent lantern cannot ring the story bell"),P.AwaitingHeron()||P.Escaped(R));
        // Move a post into the nominal return path. The first contact is
        // still real, and the flanking echo must start and land in the clear.
        for(double Approach:{-15.,0.,19.,36.})
        {
            const auto Seal=R.Local(FBellJourney::Shrine(0));
            const auto Dir=FVector2D(0.,1.).GetRotated(Approach);
            FVector Post=R.Point(Seal+Dir.GetRotated(90.)*1.5);
            Post.Z=.3;
            TArray<FVector> Posts{Post};
            R.StartField(1,Seal+Dir*3.38,Seal,Posts,0);
            R.State=FSunTrial::EState::Duel;
            Echo={};
            bool Returned=false;
            for(int N=0;N<Hz*3&&R.Fighting();++N)
            {
                R.Step(Dt,{},N==0||N==Hz,false,false);
                if(Echo.Step(R,Dt)==FBellReturn::EBeat::Hit)Returned=true;
            }
            TestTrue(TEXT("A clear return past a bridge post"),Returned&&Echo.Turn!=-90.&&R.Shell==0);
        }
        for(bool Move:{false,true})
        {
            R=FSunTrial();R.bUndertow=true;R.Spawn();R.State=FSunTrial::EState::Duel;
            R.MineTime=1.6f;
            for(int N=0;N<Hz*2;++N)
            {
                if(N==Hz&&Move)R.Player.X+=2.;
                R.Magic(Dt);
            }
            TestTrue(TEXT("Telegraph is fixed, not homing"),R.Life==(Move?100:84));
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSealTest,"Veilfall.Journey.GuardBreak",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FSealTest::RunTest(const FString& Parameters)
{
    for(int I=0;I<3;++I)
    {
        FSunTrial R;R.Memory=I+1;R.Stage=I;R.Spawn();
        R.Wound(10);
        TestTrue(TEXT("Normal damage chips a guard"),R.bArmored&&R.Shell<R.MaxShell&&R.Shell>R.MaxShell-10);
        R.bDownstrike=I==2;
        R.Wound(3,false,I==1,I==0);
        TestTrue(TEXT("The matching hit opens it"),!R.bArmored&&R.SealsBroken==1&&R.BreakAge==0);
        R.Wound(5,false,I==1,I==0);
        TestEqual(TEXT("No duplicate break"),R.SealsBroken,1);
        R.Memory=-1;R.Spawn();
        TestFalse(TEXT("Story enemies stay unarmored"),R.bArmored);
    }
    return true;
}
#endif
