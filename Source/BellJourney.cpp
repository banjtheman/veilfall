#include "BellJourney.h"
#include "Valley.h"

const TCHAR* FBellJourney::Item(int I)
{
    static const TCHAR* Items[]={TEXT("Sunlance"),TEXT("Gale Step"),TEXT("Bloodbloom"),TEXT("Stone Oath"),
        TEXT("Gilt Thread"),TEXT("Wind Anklet"),TEXT("Moon Lily"),TEXT("Heron Crown")};
    return Items[I];
}
const TCHAR* FBellJourney::Hint(int I)
{
    static const TCHAR* Items[]={TEXT("Kavi's sword"),TEXT("Hunt the Prism Ray"),TEXT("Hunt the Briar Wraith"),TEXT("Hunt the Basalt Warden"),
        TEXT("Spar by the grove bridge"),TEXT("Finish the High Run"),TEXT("Light all three lanterns"),TEXT("Restore the last bell")};
    return Items[I];
}
const TCHAR* FBellJourney::Effect(int I)
{
    static const TCHAR* Items[]={TEXT("Pierce even flying foes for 42 damage."),TEXT("Rush in for 30 damage. Your next cut is a finisher."),
        TEXT("Drain 19 damage and heal 32 life."),TEXT("Block one hit for 8s and return 62 damage."),
        TEXT("Heal 9 life on each echo hit."),TEXT("Dodge again after 0.48s. Dash farther on foot."),
        TEXT("Extend your parry from 0.40s to 0.54s."),TEXT("Deal 22 more damage on a downstrike.")};
    return Items[I];
}
const TCHAR* FBellJourney::Quest(int I)
{
    static const TCHAR* Names[]={TEXT("The Last Bell"),TEXT("The High Run"),TEXT("The Night Watch"),TEXT("Undertow")};
    return Names[I];
}
FVector FBellJourney::GateAt(int I)
{
    // Clockwise from the spillway gate over the west ridge and past the
    // three waterfalls. Gate 14 is the finish on the same stone.
    const FVector P=Valley::LakeLoop(-2.*UE_DOUBLE_PI*I/Gates);
    return {P.X,P.Y,Valley::Footing(P.X,P.Y)};
}
FVector FBellJourney::Shrine(int I)
{
    const FVector2D Places[]={{Valley::Path(14.7)+1.28,14.7},{-27.4,4.1},{.25,-15.8},{27.2,2.7}};
    const auto& P=Places[I];
    return {P.X,P.Y,Valley::Footing(P.X,P.Y)};
}
// A small figure unfolds beside the path as Kavi approaches the bridge.
// No combat state, camera lock, or attack is started by crossing this radius.
bool FBellJourney::Approach(float Dt,FVector Feet,bool Exploring)
{
    if(!Exploring||Has(4)||Running())
    {
        Unfurl=Invitation=0;
        return false;
    }
    const double D=FVector::Dist2D(Feet,Shrine(0));
    const bool Near=D<6.7 && D>.78;
    Unfurl=FMath::FInterpConstantTo(Unfurl,Near?1.f:0.f,Dt,Near?1.12f:2.6f);
    if(HeardChime||Unfurl<.08f)return false;
    HeardChime=true;
    return true;
}

bool FBellJourney::CanSpar(FVector Feet,float Yaw) const
{
    if(Has(4)||Running()||Unfurl<.7f)return false;
    const FVector D=Valley::Unreal(Shrine(0)-Feet);
    // The first step of the normal slash closes up to 97 cm. Keep a
    // margin for uneven footing and avoid pulling the view around behind.
    return D.Size2D()<=344.&&D.Size2D()>87.&&
        FVector::DotProduct(D.GetSafeNormal2D(),FRotator(0,Yaw,0).Vector())>.32;
}

int FBellJourney::NextLamp(FVector Feet) const
{
    int Index=-1;
    double Best=1.e9;
    for(int I=1;I<=3;++I)if(!(Lamps&(1<<(I-1))))
    {
        const double D=FVector::DistSquared2D(Feet,Shrine(I));
        if(D<Best){Best=D;Index=I;}
    }
    return Index;
}
bool FBellJourney::Give(int Slot)
{
    if(Has(Slot)||Slot<0||Slot>7)return false;
    Owned|=1<<Slot;
    if(Slot>=4&&Charm<0)Charm=Slot-4;
    return true;
}
bool FBellJourney::Equip(int Slot)
{
    if(!Has(Slot))return false;
    if(Slot<4)Spell=Slot;
    else Charm=Slot-4;
    return true;
}
int FBellJourney::Race(float Dt,FVector Feet)
{
    if(!Running())return 0;
    TimeLeft-=Dt;
    if(TimeLeft<=0){Gate=-1;return -1;}
    if(FVector::DistSquared2D(GateAt(Gate+1),Feet)>3.25*3.25)return 0;
    if(++Gate<Gates)return 1;
    Gate=-1;Tracked=0;
    return 2;
}
// Single versioned word. No location, clock or mid-fight state is persisted.
int32 FBellJourney::Pack(int Cleared,bool Accepted,bool Won) const
{
    return (0x57<<24)|Owned|(Spell<<8)|((Charm+1)<<10)|(Lamps<<13)|(Cleared<<16)|
        (int(Accepted)<<19)|(int(Won)<<20)|(int(DeepClear)<<21)|(Tracked<<22);
}
bool FBellJourney::Load(int32 Data,int& Cleared,bool& Accepted,bool& Won)
{
    if(Data>>24!=0x57)return false;
    FBellJourney J;
    J.Owned=Data&255;J.Spell=(Data>>8)&3;J.Charm=((Data>>10)&7)-1;
    J.Lamps=(Data>>13)&7;J.DeepClear=!!(Data&(1<<21));J.Tracked=(Data>>22)&3;
    const int Mask=(Data>>16)&7;
    const bool Victory=!!(Data&(1<<20));
    if(!J.Has(0)||!J.Has(J.Spell)||(J.Charm>=0&&!J.Has(J.Charm+4))||
        (Victory&&Mask!=7)||((J.Owned>>1)&Mask)!=Mask||(J.Lamps==7&&!J.Has(6))||
        (Victory&&!J.Has(7))||(J.Tracked==3&&!Victory))return false;
    Cleared=Mask;Accepted=!!(Data&(1<<19));Won=Victory;
    *this=J;
    return true;
}
