// Items.cpp against the real item and hole code of the game: tra.bin is mapped where the game would be, 32 bit
#define TRAE 1
#define __int16 short
#define __int64 long long
#define __int32 int
#define __int8 char
#define __cdecl
#define __thiscall
#define __stdcall
#define private public
#include "coop/Items.h"
#undef private
#include "game/Game.h"
#include "instance/Instances.h"
#include "util/Hooking.h"
#include <sys/mman.h>
#include <cstdio>
#include <cstdlib>
#include "../hook/src/instance/Instances.cpp"
#include "../hook/src/coop/Items.cpp"
static int bad=0;
#define CHECK(c,...) do{bool ok=(c);printf("%s ",ok?"ok  ":"FAIL");printf(__VA_ARGS__);puts("");if(!ok)bad++;}while(0)
static uint32_t now=1000;uint32_t Net::Now(){return now;}
Net::Net(){}Net::~Net(){}
struct Sent{int target;uint8_t type;std::vector<uint8_t>d;};static std::vector<Sent> sent;
void Net::SendEvent(int t,uint8_t ty,const void*p,size_t n){sent.push_back({t,ty,std::vector<uint8_t>((const uint8_t*)p,(const uint8_t*)p+n)});}
GameTracker* Game::GetGameTracker() noexcept{return (GameTracker*)0x838330;}
Instance* Game::GetPlayerInstance() noexcept{return *(Instance**)0x83833C;}
static std::map<uintptr_t,void*> hooks;
int MH_CreateHook(void*a,void*h,void**o){hooks[(uintptr_t)a]=h;*o=a;return 0;}int MH_EnableHook(void*){return 0;}
static void stub(uintptr_t a,void*f){auto p=(uint8_t*)a;p[0]=0xE9;*(int32_t*)(p+1)=(int32_t)((uintptr_t)f-a-5);}
static void ret(uintptr_t a){*(uint8_t*)a=0xC3;}
template<class T>static T&F(void*p,int o){return *(T*)((char*)p+o);}
static Instance* player;static char*P;static int created=0,assertions=0,loadFails=0;
static std::vector<Instance*> all;
static void link(Instance*i){F<Instance*>(i,8)=*(Instance**)0x817D64;*(Instance**)0x817D64=i;}
static Instance* make(int family,int type,int id){auto i=(Instance*)aligned_alloc(16,0x400);memset(i,0,0x400);auto d=(char*)calloc(1,0x100);F<uint16_t>(d,2)=type;F<uint16_t>(d,4)=family;F<void*>(i,0x1C0)=d;F<void*>(i,0x23C)=calloc(1,0x100);F<int>(i,0x1D0)=id;return i;}
static void unlink(){ // the game frees what is marked
  for(Instance**p=(Instance**)0x817D64;*p;){if(F<unsigned>(*p,0xA4)&0x20)*p=F<Instance*>(*p,8);else p=(Instance**)((char*)*p+8);}}
