// Small, independent C++17 substitutes for the types referenced by the excerpt.
// There is no engine runtime, world query or network connection in this test.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <vector>

using uint8 = std::uint8_t;
using TCHAR = char;
template<class T> using TArray = std::vector<T>;
#define TEXT(x) x
#define UE_ARRAY_COUNT(a) std::size(a)
struct FKeeperJump {};
namespace FMath {
    using std::min;
    using std::max;
    template<class T> T Min(T a,T b) { return min(a,b); }
    template<class T> T Max(T a,T b) { return max(a,b); }
    template<class T> T Clamp(T x,T lo,T hi) { return std::clamp(x,lo,hi); }
    double Abs(double x) { return std::abs(x); }
}
struct FVector {
    double X,Y,Z;
    FVector(double x,double y,double z):X(x),Y(y),Z(z) {}
};
struct FVector2D {
    double X=0,Y=0;
    FVector2D operator-(FVector2D b) const { return {X-b.X,Y-b.Y}; }
    FVector2D operator+(FVector2D b) const { return {X+b.X,Y+b.Y}; }
    FVector2D operator*(double k) const { return {X*k,Y*k}; }
    static double DotProduct(FVector2D a,FVector2D b) { return a.X*b.X+a.Y*b.Y; }
    double SizeSquared() const { return DotProduct(*this,*this); }
    double Size() const { return std::sqrt(SizeSquared()); }
    bool IsNearlyZero() const { return SizeSquared()<1e-8; }
    FVector2D GetSafeNormal() const { return IsNearlyZero()?FVector2D{}:*this*(1/Size()); }
    FVector2D GetRotated(double degrees) const {
        const double t=degrees*std::acos(-1.)/180.;
        return {X*std::cos(t)-Y*std::sin(t),X*std::sin(t)+Y*std::cos(t)};
    }
};
