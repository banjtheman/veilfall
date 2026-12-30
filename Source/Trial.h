#pragma once
#include "CoreMinimal.h"
#include "Exploration.h"

// Battle coordinates are metres to the right and forward across the south basin.
struct FSunTrial
{
    enum class EState : uint8 { Walk, Arrival, Duel, Release, Defeat, Victory };
    enum class EMove : uint8 { Hunt, Swoop, Seed, Crush, Tide, Ray, Return, Rest, Eclipse, Flight, Plunge, Quills, Shears, Briars, Fault };
    EState State=EState::Walk;
    EMove Move=EMove::Hunt;
    int Stage=0, Chain=0, Volley=0, Reflections=0, Hits=0, Dodges=0;
    // A memory is a separate duel by a lantern. The patrol it resembles
    // stays on the lake, including its quest credit and return path.
    int Memory=-1;
    bool bUndertow=false;
    bool bArmored=false;
    float BreakAge=10;
    int SealsBroken=0;
    bool Elite() const {return Memory>0||bUndertow;}
    int Spell=0, Charm=-1, CastSpell=-1;
    float Energy=100, CastAge=10, Barrier=0, PerfectAge=10, WardAge=10;
    float CastBuffer=0, EvadeBuffer=0, GuardBuffer=0;
    bool bSpellHit=false;
    FVector2D CastFrom{},CastTo{};
    float MineTime=0, MineAge=10;
    FVector2D Mine{};
    void Magic(float Dt);
    bool Cast();
    bool DamageHero(float Amount,bool MagicHit=false);
    void Charge(float Value){Energy=FMath::Min(100.f,Energy+Value);}
    float Life=100, Shell=0, MaxShell=0, Time=0, Clock=0, Duration=0, Elapsed=0;
    float Slash=0, Guard=0, GuardWait=0, Dash=0, DashWait=0, Hurt=0, Spark=0, Success=0;
    float ComboWindow=0, Queue=0, Freeze=0, DodgeSide=1;
    // Presentation ages are unscaled seconds since an actual contact. Record
    // which blow landed so a buffered next swing can't change an old effect.
    float HitAge=10, ParryAge=10, HurtAge=10, ShockAge=10;
    int HitChain=0;
    bool bReturnHit=false,bEchoHit=false;
    // Height is separate from the horizontal footprint used by the arena,
    // patrols and the camera. A jump avoids low strikes by clearance alone.
    FKeeperJump Air;
    bool bDownstrike=false, bDownstrikeHit=false;
    float ImpactAge=10, JumpBuffer=0;
    FVector2D ImpactPoint{0,0};
    bool LowCast() const {return Move==EMove::Tide||Move==EMove::Plunge||Move==EMove::Crush||Move==EMove::Fault;}
    bool OverWave() const;
    void StrikeContact(bool Heavy);
    void AirStep(float Dt,FVector2D Walk);
    FVector2D ParryPoint{0,0},CastStart{0,0};
    double Weight() const {return bReturnHit?1.42:bDownstrikeHit?1.62:HitChain==2?1.16:HitChain==1?.82:.69;}
    double Recoil(double Delay=0.) const;
    double Eclipse() const;
    double OpenWings() const;
    double Brace() const;
    bool bConnected=false, bCheckpoint=false, bSolo=false;
    FVector2D Player{0,-2.5}, Enemy{0,4}, Aim{0,0}, Origin{0,0}, Evade{0,0};
    bool Active() const {return State!=EState::Walk;}
    bool Fighting() const {return State==EState::Duel;}
    bool Ended() const {return State==EState::Victory||State==EState::Defeat;}
    bool Gold() const {return Move==EMove::Seed||Move==EMove::Tide;}
    bool Red() const {return Move==EMove::Shears||Move==EMove::Briars||Move==EMove::Fault||Move==EMove::Swoop||Move==EMove::Crush||Move==EMove::Ray||Move==EMove::Plunge||Move==EMove::Quills;}
    double Progress() const {return FMath::Clamp(1.-Clock/FMath::Max(.001f,Duration),0.,1.);}
    double Radius() const {return Move==EMove::Shears?.85:Move==EMove::Briars?1.24:Move==EMove::Fault?1.33:Move==EMove::Crush?2.55:Move==EMove::Swoop?1.31:
        Move==EMove::Plunge?2.07:Move==EMove::Quills?1.07:1.56;}
    double Distance() const {return (Enemy-Player).Size();}
    // Metres above the landing pose. The floor pivot, body and wing tips
    // serve different purposes, especially during the steep part of a dive.
    double Altitude=0, LaunchHeight=0, Bank=0, Course=0;
    FVector2D FlightEnd{0,0}, BendA{0,0}, BendB{0,0}, Inbound{0,1};
    EMove LastCast=EMove::Hunt;
    bool bCrowned=false;
    int BladeHits=0;
    bool Exposed() const {return Stage==3&&Fighting()&&Move==EMove::Rest&&LastCast==EMove::Plunge;}
    bool CanCut() const {return Stage==3?Exposed():Altitude<.81;}
    FVector2D Across() const {return {Inbound.Y,-Inbound.X};}
    int Fan() const {return bCrowned?2:1;}
    FVector2D Quill(int Index) const;
    bool Threatened() const;
    EMove NextCast() const;
    void TakeOff();
    void Fly(float Dt);
    double Plunge() const;
    double Glide() const;
    double Regalia() const;
    void BoundPlayer();
    // The field shares the basin's axes and metre units, but has no arena walls.
    bool bField=false;
    bool LakeBoss() const {return bField&&Stage==3;}
    bool Entering() const {return LakeBoss()&&State==EState::Arrival;}
    bool Homecoming() const {return LakeBoss()&&State==EState::Victory;}
    FVector2D Lakeward() const;
    void StartHeron(FVector2D Hero,const TArray<FVector>& Obstacles,bool Retry);
    void Ingress(float Dt);
    const TArray<FVector>* Blockers=nullptr;
    static FVector2D Local(FVector P){return {-P.X,P.Y-60.3};}
    FVector Ground(FVector2D P,bool Feet=false) const;
    FVector2D Bramble(int I) const;
    FVector2D Edge(int I,double T) const;
    bool Mobile(float Dt);
    void Separate();
    bool Clear(FVector2D From,FVector2D To,double Margin=0.) const;
    FVector2D Slide(FVector2D From,FVector2D To,double Margin=0.) const;
    void StartField(int Index,FVector2D Hero,FVector2D Foe,const TArray<FVector>& Obstacles,int MemoryId=-1);
    static FVector Point(FVector2D P,double H=.035){return FVector(-P.X,60.3+P.Y,H);}
    const TCHAR* Name() const;
    const TCHAR* Id() const;
    const TCHAR* TrialId() const {return Memory==0?TEXT("first_echo"):Memory>0?TEXT("night_watch"):bUndertow?TEXT("undertow"):LakeBoss()?TEXT("lake_heron"):bField?TEXT("lake_hunt"):bSolo?TEXT("heron_duel"):TEXT("heron_trial");}
    void Start(bool Retry,bool Solo=false,bool Deep=false);
    void Exit();
    void Spawn();
    void Attack(EMove Next,float Seconds);
    void Wound(float Damage,bool Reflected=false,bool Echo=false,bool SpellHit=false);
    void Finish(bool Won);
    void Step(float Dt,FVector2D Walk,bool Strike,bool Parry,bool Dodge,bool Leap=false,bool Invoke=false);
};