static std::set<int> dead;
static void Kill(Instance*i){F<unsigned>(i,0xA4)|=0x20;if(!F<void*>(i,0xB8))dead.insert(F<int>(i,0x1D0));}
// item instances: real handler behind our hook
static void ItemFn(Instance*i,int id,int data){int m[2]={id,data};((int(*)(Instance*,int*))hooks[0x5319B0])(i,m);}
static void attach(Instance*i,int slot){F<int>(i,0x1D0)=F<int>(i,0x1D0)?F<int>(i,0x1D0):0x5000+created++;F<void*>(i,0xB8)=player;F<void*>(i,0x214)=(void*)ItemFn;auto d=F<char*>(i,0x1C0);F<uint8_t>(d,0x4D)=slot;F<int16_t>(d,0x64)=99;F<Instance*>(P,0x3EC+slot*8)=i;}
static void Give(int slot,int,int count){if(loadFails){loadFails--;return;}if(*(char*)0x86DFF2!=1)bad++,puts("not quiet");auto i=make(0xB00B,0x23,0);attach(i,slot);link(i);if(count)Hooking::Call(0x4580B0,i,0x40076,count&0xFF);}
static int PickUpFn(char*pl,Instance*i){int slot=F<uint8_t>(F<char*>(i,0x1C0),0x4D);auto have=F<Instance*>(P,0x3EC+slot*8);if(have){Hooking::Call(0x4580B0,have,0x40076,(int)F<int16_t>(F<char*>(have,0x23C),0x4C)+1);Kill(i);}else{attach(i,slot);F<int16_t>(F<char*>(i,0x23C),0x4C)=1;}return 0;}
static void PlayerFn(Instance*,int id,int data){if(id==0x40073)Hooking::Call(0x5A1D70,data);}
static void newPlayer(){player=make(1,1,1);free(F<void*>(player,0x23C));auto e=(char*)calloc(1,0x2000);F<void*>(player,0x23C)=e;P=e+0x70;*(char**)0x86C90C=P;*(Instance**)0x83833C=player;F<void*>(player,0x214)=(void*)PlayerFn;F<float>(P,0x6C0)=100;F<void*>(P,0x1FC)=calloc(1,0x300);}
// holes: real state machine
struct Hole{Instance*i;char*states;char*trans;};static std::map<Instance*,Hole> machines;
static int HoleQuery(Instance*i,int q){auto&h=machines[i];if(q==0xE7)return (int)h.states;if(q==0xE8)return (int)h.trans;return 0;}
static void HoleFn(Instance*i,int id,int data){int m[2]={id,data};((int(*)(Instance*,int*))0x533D10)(i,m);}
static int Assertion(){assertions++;return 0;}
// states 1,2,3; transitions 10:1->2 11:1->3 (only if direct) 12:3->1
static Instance* hole(int id,int slot,bool direct=true){auto i=make(0xB00B,6,id);auto st=(char*)calloc(1,0x100),tr=(char*)calloc(1,0x100);int off[4]={0};
  auto T=[&](int n,int tid,char*to){auto t=tr+n*0x24;F<uint16_t>(t,0)=0x2776;F<int16_t>(t,2)=tid;F<char*>(t,0x14)=to;return t;};
  char*s1=st,*s2=st+0x1C+8,*s3=s2+0x1C;auto S=[&](char*s,int sid,int n){F<uint16_t>(s,0)=0x2714;F<int16_t>(s,2)=sid;F<int>(s,0x18)=n;F<uint8_t>(s,7)=0;};
  S(s1,1,direct?2:1);S(s2,2,0);S(s3,3,1);F<char*>(s1,0x1C)=T(0,10,s2);auto t11=T(1,11,s3);if(direct)F<char*>(s1,0x20)=t11;else memmove(s1+0x20,s2,0x60),s2-=4,s3-=4,F<char*>(tr,0x14)=s2,F<char*>(tr+0x24,0x14)=s3;F<char*>(s3,0x1C)=T(2,12,s1);
  auto m=(char*)calloc(1,0x70);F<char*>(m,0)=s1;F<char*>(m,4)=s1;F<char*>(i,0x258)=m;F<uint8_t>(F<char*>(i,0x1C0),0x3A)=slot;F<void*>(i,0x210)=(void*)HoleQuery;F<void*>(i,0x214)=(void*)HoleFn;machines[i]={i,st,tr};link(i);return i;}
