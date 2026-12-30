#include "Trial.h"
#include "Valley.h"
#include "Glitchless.h"

double FSunTrial::Recoil(double Delay) const
{
    using Valley::Ease;
    // Compression, rebound and a smaller settling movement. Start at zero
    // to keep the contact point on the undeflected surface.
    const double T=(HitAge-Delay)/(bReturnHit?1.43:HitChain==2?1.16:1.);
    return Weight()*(Ease(0.,.085,T)*Ease(.29,.095,T)-.18*Ease(.19,.29,T)*Ease(.44,.29,T));
}

double FSunTrial::Brace() const
{
    if(Slash>0||Dash>0)return 0.;
    return Success>0?Valley::Ease(.54,.19,.63-Success):
        Valley::Ease(.4,.325,Guard)*Valley::Ease(0.,.062,Guard);
}

double FSunTrial::Eclipse() const
{
    return Fighting()&&Move==EMove::Eclipse?sin(UE_DOUBLE_PI*Progress()):0.;
}

double FSunTrial::OpenWings() const
{
    if(Entering())return Valley::Ease(.48,.68,Progress())*Valley::Ease(.98,.84,Progress());
    if(!Active()||Stage!=3||!bCrowned)return 0.;
    if(State==EState::Victory)return Valley::Ease(.87,.26,Time);
    return Move==EMove::Eclipse?Valley::Ease(.22,.58,Progress()):1.;
}

const TCHAR* FSunTrial::Name() const
{
    const TCHAR* Titles[]={TEXT("PRISM RAY"),TEXT("BRIAR WRAITH"),TEXT("BASALT WARDEN"),TEXT("THE GILDED HERON")};
    return Titles[Stage];
}
const TCHAR* FSunTrial::Id() const
{
    const TCHAR* Keys[]={TEXT("prism_ray"),TEXT("briar_wraith"),TEXT("basalt_warden"),TEXT("gilded_heron")};
    return Keys[Stage];
}

void FSunTrial::Start(bool Retry,bool Solo,bool Deep)
{
    bool Resume=Retry&&bCheckpoint;
    *this=FSunTrial();
    bCheckpoint=Resume;
    bSolo=Solo;
    bUndertow=Deep;
    Stage=(Resume||Solo)?3:0;
    FGlitchless::LevelStart(TrialId(),FGlitchlessAttributes().Add(TEXT("checkpoint"),Resume));
    Spawn();
}

void FSunTrial::Exit()
{
    if(Active()&&!Ended()&&!(bField&&State==EState::Release))FGlitchless::LevelAbandon();
    *this=FSunTrial();
}

void FSunTrial::Spawn()
{
    LastCast=EMove::Hunt;
    Air={};JumpBuffer=0;ImpactAge=10;
    bDownstrike=bDownstrikeHit=false;
    Altitude=Bank=0.;
    const int Health[]={82,112,172,320};
    const int WildHealth[]={122,151,192};
    Shell=MaxShell=bField&&Stage<3?WildHealth[Stage]:Health[Stage];
    if(Memory==0)Shell=MaxShell=54;
    else if(Elite())Shell=MaxShell=FMath::RoundToFloat(MaxShell*(bUndertow?1.82f:1.49f));
    bArmored=Elite()&&Stage<3;
    BreakAge=10.f;
    MineTime=5.4f;MineAge=10;CastAge=WardAge=PerfectAge=10;
    Barrier=EvadeBuffer=GuardBuffer=CastBuffer=0;
    Energy=100;
    State=EState::Arrival;
    Time=Volley=0;
    Life=Stage==3?100:FMath::Min(100.f,Life+22.f);
    Player={0.,-2.55};
    Enemy={Stage==1?-1.2:.48,Stage==3?5.3:3.7};
    Aim=Player;
    Slash=Guard=Dash=Queue=DashWait=GuardWait=ComboWindow=0;
    Freeze=Spark=Success=Hurt=0;
    ParryAge=HitAge=HurtAge=ShockAge=10;
    bEchoHit=false;
    if(Stage==3)
    {
        bCheckpoint=true;
        Course=-176.5;
        Altitude=LaunchHeight=Bank=0.;
        bCrowned=false;
        BladeHits=0;
        LastCast=EMove::Hunt;
    }
    Attack(EMove::Hunt,.58f);
    FGlitchless::SetZone(Id());
    FGlitchless::SetContext(TEXT("trial_stage"),Stage+1);
    if(Memory>=0||bUndertow)FGlitchless::Track(TEXT("challenge_start"),
        FGlitchlessAttributes().Add(TEXT("quest"),TrialId()).Add(TEXT("enemy"),Id()));
    else FGlitchless::Track(Stage==3?TEXT("boss_start"):TEXT("encounter_start"),FString(Id()));
}

