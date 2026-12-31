// ItemBook on 4 machines with delays, against what really happened
#include "coop/ItemBook.h"
#include <cstdio>
#include <deque>
#include <random>
#include <memory>
static int bad=0;
#define CHECK(c,...) do{bool ok=(c);printf("%s ",ok?"ok  ":"FAIL");printf(__VA_ARGS__);puts("");if(!ok)bad++;}while(0)
struct Msg{uint32_t at;int from;uint8_t type;std::vector<uint8_t>d;};
struct Sim{
  uint32_t now=1000;std::deque<Msg> up[4],down[4];std::unique_ptr<ItemBook> b[4];int lag;std::mt19937 r{1};
  void push(std::deque<Msg>&q,Msg m){uint32_t t=now+lag/2+r()%(lag/2+1);if(!q.empty())t=std::max(t,q.back().at);m.at=t;q.push_back(m);}
  void route(int from,int target,uint8_t type,std::vector<uint8_t>d){if(from!=0){push(up[from],{0,from,type,d});return;}for(int i=1;i<4;i++)if(target==-1||target==i)push(down[i],{0,from,type,d});}
  Sim(int l):lag(l){for(int i=0;i<4;i++)b[i].reset(new ItemBook([this,i](int t,uint8_t ty,const void*p,size_t n){route(i,t,ty,std::vector<uint8_t>((const uint8_t*)p,(const uint8_t*)p+n));}));b[0]->Lead(0);for(int i=1;i<4;i++)b[i]->Join(i);b[0]->SendAll(-1);}
  static int slot(int id){return id>=500?8+(id-500)/10%4:-1;}
  void step(int ms=10){now+=ms;for(int i=1;i<4;i++){while(!up[i].empty()&&up[i].front().at<=now){auto m=up[i].front();up[i].pop_front();for(int k=1;k<4;k++)if(k!=i)push(down[k],m);b[0]->Receive(i,m.type,m.d,now,slot);}
     while(!down[i].empty()&&down[i].front().at<=now){auto m=down[i].front();down[i].pop_front();b[i]->Receive(m.from,m.type,m.d,now,slot);}}
     for(auto&x:b)x->Update(now);}
  void run(int ms){for(int i=0;i<ms;i+=10)step();}
  bool same(){for(int i=1;i<4;i++){for(int s=8;s<40;s++)if(b[i]->GetPool(s)!=b[0]->GetPool(s))return false;if(b[i]->GetTaken()!=b[0]->GetTaken()||b[i]->GetHoles().size()!=b[0]->GetHoles().size())return false;auto h=b[0]->GetHoles().begin();for(auto&k:b[i]->GetHoles()){if(k.first!=h->first||k.second.state!=h->second.state)return false;++h;}}return true;}
};
int main(){
  { Sim s(100);s.run(500);CHECK(s.b[3]->IsSynced(),"clients get the host's items");
    s.b[1]->Take(100,8,1,s.now);s.b[2]->Take(100,8,1,s.now);s.run(6000);CHECK(s.same()&&s.b[0]->GetPool(8)==1,"same cog taken twice at once counts once");
    s.b[2]->Use(8,1,s.now);s.b[2]->SetHole(501,3,s.now);s.run(300);CHECK(s.same()&&s.b[3]->GetPool(8)==0&&s.b[3]->GetHoles().at(501).state==3,"used by one, gone for all, hole filled for all");
    s.b[0]->Save();s.b[1]->Take(101,8,1,s.now);s.b[3]->SetHole(502,3,s.now);s.run(300);
    s.b[1]->Take(102,8,1,s.now);s.b[0]->Rollback();s.b[0]->SendAll(-1);s.b[2]->Use(8,1,s.now);s.run(5000);
    CHECK(s.same()&&s.b[1]->GetPool(8)==0&&s.b[1]->GetTaken().size()==1&&s.b[1]->GetHoles().size()==1,"host dies: back to the checkpoint, late news from before is dropped");
    for(int i=0;i<4;i++){s.b[i]->ScriptChange(9,1,s.now);s.run(i==2?3000:70);}s.run(5000);CHECK(s.same()&&s.b[0]->GetPool(9)==1,"script gives an item on every machine: one");
    for(int i=0;i<2;i++){s.b[i]->ScriptChange(9,-1,s.now);s.run(500);}s.run(5000);CHECK(s.same()&&s.b[0]->GetPool(9)==0,"script takes it on two machines: one");
    for(int k=0;k<3;k++)s.b[0]->Take(200+k,8,1,s.now);s.run(5000);
    s.b[1]->Use(8,1,s.now);s.b[2]->SetHole(505,3,s.now);s.run(20);s.b[2]->Use(8,1,s.now);s.b[1]->SetHole(505,3,s.now);s.run(9000);CHECK(s.same()&&s.b[0]->GetPool(8)==2,"two fill the same hole at once: one item used (%d left)",s.b[0]->GetPool(8));
    s.b[1]->Use(8,2,s.now);s.b[2]->Use(8,2,s.now);s.run(9000);CHECK(s.same()&&s.b[0]->GetPool(8)==0,"two use the last ones in different places");s.b[3]->Take(300,8,1,s.now);s.run(9000);CHECK(s.same()&&s.b[0]->GetPool(8)==1,"and the next one counts again");
    std::mt19937 r(2);for(int i=0;i<200000;i++){std::vector<uint8_t>d(r()%90);for(auto&x:d)x=r()%4?0:r();s.b[1]->Receive(r()%6-1,r()%16,d,s.now,Sim::slot);}CHECK(true,"junk"); }
  int wrong=0;for(int seed=0;seed<300;seed++){Sim s(40+seed%5*80);s.r.seed(seed);s.run(600);std::map<int,int> truth;std::set<int> t;int nextHole=500;
    for(int k=0;k<60;k++){int p=s.r()%4;int sl=8+s.r()%4;int op=s.r()%10;
      if(op<5){int id=1+s.r()%60;sl=8+id%4;s.b[p]->Take(id,sl,1,s.now);if(t.insert(id).second)truth[sl]++;}
      else if(op<8){if(s.b[p]->GetPool(sl)>0&&truth[sl]>0){s.b[p]->Use(sl,1,s.now);truth[sl]--;}}
      else if(op<9)s.b[p]->SetHole(500+nextHole++%60,s.r()%4,s.now);
      else {s.b[0]->SendAll(1+s.r()%3);}
      s.run(s.r()%3?400:900);if(s.r()%12==0){s.run(3000);s.b[0]->Save();}}
    s.run(8000);bool ok=s.same();for(int sl=8;sl<12;sl++)ok&=s.b[0]->GetPool(sl)==truth[sl];if(!ok)wrong++;}
  CHECK(!wrong,"300 random games end the same on all machines and add up (%d wrong)",wrong);
  printf("%d failures\n",bad);return bad!=0;}
