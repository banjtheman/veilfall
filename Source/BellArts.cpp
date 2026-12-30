#include "Trial.h"
#include "Glitchless.h"

// Only contact and well-timed defence refill the bell. A cast cannot charge
// itself or generate a second copy of the sword in FBellReturn.
bool FSunTrial::Cast()
{
    if(!Fighting()||Energy<100||Memory==0||Move==EMove::Eclipse||Freeze>0||
       (Spell==3&&Barrier>0)||Dash>0||Air.InAir()||HurtAge<.18f)return false;
    if(Spell!=3&&(!Clear(Player,Enemy)||Distance()>17.))return false;
    CastBuffer=Energy=CastAge=0;
    CastFrom=Player;CastTo=Enemy;
    CastSpell=Spell;
    FGlitchless::Track(TEXT("bell_cast"),FGlitchlessAttributes().Add(TEXT("art"),Spell).Add(TEXT("enemy"),Id()));
    if(Spell==3){Barrier=8;return true;}
    if(Spell==1)
    {
        // A short, swept approach stops on the near side of both the
        // creature and any cliff edge. Never warp to an airborne enemy.
        const FVector2D Forward=(Enemy-Player).GetSafeNormal();
        for(int I=0;I<24&&Distance()>2.18;++I)
        {
            const FVector2D Next=Player+Forward*.25;
            if(!Clear(Player,Next)||FMath::Abs(Ground(Next,true).Z-Ground(Player,true).Z)>.4)break;
            Player=Next;
        }
        if(Stage==3)BoundPlayer();else Separate();
        DashWait=0;
        ComboWindow=.94f;Chain=1;
    }
    if(Spell==2)Life=FMath::Min(100.f,Life+32.f);
    Wound(Spell==0?42.f:Spell==1?30.f:19.f,false,false,true);
    return true;
}

bool FSunTrial::DamageHero(float Amount,bool MagicHit)
{
    if(Barrier>0)
    {
        Barrier=WardAge=0;
        CastFrom=Player;CastTo=Enemy;
        FGlitchless::Count(TEXT("ward_break"));
        Wound(62,false,false,true);
        return !Fighting();
    }
    Life=FMath::Max(0.f,Life-Amount);
    if(Air.InAir()){bDownstrike=false;Slash=Queue=0;}
    Hurt=.5f;Hits++;
    HurtAge=0;
    Freeze=FMath::Max(Freeze,Stage>=2?.073f:.05f);
    FGlitchless::Count(TEXT("damage_taken"),FGlitchlessAttributes().Add(TEXT("enemy"),Id()).Add(TEXT("rift"),MagicHit));
    if(Life>0)return false;
    Finish(false);
    return true;
}

void FSunTrial::Magic(float Dt)
{
    CastAge+=Dt;WardAge+=Dt;PerfectAge+=Dt;
    Barrier=FMath::Max(0.f,Barrier-Dt);
    if(CastBuffer>0&&Dt>0)
    {
        CastBuffer=FMath::Max(0.f,CastBuffer-Dt);
        if(Cast()&&!Fighting())return;
    }
    if(!Elite()||Dt<=0)return;
    // A second rhythm in the optional vigils. Telegraph the exact patch
    // under the player, then leave it fixed even if the player moves away.
    MineAge+=Dt;
    const float Old=MineTime;
    MineTime-=Dt;
    if(Old>1.48f&&MineTime<=1.48f)Mine=Player;
    if(MineTime>0)return;
    MineTime=bUndertow?(bCrowned?3.1f:4.45f):5.15f;
    MineAge=0;
    if((Mine-Player).Size()<1.86&&Dash<.02&&Air.Height<.48&&HurtAge>.48f)
        DamageHero(16,true);
    else Charge(18);
}
