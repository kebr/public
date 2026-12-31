#include "coop/Tether.h"
#include <cstdio>
#include <cmath>
int main(){using A=Tether::Action;Tether t;int bad=0;auto ck=[&](bool c,const char*n){printf("%s %s\n",c?"ok  ":"FAIL",n);bad+=!c;};
ck(t.Update(100,1000,0)==A::None,"near");ck(t.Update(800,1000,10)==A::Warn,"warn");ck(t.Update(1200,1000,100)==A::Countdown&&t.SecondsLeft(100)==4,"countdown 4");
ck(t.Update(900,1000,2000)==A::Warn,"returning cancels");ck(t.Update(1200,1000,3000)==A::Countdown&&t.Update(1200,1000,6900)==A::Countdown,"timer restarts");
ck(t.Update(1200,1000,7000)==A::Pull,"pull after 4s");ck(t.Update(1200,1000,7100)==A::None,"cooldown");ck(t.Update(1200,1000,10001)==A::Countdown,"again after cooldown");return bad;}
