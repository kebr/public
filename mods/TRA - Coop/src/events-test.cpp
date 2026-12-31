// Events, big messages and enemy packets through the same lossy proxy as net.cpp
#define main net_main
#include "net.cpp"
#undef main
#include "coop/Pack.h"
#include "coop/Blocker.h"
static std::vector<uint8_t> save(uint32_t seed){std::mt19937 r(seed);std::vector<uint8_t> d(0x17C00);for(int k=0;k<400;k++){size_t a=r()%(d.size()-300);int n=r()%200;for(int i=0;i<n;i++)d[a+i]=r()%5?r():0;}return d;}
int main(){
  { std::mt19937 r(3);int f=0;for(int i=0;i<3000;i++){size_t n=r()%600+1;if(i==0)n=0x17C00;if(i==1)n=200000;std::vector<uint8_t> d(n);int m=r()%4;for(auto&b:d)b=m==0?0:m==1?r():m==2?(r()%8?0:r()):(r()%8?r():0);auto p=Pack::Compress(d.data(),n);std::vector<uint8_t> o(n);if(!Pack::Decompress(p.data(),p.size(),o.data(),n)||o!=d)f++;
      if(!p.empty()){p[r()%p.size()]^=1<<r()%8;Pack::Decompress(p.data(),p.size(),o.data(),n);p.resize(r()%p.size()+0);Pack::Decompress(p.data(),p.size(),o.data(),n);}}
    CHECK(!f,"packing 3000 buffers, damaged ones stay in bounds");auto s=save(1);CHECK(Pack::Compress(s.data(),s.size()).size()<s.size(),"save memory %zu packs to %zu",s.size(),Pack::Compress(s.data(),s.size()).size());}
  { float o[3]={0,0,0};float p[3]={200,0,0},c[3]={90,0,0};bool b=Blocker::Block(p,c,o,110,350);CHECK(b&&std::fabs(c[0]-110)<.01,"walking in stops at contact (%.1f)",c[0]);
    float p2[3]={50,0,0},c2[3]={60,0,0};CHECK(!Blocker::Block(p2,c2,o,110,350),"walking out is free");float c3[3]={40,0,0};Blocker::Block(p2,c3,o,110,350);CHECK(std::fabs(c3[0]-50)<.01,"no deeper when overlapping");
    float c4[3]={90,0,400};CHECK(!Blocker::Block(p,c4,o,110,350),"passes above");float q[3]={50,50,0};bool nan=false;for(int i=0;i<100000;i++){float n[3]={q[0]+(rand()%41-20),q[1]+(rand()%41-20),0};Blocker::Block(q,n,o,110,350);if(!(n[0]==n[0]))nan=true;memcpy(q,n,12);}CHECK(!nan,"random walk stays valid");}
  Net h;SessionSettings st;h.Host(30011,"Host",st);Proxy px(30012,30011,0.15,40,40);Net c[3];for(auto&x:c)x.Join("127.0.0.1",30012,"c");ms(2500);
  Net*all[4]={};all[0]=&h;for(auto&x:c)if(x.GetLocalId()>0)all[x.GetLocalId()]=&x;CHECK(all[1]&&all[2]&&all[3],"3 clients in, 15%% loss, 40-80 ms");
  for(int i=0;i<4;i++){auto l=at(i,1);l.time=Net::Now();all[i]->SetLocalState(l);}ms(300);
  auto big=save(7);auto pk=Pack::Compress(big.data(),big.size());auto t0=Net::Now();h.SendEvent(Net::Everybody,1,pk.data(),pk.size());
  // everybody sends 300 numbered events to everybody, and to one target
  std::map<int,std::vector<uint32_t>> got[4];int bigs=0,priv=0,wrong=0;uint32_t bigAt=0,evAt=0;int lo=0,hi=0;std::map<int,int> en;int enBad=0;
  for(int k=0;k<100;k++)for(int i=0;i<4;i++){uint32_t v=k;all[i]->SendEvent(Net::Everybody,2,&v,4);if(k%30==0){uint8_t t=(i+1+k/30%3)%4;all[i]->SendEvent(t,3,&t,1);}}
  std::vector<EnemyState> e(30);for(int i=0;i<30;i++){e[i]={};e[i].id=100+i;e[i].health=5;}e[3].position[1]=INFINITY;
  while(Net::Now()-t0<14000){for(int i=0;i<4;i++){auto l=at(i,1);l.time=Net::Now();all[i]->SetLocalState(l);}
    if(Net::Now()-t0<8000){all[2]->SendEnemies(e.data(),30);}
    for(int i=0;i<4;i++){NetEvent v;while(all[i]->PollEvent(v)){if(v.type==1){bigs++;bigAt=std::max(bigAt,Net::Now()-t0);if(v.data!=pk||v.from!=0)wrong++;}else if(v.type==2){uint32_t n;memcpy(&n,v.data.data(),4);evAt=Net::Now()-t0;got[i][v.from].push_back(n);}else if(v.type==3){priv++;if(v.data[0]!=i)wrong++;}}
      EnemyUpdate u;while(all[i]->PollEnemies(u)){en[i]++;int age=Net::Now()-u.time;lo=std::min(lo,age);hi=std::max(hi,age);if(u.owner!=2||age<-100||age>400||(u.enemies.size()!=23&&u.enemies.size()!=6))enBad++;}}
    ms(10);}
  CHECK(bigs==3&&!wrong,"save memory (%zu bytes) arrives intact at all clients, slowest %u ms",pk.size(),bigAt);
  int full=0;for(int i=0;i<4;i++)for(auto&g:got[i]){bool ok=g.second.size()==100&&g.first!=i;for(size_t k=0;ok&&k<100;k++)ok=g.second[k]==k;full+=ok;if(!ok)printf("  %d<-%d: %zu, first %u last %u\n",i,g.first,g.second.size(),g.second.front(),g.second.back());}CHECK(full==12,"events complete and in order between all pairs (%d of 12), done after %u ms",full,evAt);
  CHECK(priv==16,"private events only reach their target (%d of 16)",priv);
  CHECK(en[0]>50&&en[1]>50&&en[3]>50&&!en[2]&&!enBad,"enemy packets reach the others (%d %d %d, %d bad), broken enemy dropped, age %d to %d ms",en[0],en[1],en[3],enBad,lo,hi);
  // junk on the reliable channel from a real client address is refused without its token
  int s=socket(AF_INET,SOCK_DGRAM,0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(30011);std::mt19937 r(1);for(int i=0;i<20000;i++){unsigned char b[1400];int z=r()%1200+6;for(int k=0;k<z;k++)b[k]=r();uint32_t m=0x43415254;memcpy(b,&m,4);b[4]=2;b[5]=6+r()%3;sendto(s,b,z,0,(sockaddr*)&a,sizeof a);if(i%50==0)ms(1);}ms(200);CHECK(h.GetStatus()==S::Hosting,"host survives junk events");close(s);
  c[0].Leave();ms(300);Net n;n.Join("127.0.0.1",30011,"new");ms(500);uint32_t v=5;h.SendEvent(n.GetLocalId(),2,&v,4);ms(200);NetEvent ev;CHECK(n.PollEvent(ev)&&ev.type==2,"new player in an old slot gets events");
  for(auto*x:{&c[1],&c[2]})x->Leave();
  printf("%d failures\n",bad);return bad!=0;}