static int cur(Instance*i){return F<int16_t>(F<char*>(F<char*>(i,0x258),4),2);}static bool moving(Instance*i){return F<char*>(F<char*>(i,0x258),8);}
static void finish(Instance*i){auto m=F<char*>(i,0x258);if(F<char*>(m,8)){auto s=F<char*>(m,8);((void(__attribute__((thiscall))*)(void*,Instance*,char*))0x533010)(m,i,s);}}
static Items* it;static Net* net;
static void run(int ms){for(int t=0;t<ms;t+=16){now+=16;for(auto&h:machines)if(t%800<16&&t)finish(h.first);it->Update(true);unlink();}}
static Instance* pickup(int id,int slot){auto i=make(0xB00B,0x23,id);F<uint8_t>(F<char*>(i,0x1C0),0x4D)=slot;link(i);return i;}
static void grab(Instance*i){((int(*)(char*,Instance*))hooks[0x5B0C10])(P-0x70,i);}
static void use(int slot){auto i=F<Instance*>(P,0x3EC+slot*8);Hooking::Call(0x4580B0,i,0x800120,0);}
static bool in(Instance*i){for(auto p=*(Instance**)0x817D64;p;p=F<Instance*>(p,8))if(p==i)return true;return false;}
static int n(int slot){return it->GetCount(slot);}
template<class T>static void recv(int from,uint8_t ty,T e){NetEvent v;v.from=from;v.type=ty;v.data.assign((uint8_t*)&e,(uint8_t*)&e+sizeof e);it->Receive(v);}
static int count(int ty){int c=0;for(auto&s:sent)c+=s.type==ty;return c;}
static bool verbose=getenv("V");
int main(){
  auto f=fopen("/root/work/out/tra.bin","rb");auto m=(char*)mmap((void*)0x400000,0x900000,7,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);if(m!=(char*)0x400000){puts("no map");return 1;}
  size_t got=fread(m,1,0x900000,f);printf("game code %zu bytes\n",got);memset((void*)0x812000,0,0x90000);
  *(char**)0x88F370=(char*)calloc(1,0x17C00);*(char**)0x895404=*(char**)0x88F370;
  for(auto a:{0x458A90,0x5349F0,0x5349A0,0x458D40,0x458E80,0x534A30,0x534AA0,0x54D090,0x4C0950,0x461370,0x524DD0,0x5A1930})ret(a);
  stub(0x459820,(void*)Kill);stub(0x5B0890,(void*)Give);stub(0x5B0C10,(void*)PickUpFn);stub(0x4E8540,(void*)Assertion);
  net=new Net;net->m_status=Net::Status::Hosting;it=new Items(*net,[](const std::string&s){if(verbose)printf("     %u %s\n",now,s.c_str());});it->Install();it->StatusChanged();
  newPlayer();auto h=hole(700,8);auto h2=hole(701,8,false);auto c1=pickup(101,8);auto c2=pickup(102,8);auto c3=pickup(103,8);
  run(1500);CHECK(cur(h)==1&&n(8)==0,"level starts, nothing changes by itself");
  grab(c1);run(300);CHECK(n(8)==1&&count(EVENT_ITEM_TAKEN)==1&&in(c1),"own cog: told once, stays in our hands");
  grab(c2);run(300);CHECK(n(8)==2&&count(EVENT_ITEM_TAKEN)==2&&count(EVENT_ITEM_SCRIPT)==0,"second cog: x2");
  auto ep=it->m_book.m_epoch;
  recv(1,EVENT_ITEM_TAKEN,ItemTakenEvent{ep,103,8,1});run(300);CHECK(n(8)==3&&!in(c3)&&dead.count(103),"other player's cog: gone from the level, x3 here");
  recv(1,EVENT_ITEM_TAKEN,ItemTakenEvent{ep,500,33,1});run(300);CHECK(n(33)==1&&created,"item we never had is created by the game");
  use(8);CHECK(n(8)==2&&count(EVENT_ITEM_USED)==1,"used one, real item code counts down");Hooking::Call(0x4580B0,h,0x800091,11);run(300);CHECK(count(EVENT_ITEM_HOLE)==1&&it->m_book.GetHoles().at(700).state==3,"hole told to the others while it still moves");run(1500);CHECK(cur(h)==3&&count(EVENT_ITEM_HOLE)==1,"and only once");
  int holes=count(EVENT_ITEM_HOLE);
  auto h3=hole(702,9);recv(2,EVENT_ITEM_HOLE,ItemHoleEvent{ep,702,3});recv(2,EVENT_ITEM_USED,ItemCountEvent{ep,8,1});run(150);CHECK(moving(h3)&&cur(h3)==1,"hole filled by another: plays the transition here");run(2500);CHECK(cur(h3)==3&&n(8)==1&&count(EVENT_ITEM_HOLE)==holes,"ends filled, item gone, no echo");
  recv(2,EVENT_ITEM_HOLE,ItemHoleEvent{ep,701,3});run(3000);CHECK(cur(h2)==3&&!assertions,"hole without a direct way jumps there");
  use(8);CHECK(!F<Instance*>(P,0x3EC+64)&&n(8)==0,"last one used: slot empty through the real removal code");run(500);CHECK(count(EVENT_ITEM_SCRIPT)==0,"nothing mistaken for a script");
  recv(1,EVENT_ITEM_USED,ItemCountEvent{ep,33,1});run(300);CHECK(n(33)==0&&!GetItem(33),"others used it: removed here");
  loadFails=1;recv(1,EVENT_ITEM_TAKEN,ItemTakenEvent{ep,501,9,1});run(500);CHECK(n(9)==0&&count(EVENT_ITEM_SCRIPT)==0,"object can't be loaded yet");run(4000);CHECK(n(9)==1,"works later");
  // script gives an item here and there
  *(char*)0x86DFF2=1;Give(12,-1,1);*(char*)0x86DFF2=0;run(300);CHECK(count(EVENT_ITEM_SCRIPT)==1,"script gift told");recv(1,EVENT_ITEM_SCRIPT,ItemCountEvent{ep,12,1});recv(2,EVENT_ITEM_SCRIPT,ItemCountEvent{ep,12,1});run(300);CHECK(n(12)==1,"three machines ran the script: one item");
  // checkpoint, then more, then the host dies
  it->OnSaved(false);auto c4=pickup(104,8);auto hx=hole(703,9);run(300);grab(c4);use(9);Hooking::Call(0x4580B0,hx,0x800091,11);run(1500);CHECK(n(8)==1&&n(9)==0&&cur(hx)==3,"more after the checkpoint");
  F<float>(P,0x6C0)=0;run(500);it->OnRestored(false);CHECK(sent.back().type==EVENT_ITEM_ALL,"host died, others get the items of the checkpoint");
  *(Instance**)0x817D64=nullptr;machines.clear();newPlayer();c4=pickup(104,8);c1=pickup(101,8);h=hole(700,8);hx=hole(703,9);run(4000);
  CHECK(n(8)==0&&n(9)==1&&n(12)==1&&in(c4)&&!in(c1)&&cur(h)==3&&cur(hx)==1,"level and items as at the checkpoint (%d %d %d %d %d %d %d)",n(8),n(9),n(12),in(c4),in(c1),cur(h),cur(hx));
  recv(1,EVENT_ITEM_TAKEN,ItemTakenEvent{ep,105,8,1});run(300);CHECK(n(8)==0,"late news from before is ignored");
  // the same machine as a client that dies
  net->m_status=Net::Status::Joined;net->m_localId=2;it->StatusChanged();sent.clear();run(500);{ItemBook host([&](int,uint8_t t,const void*p,size_t s){NetEvent v;v.from=0;v.type=t;v.data.assign((uint8_t*)p,(uint8_t*)p+s);it->Receive(v);});for(int i=0;i<9;i++)host.Clear();for(int i=0;i<5;i++)host.m_now.pool[0]=5;host.m_now.pool[25]=1;host.m_now.taken={104};host.m_now.holes[703]={3,0};host.SendAll(2);
    run(4000);CHECK(n(8)==5&&n(33)==1&&!in(c4)&&cur(hx)==3&&n(9)==0,"client takes over what the host has");
    grab(pickup(106,8));use(33);run(300);CHECK(n(8)==6&&n(33)==0,"picks up and uses");sent.clear();
    F<float>(P,0x6C0)=0;run(300);it->OnRestored(false);*(Instance**)0x817D64=nullptr;machines.clear();newPlayer();*(char*)0x86DFF2=1;Give(33,-1,1);Give(9,-1,2);*(char*)0x86DFF2=0;c4=pickup(104,8);auto c6=pickup(106,8);hx=hole(703,9);run(4000);
    CHECK(n(8)==6&&n(33)==0&&n(9)==0&&!in(c4)&&!in(c6)&&cur(hx)==3&&sent.empty(),"client dies: keeps all items, holes stay filled, says nothing (%d %d %d, %zu sent)",n(8),n(33),n(9),sent.size());
    it->OnSwitched();newPlayer();run(1500);CHECK(n(8)==6&&sent.empty(),"character change keeps items"); }
  // host walks into a new level where the game takes the items away
  net->m_status=Net::Status::Hosting;net->m_localId=0;it->StatusChanged();run(500);newPlayer();run(1500);CHECK(n(8)==0&&sent.back().type==EVENT_ITEM_POOL,"new level: the game decides");
  CHECK(!assertions,"no assertions of the game");printf("%d failures\n",bad);return bad!=0;}