void FSunTrial::Finish(bool Won)
{
    State=Won?EState::Victory:EState::Defeat;
    Air={};JumpBuffer=0;
    if(!Won)bDownstrike=false;
    Time=0;
    FGlitchless::Track(Memory>=0||bUndertow?TEXT("challenge_result"):bField?TEXT("lake_result"):TEXT("trial_result"),FGlitchlessAttributes()
        .Add(TEXT("quest"),TrialId()).Add(TEXT("seals_broken"),SealsBroken)
        .Add(TEXT("result"),Won?TEXT("won"):TEXT("lost")).Add(TEXT("enemy"),Id())
        .Add(TEXT("seconds"),double(Elapsed)).Add(TEXT("parries"),Reflections)
        .Add(TEXT("hits_taken"),Hits).Add(TEXT("dodges"),Dodges).Add(TEXT("heron_blade_hits"),BladeHits)
        .Add(TEXT("boss_only"),bSolo));
    if(Won) FGlitchless::LevelComplete(TrialId(),double(Life),double(Elapsed));
    else
    {
        FGlitchless::Death(FString(Id()));
        FGlitchless::LevelFail(TrialId(),FString(Id()));
    }
}

void FSunTrial::Attack(EMove Next,float Seconds)
{
    Move=Next;
    Clock=Duration=Seconds;
    Origin=Enemy;
    LaunchHeight=Altitude;
    if(Red()||Gold())Aim=Player;
    if(!Red()&&!Gold())return;
    CastStart=Origin;
    LastCast=Next;
    Inbound=(Enemy-Aim).GetSafeNormal();
    if(Inbound.IsNearlyZero())Inbound={0,1};
    if(Stage!=3)
    {
        const TCHAR* Title=Next==EMove::Shears?TEXT("prism_shears"):Next==EMove::Swoop?TEXT("swoop"):
            Next==EMove::Briars?TEXT("thorn_bloom"):Next==EMove::Seed?TEXT("seed"):
            Next==EMove::Fault?TEXT("fault_rush"):TEXT("crush");
        FGlitchless::Track(TEXT("guardian_cast"),FGlitchlessAttributes().Add(TEXT("attack"),Title)
            .Add(TEXT("enemy"),Id()).Add(TEXT("roaming"),bField));
        return;
    }
    const TCHAR* Action=Next==EMove::Quills?TEXT("feather_rain"):Next==EMove::Plunge?TEXT("sky_dive"):
        Next==EMove::Ray?TEXT("sunbeam"):TEXT("tide");
    FGlitchless::Track(TEXT("heron_cast"),FString(Action));
}
void FSunTrial::Wound(float Damage,bool Reflected,bool Echo,bool SpellHit)
{
    bReturnHit=Reflected;
    bEchoHit=Echo;
    bSpellHit=SpellHit;
    bDownstrikeHit=bDownstrike&&!Reflected&&!Echo&&!SpellHit;
    // Lanterns teach three different ways through a guard. Ordinary
    // attacks still wear it down and continue to build charge.
    if(bArmored)
    {
        const bool Break=Stage==0?SpellHit:Stage==1?(Echo||Reflected):bDownstrikeHit;
        if(Break)
        {
            bArmored=false;BreakAge=0;++SealsBroken;
            Freeze=FMath::Max(Freeze,.099f);
            FGlitchless::Track(TEXT("seal_broken"),FString(Id()));
        }
        else Damage*=.34f;
    }
    Shell=FMath::Max(0.f,Shell-Damage);
    if(!SpellHit)
    {
        Charge(Reflected?65:Echo?25:bDownstrikeHit?45:Chain==2?39:23);
        if(Echo&&Charm==0)Life=FMath::Min(100.f,Life+9);
    }
    HitChain=Echo?1:Chain;
    HitAge=0;
    Spark=.26f;
    Freeze=FMath::Max(Freeze,Shell==0?(Stage==3?.155f:.105f):
        bReturnHit?.098f:bDownstrikeHit?.118f:Chain==2?.083f:Chain==1?.055f:.042f);
    if(Shell>0)return;
    FGlitchless::Track(Memory>=0||bUndertow?TEXT("shade_defeated"):TEXT("enemy_defeated"),FString(Id()));
    if(Stage==3){Finish(true);return;}
    if(bField)Finish(true);
    State=EState::Release;
    Time=0;
}

