#include "../mac/walk.h"
#include "crossing.h"
#include <cassert>
#include <random>
#include <set>
#include <string>
#include <cstdio>

using Aim=Walk::Aim;
using M=Walk::M;
int main(){
    std::mt19937 gen(9931);
    auto draw=[&](){return std::generate_canonical<double,32>(gen);};
    Outings trips;
    int counts[5]{},since=2;
    std::set<std::string> patterns;
    for(int i=0;i<1000;i++){
        Aim previous=trips.last;
        Aim aim=trips.pick(draw(),30+gen()%71,true,false);
        assert(aim!=previous);
        ++counts[int(aim)];
        Walk pet;
        pet.begin(gen(),1920,77,30,42,aim);
        if(aim==Aim::Collect){
            assert(since>=2);
            since=0;
            pet.plan(0x41,1400,615,false);
        }else ++since;
        pet.world.height=1080;
        pet.world.windows={{1,90,100,1200,970},{2,1320,0,1910,810}};
        pet.world.pointer=true;
        pet.world.mx=880;pet.world.my=450;
        std::string path;
        while(!pet.finished && pet.elapsed<40){
            auto prev=pet.mode;
            pet.tick(1./30,false);
            assert(pet.mode!=M::Chase);
            if(prev!=pet.mode)path+=char('a'+int(pet.mode));
        }
        assert(pet.finished && (aim==Aim::Collect)==bool(pet.pose.loot.carry));
        patterns.insert(path);
    }
    for(auto count:counts)assert(count>50);
    assert(counts[4]<260 && patterns.size()>50);
    printf("1000 outings, same windows and still pointer: peek %d, explore %d, wander %d, play %d, loot %d, chase 0, distinct paths %zu\n",
        counts[0],counts[1],counts[2],counts[3],counts[4],patterns.size());
    for(int i=0;i<400;i++)assert(trips.pick(draw(),77,false,false)!=Aim::Collect);
    assert(trips.pick(draw(),77,false,true)==Aim::Collect);

    using namespace breach;
    Crossing board(51);Life pet(20);pet.loot.shelf=0x426071;
    Outings policy;
    policy.home(0,draw());
    assert(policy.command(1,true,true,false,false)=='G');
    assert(policy.command(1,true,false,true,false)=='R');
    assert(policy.command(10000,false,false,false,false)=='P');
    double last=0,minimum=1e9,maximum=0;
    int n=0;
    for(int i=0;i<86400*10;i++){
        double t=i*.1;
        char old=board.phase;
        if(i%2==0)board.receive(42,board.trip,policy.command(t,true,false,false,board.away()&&board.age>=15));
        board.tick(pet,.1f,{});
        if(old=='H' && board.phase=='O'){
            assert(t-last>=360);
            minimum=std::min(minimum,t-last);maximum=std::max(maximum,t-last);
            ++n;
        }
        if(old!='H' && board.phase=='H'){
            last=t;policy.home(t,draw());
        }
    }
    printf("24h connected simulation: %d automatic outings, home durations %.1f to %.1f seconds\n",n,minimum,maximum);
    assert(n>70 && n<165);
    policy.home(86400,draw());
    assert(policy.command(86400,true,false,false,false)=='P');
}
