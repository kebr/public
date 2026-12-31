// Simulated players: real sockets on loopback, through a proxy which drops, delays and reorders.
#include "coop/Net.h"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include <map>
#include <memory>
using S=Net::Status; static int bad=0;
#define CHECK(c,...) do{bool ok=(c);printf("%s ",ok?"ok  ":"FAIL");printf(__VA_ARGS__);puts("");if(!ok)bad++;}while(0)
static void ms(int n){usleep(n*1000);}
struct Proxy{ // one upstream socket per client
  int in; uint16_t port,target; std::map<uint64_t,int> up; std::map<int,sockaddr_in> cl; std::thread th; std::atomic<bool> run{true}; double loss; int lag,jit;
  struct P{uint32_t at;int s;sockaddr_in to;std::vector<char> d;}; std::vector<P> q; std::mt19937 r{5};
  Proxy(uint16_t p,uint16_t t,double l,int lg,int j):port(p),target(t),loss(l),lag(lg),jit(j){in=mk(p);th=std::thread([this]{loop();});}
  ~Proxy(){run=false;th.join();close(in);for(auto&u:up)close(u.second);}
  int mk(uint16_t p){int s=socket(AF_INET,SOCK_DGRAM,0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(p);bind(s,(sockaddr*)&a,sizeof a);fcntl(s,F_SETFL,O_NONBLOCK);return s;}
  void put(int s,sockaddr_in to,char*b,int n){if((r()%1000)/1000.0<loss)return;q.push_back({Net::Now()+lag+(jit?r()%jit:0),s,to,std::vector<char>(b,b+n)});}
  void loop(){sockaddr_in h{};h.sin_family=AF_INET;h.sin_addr.s_addr=htonl(INADDR_LOOPBACK);h.sin_port=htons(target);char b[1500];
    while(run){sockaddr_in f;socklen_t l=sizeof f;int n;while((n=recvfrom(in,b,1500,0,(sockaddr*)&f,&l))>0){uint64_t k=f.sin_port;if(!up.count(k)){up[k]=mk(0);cl[up[k]]=f;}put(up[k],h,b,n);}
      for(auto&u:up)while((n=recvfrom(u.second,b,1500,0,0,0))>0)put(in,cl[u.second],b,n);
      auto t=Net::Now();for(size_t i=0;i<q.size();)if((int)(t-q[i].at)>=0){sendto(q[i].s,q[i].d.data(),q[i].d.size(),0,(sockaddr*)&q[i].to,sizeof(sockaddr_in));q.erase(q.begin()+i);}else i++;
      usleep(1000);}}
};
static PlayerState at(int id,uint32_t t){PlayerState s{};s.time=t+id*100000+1;double a=t/1000.0;s.position[0]=id*1000+900*a;s.position[1]=id;s.rotation[2]=std::fmod(3*a,6.2831853);s.unit=38;s.anim=30;strcpy(s.area,"croft");s.character=id+3;return s;}
int main(){
  {
    Net h;SessionSettings st;st.tetherDistance=4000;CHECK(h.Host(30001,"Host",st),"host opens port");
    Net dup;CHECK(!dup.Host(30001,"x",st)&&dup.GetStatus()==S::Failed,"port in use reported: %s",dup.GetError().c_str());
    Proxy px(30002,30001,0.10,40,30);
    std::vector<std::unique_ptr<Net>> c;for(int i=0;i<3;i++){c.emplace_back(new Net);c[i]->Join("127.0.0.1",30002,("P"+std::to_string(i+1)).c_str());}
    ms(2500);int j=0;for(auto&x:c)j+=x->GetStatus()==S::Joined;CHECK(j==3,"3 clients join with 10%% loss, 40-70 ms lag (%d)",j);
    Net five;five.Join("127.0.0.1",30001,"late");ms(300);CHECK(five.GetStatus()==S::Failed,"5th player refused: %s",five.GetError().c_str());
    uint32_t t0=Net::Now();std::vector<Net*> all={&h};for(auto&x:c)all.push_back(x.get());
    double worst=0,sum=0,back=0;int n=0;std::map<int,double> last;
    while(Net::Now()-t0<5000){uint32_t t=Net::Now()-t0;for(auto*x:all)x->SetLocalState(at(x->GetLocalId(),t));
      if(t>1500)for(auto*x:all)for(int id=0;id<4;id++)if(id!=x->GetLocalId()){PlayerState s;if(x->GetSmoothed(id,150,s)){double age=t-(s.position[0]-id*1000)/0.9;worst=std::max(worst,age);sum+=age;n++;int k=x->GetLocalId()*4+id;if(last.count(k))back=std::max(back,last[k]-s.position[0]);last[k]=s.position[0];}else{bad++;}}
      ms(16);}
    {bool good=true;for(auto*x:all)for(int id=0;id<4;id++)if(id!=x->GetLocalId()){PlayerState q;good=good&&x->GetSmoothed(id,150,q)&&q.character==id+3;}CHECK(good,"characters arrive");}
    CHECK(n>1500,"everybody sees everybody (%d reads)",n);CHECK(worst<600,"lag of remote players: average %.0f ms, worst %.0f ms",sum/n,worst);CHECK(back<60,"no big backwards jumps (%.1f units)",back);
    char nm[16];uint32_t ss;CHECK(c[0]->GetPlayer(0,nm,&ss)&&!strcmp(nm,"Host"),"client knows host name");CHECK(c[0]->GetSettings().tetherDistance==4000,"tether distance reaches client");
    // garbage
    int s=socket(AF_INET,SOCK_DGRAM,0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(30001);std::mt19937 r(1);for(int i=0;i<20000;i++){unsigned char b[1400];int z=r()%700;for(int k=0;k<z;k++)b[k]=r();if(i%2&&z>6){uint32_t m=0x43415254;memcpy(b,&m,4);b[4]=2;b[5]=r()%7;if(b[5]==0)b[5]=3;}sendto(s,b,z,0,(sockaddr*)&a,sizeof a);if(i%50==0)ms(1);}
    ms(200);CHECK(h.GetStatus()==S::Hosting&&h.GetPlayer(1,nm,&ss),"host survives 20000 garbage packets");close(s);
    PlayerState nan=at(1,9999999);nan.position[0]=NAN;int l1=c[0]->GetLocalId();c[0]->SetLocalState(nan);ms(300);PlayerState g;h.GetLatest(l1,g);CHECK(std::isfinite(g.position[0]),"invalid position ignored");{PlayerState odd=at(l1,9999999);odd.character=200;c[0]->SetLocalState(odd);ms(400);h.GetLatest(l1,g);CHECK(g.character<=26,"unknown character replaced");}
    int id2=c[1]->GetLocalId();c[1]->Leave();ms(400);CHECK(!h.GetPlayer(id2,nm,&ss),"leaving frees the slot");
    Net again;again.Join("127.0.0.1",30001,"Back");ms(700);CHECK(again.GetStatus()==S::Joined&&again.GetLocalId()==id2,"slot can be reused");
    h.Leave();ms(500);CHECK(again.GetStatus()==S::Failed,"host leaving ends client: %s",again.GetError().c_str());
  }
  {Net x;x.Join("127.0.0.1",30999,"x");ms(10700);CHECK(x.GetStatus()==S::Failed,"no host: %s",x.GetError().c_str());}
  printf("%d failures\n",bad);return bad!=0;}