bool FSunTrial::OverWave() const
{
    if(!Air.InAir()||!LowCast())return false;
    // Measure from the painted surface, even if Kavi started ankle-deep.
    return Ground(Player,true).Z+Air.Height>Ground(Player).Z+.48;
}

void FSunTrial::StrikeContact(bool Heavy)
{
    bConnected=true;
    const bool Hit=Distance()<2.86&&CanCut()&&(!bField||Clear(Player,Enemy));
    if(Heavy)
    {
        ImpactPoint=Player;
        ImpactAge=0;
        FGlitchless::Track(TEXT("downstrike"),FGlitchlessAttributes().Add(TEXT("enemy"),Id())
            .Add(TEXT("hit"),Hit).Add(TEXT("distance"),Distance()));
    }
    if(!Hit)return;
    // Present the crest even on devices that step over it in a long frame.
    Slash=.26f;
    float Power=Heavy?64:Chain==2?35:22;
    if(Charm==3&&Heavy)Power+=22.f;
    if(Stage==2&&Move!=EMove::Rest)Power*=.42f;
    if(Stage==3)++BladeHits;
    FGlitchless::Count(TEXT("sword_hit"),FGlitchlessAttributes().Add(TEXT("enemy"),Id()));
    Wound(Power);
}

void FSunTrial::AirStep(float Dt,FVector2D Walk)
{
    if(Queue>0&&!bDownstrike&&HurtAge>.28f)
    {
        // Hold the two-handed chop overhead until the last part of the fall.
        bDownstrike=true;
        Slash=.45f;
        Chain=2;ComboWindow=0;bConnected=false;
        FGlitchless::Count(TEXT("sword_swing"));
    }
    Queue=0;
    const FVector2D From=Player;
    const FVector2D AimAt=(Enemy-From).GetSafeNormal();
    const FVector2D Steer=Walk.GetSafeNormal();
    Player+=Steer*(Dt*4.3);
    if(bDownstrike&&Air.Speed<0&&CanCut()&&Distance()<4.3&&FVector2D::DotProduct(Steer,AimAt)>=0)
    {
        // Only close the last step, never pull the player across the arena.
        Player+=AimAt*FMath::Clamp(Distance()-1.72,0.,3.05*Dt);
    }
    if(bField)Player=Slide(From,Player);
    if(Stage==3)BoundPlayer();else Separate();
    const double Rise=bField?Ground(Player,true).Z-Ground(From,true).Z:0.;
    const bool Landed=Air.Step(Dt,Rise);
    if(!bDownstrike)return;
    Slash=FMath::Max(Slash-Dt,.26f+.078f*float(FMath::Min(1.,Air.ToLanding()/.14)));
    if(Landed)
    {
        Slash=.26f;
        StrikeContact(true);
    }
}

