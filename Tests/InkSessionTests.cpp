#include "InkSession.hpp"
#include <cassert>
#include <cstdio>
using namespace ink;
int main(){
    Session s; s.speed(0,1);
    assert(s.frame(600).pen==settled && s.state()==Stage::Hold);
    s.present(true,601);s.present(true,602);
    auto a=s.frame(603);assert(a.pen==settled&&a.wash>.47&&a.wash<.48);
    s.present(false,604);assert(s.pending());
    s.present(false,604.4);assert(s.frame(605).pen==settled);
    assert(std::abs(s.frame(605.5).pen-.3)<.001);
    s.speed(606,.5);s.present(true,610);
    assert(std::abs(s.frame(612).pen-2.8)<.001);
    s.present(false,612);s.present(true,613);
    assert(!s.pending()&&s.frame(613.5).wash>.8);
    assert(s.frame(615).pen==0&&s.state()==Stage::Clear);
    assert(s.frame(998).pen==0);
    s.present(false,1000);s.present(false,1001);
    assert(s.frame(1002).pen==1);
    s.speed(1002,0);assert(s.frame(1050).pen==1);
    s.speed(1050,1.5);assert(s.frame(1052).pen==4);
    s.present(true,1052);s.speed(1054,1);
    assert(s.frame(1055).pen==4);s.present(false,1055);
    assert(std::abs(s.frame(1057).pen-.8)<.001);
    puts("hold, partial lock, deferred unlock, re-lock, deduplication, rate, pause, long gaps OK");
}