void FSunTrial::Step(float Dt,FVector2D Walk,bool Strike,bool Parry,bool Dodge,bool Leap,bool Invoke)
{
    if(!Active())return;
    if(Entering()){Ingress(Dt);return;}
    BreakAge+=Dt;HitAge+=Dt;ParryAge+=Dt;HurtAge+=Dt;ShockAge+=Dt;ImpactAge+=Dt;
    if(Leap&&Fighting()&&!Air.InAir())JumpBuffer=.14f;
    if(Strike)Queue=Success>.50f?.31f:.255f;
    if(Fighting()&&Dodge){EvadeBuffer=.145f;GuardBuffer=0;}
    if(Fighting()&&Parry){GuardBuffer=.125f;EvadeBuffer=0;}
    if(Fighting()&&Invoke)CastBuffer=.24f;
    if(!Ended())Elapsed+=Dt;
    // Hold only the part of the frame owed to hit-stop. Read controls even
    // during a complete hold and leave the camera and particle clocks live.
    const float Held=FMath::Min(Dt,Freeze);
    Freeze-=Held;
    Dt-=Held;
    Time+=Dt;
    for(auto* Timer:{&Spark,&Success,&Hurt,&Guard,&GuardWait,&Dash,&DashWait,&ComboWindow,&Queue})
        *Timer=FMath::Max(0.f,*Timer-Dt);
    if(Ended())
    {
        // On the winning blow, finish the held frame and follow-through
        // before Kavi raises his sword. No new inputs or damage in victory.
        Slash=State==EState::Victory?FMath::Max(0.f,Slash-Dt):0.f;
        Queue=0;
        return;
    }
    if(State==EState::Release)
    {
        Queue=0;
        Slash=FMath::Max(0.f,Slash-Dt);
        if(!bField&&Time>1.23f){++Stage;Spawn();}
        return;
    }
    if(State==EState::Arrival)
    {
        if(Time<(bField?.52f:1.05f))return;
        State=EState::Duel;
        Time=0;
    }
    Magic(Dt);
    if(!Fighting())return;
    if(!Air.InAir())Air.Step(Dt,0.);
    if(!Air.InAir()&&EvadeBuffer>0&&DashWait<=0)
    {
        DodgeSide=Walk.X!=0?FMath::Sign(Walk.X):(Player.X>0?-1:1);
        Evade=Walk.IsNearlyZero()?FVector2D(DodgeSide,0):Walk.GetSafeNormal();
        if(Walk.IsNearlyZero())
        {
            const FVector2D Ahead=(Enemy-Player).GetSafeNormal();
            const FVector2D Right(Ahead.Y,-Ahead.X);
            DodgeSide=FVector2D::DotProduct(Right,Player)>0?-1:1;
            Evade=Right*DodgeSide;
        }
        Dash=.33f;DashWait=Charm==1?.48f:.73f;Slash=Queue=Guard=JumpBuffer=EvadeBuffer=0;
        bDownstrike=false;
        ++Dodges;
        FGlitchless::Count(TEXT("dodge"));
    }
    else if(!Air.InAir()&&GuardBuffer>0&&GuardWait<=0&&Dash<=0)
    {
        Guard=Charm==2?.54f:.4f;GuardWait=.65f;Slash=Queue=JumpBuffer=GuardBuffer=0;
        bDownstrike=false;
        FGlitchless::Count(TEXT("guard"));
    }
    GuardBuffer=FMath::Max(0.f,GuardBuffer-Dt);
    EvadeBuffer=FMath::Max(0.f,EvadeBuffer-Dt);
    if(Dt>0&&JumpBuffer>0&&Dash<=0&&Guard<=0&&Slash<=.1f&&HurtAge>.22f&&Success<=.40f&&
        Air.LaunchCombat(Ground(Player,true).Z,Walk.X>=0))
    {
        JumpBuffer=Slash=ComboWindow=0;
        bDownstrike=false;
        FGlitchless::Count(TEXT("combat_jump"),FGlitchlessAttributes().Add(TEXT("enemy"),Id()));
    }
    JumpBuffer=FMath::Max(0.f,JumpBuffer-Dt);
    if(Air.InAir())
    {
        AirStep(Dt,Walk);
        if(!Fighting())return;
    }
    else
    {
        if(Queue>0&&Dash<=0&&Guard<=0&&Slash<=0&&Success<=.50f)
        {
            Chain=ComboWindow>0?(Chain+1)%3:0;
            Slash=.45f;ComboWindow=.87f;Queue=0;bConnected=false;
            FGlitchless::Count(TEXT("sword_swing"));
        }
        const FVector2D From=Player;
        Player+=(Dash>0?Evade*(11.6*sin(UE_PI*Dash/.34)):Walk.GetSafeNormal()*(Slash>0?2.45:4.3))*Dt;
        if(Slash>0)
        {
            const float Advance=FMath::Min(Dt,FMath::Max(0.f,Slash-.26f));
            Slash=FMath::Max(0.f,Slash-Dt);
            if(CanCut()&&Advance>0&&Distance()>1.6)
                Player+=(Enemy-Player).GetSafeNormal()*FMath::Min(Distance()-1.6,Advance*(Stage==3?7.25:5.1));
            if(bField)Player=Slide(From,Player);
            if(!bConnected&&Slash<=.26f)
            {
                StrikeContact(false);
                if(!Fighting())return;
            }
            if(Slash<=0)bDownstrike=false;
        }
        else if(bField)Player=Slide(From,Player);
    }
    Clock-=Dt;
    if(Stage==3)
    {
        Fly(Dt);
        BoundPlayer();
        if(Clock>0)return;
        if(Move==EMove::Hunt||Move==EMove::Rest||Move==EMove::Eclipse)
        {
            TakeOff();
            return;
        }
        if(Move==EMove::Flight)
        {
            const EMove Cast=NextCast();
            const float Windup=Cast==EMove::Quills?1.57f:Cast==EMove::Plunge?1.62f:
                Cast==EMove::Ray?1.23f:1.61f;
            Attack(Cast,Windup*(bCrowned?.82f:1.f));
            ++Volley;
            return;
        }
    }
    else if(Mobile(Dt))return;
    if(Move==EMove::Return)
    {
        Wound(Stage==3?MaxShell*.25f:58,true);
        if(!Fighting())return;
        Attack(EMove::Rest,Stage==3?.56f:.83f);
        return;
    }
    if(Gold()&&Guard>0)
    {
        Success=.63f;Guard=0;Reflections++;
        ParryPoint=Player;
        ParryAge=0;
        Freeze=FMath::Max(Freeze,.088f);
        FGlitchless::Count(TEXT("parry"),FGlitchlessAttributes().Add(TEXT("enemy"),Id()));
        Attack(EMove::Return,.49f);
        return;
    }
    // Amber waves spread over the whole pool. A red column is committed to
    // its marked position and can be sidestepped even without a dash.
    if(Red())ShockAge=0;
    const bool Inside=Threatened();
    const bool Cleared=Inside&&OverWave();
    if(Cleared)
    {
        const TCHAR* Cast=Move==EMove::Tide?TEXT("tide"):Move==EMove::Plunge?TEXT("sky_dive"):
            Move==EMove::Crush?TEXT("crush"):TEXT("fault_rush");
        FGlitchless::Track(TEXT("jump_clear"),FGlitchlessAttributes().Add(TEXT("enemy"),Id())
            .Add(TEXT("attack"),Cast).Add(TEXT("height"),Air.Height));
    }
    if(Inside&&!Cleared&&!Gold()&&Dash>.155f)
    {
        Charge(50);PerfectAge=0;
        FGlitchless::Count(TEXT("perfect_step"));
    }
    if(Inside&&!Cleared&&(Gold()||Dash<=.025))
    {
        int Damage[]={17,19,26,25};
        const int Loss=Move==EMove::Fault?24:Move==EMove::Shears?15:Move==EMove::Briars?18:Move==EMove::Quills?15:Move==EMove::Plunge?31:Damage[Stage];
        if(DamageHero(Memory==0?5:Loss))return;
    }
    else FGlitchless::Count(TEXT("attack_avoided"));
    if(Move==EMove::Plunge)FGlitchless::Track(TEXT("heron_landed"),FGlitchlessAttributes()
        .Add(TEXT("distance"),Distance()).Add(TEXT("crowned"),bCrowned));
    Attack(EMove::Rest,Stage==3?(Move==EMove::Plunge?(bCrowned?2.84f:3.12f):.68f):
        Stage==2?2.04f:Stage==0?1.75f:Move==EMove::Briars?1.36f:1.03f);
}
