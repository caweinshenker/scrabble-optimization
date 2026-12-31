// Construct upper bounds for every terminal word interval, including the
// scores of the entire formation history in that interval.
#include <bits/stdc++.h>
using namespace std;
#include "common.hpp"
struct Split{
    uint16_t fresh, n;
    uint32_t child[5]; // word index in the high bits and offset in the low four
};
vector<string> words;
unordered_map<string,int> ids;
vector<vector<Split>> splits;
void decompose(int pos,int k,int size,int idx[15][16],Split& s, vector<Split>& out){
    if(k>7)return;
    if(pos>=size){
        if(k)out.push_back(s);
        return;
    }
    // Either pos is new, or it starts an old run followed by one new cell (or end).
    s.fresh|=1<<pos;
    decompose(pos+1,k+1,size,idx,s,out);
    s.fresh^=1<<pos;
    for(int end=pos+1;end<=size;end++){
        if(!pos&&end==size)continue;
        int id=idx[pos][end];
        if(end>pos+1&&id<0)continue;
        if(end>pos+1){assert(s.n<5);s.child[s.n++]=(id<<4)|pos;}
        if(end<size)s.fresh|=1<<end;
        decompose(end+1,k+(end<size),size,idx,s,out);
        if(end<size)s.fresh^=1<<end;
        if(end>pos+1)--s.n;
    }
}
void precalc(int id){
    string w=words.at(id);
    int n=w.size(), idx[15][16];
    for(int i=0;i<n;++i)for(int j=i+1;j<=n;++j){
        auto it=ids.find(w.substr(i,j-i));
        idx[i][j]=(it==ids.end()?-1:it->second);
    }
    Split s{};
    decompose(0,0,n,idx,s,splits[id]);
}
int bbonus=50,fee=0;
void compute(int type,const string& dest){
    int r=physical(type);
    ofstream file(dest+"/"+to_string(type)+".dat",ios::binary);
    if(!file)throw runtime_error("output folder missing");
    vector<array<int16_t,15>> value(words.size());
    int mul[32768]={},lt[15]={},wt[15]={};
    for(int i=0;i<15;++i)tie(lt[i],wt[i])=prem(r,i);
    for(int mask=0;mask<32768;++mask){
        int m=1;
        for(int i=0;i<15;i++)if(mask>>i&1)m*=wt[i];
        mul[mask]=m;
    }
    long total=0;
    for(int id=0;id<(int)words.size();++id){
        const string& w=words[id];
        int n=w.size(), base=0,excess=0,counts[26]={};
        Record rec{};
        for(int i=0;i<n;i++){
            int a=w[i]-'A';
            base+=face[a];
            excess+=++counts[a]>bag[a];
            rec.ch[i]=a;
        }
        if(excess>2)continue;
        for(int x=0;x+n<=15;x++){
            int scores[28]={},letterBits=0,bonus[15]={};
            for(int i=0;i<n;i++)if(lt[x+i]>1){
                bonus[i]=(lt[x+i]-1)*face[rec.ch[i]];
                letterBits|=1<<i;
            }
            for(const Split& s:splits[id]){
                const int fresh=s.fresh, group=fresh<<x, m=mul[group];
                if(type==8&&m>9)continue;
                // In case 2 each corner is supplied by a horizontal 27x play.
                // Its vertical event has size one.
                if(type==9 && (group&16385) && (group&(group-1)))continue;
                if((type==9||type==10)&&m>3)continue;
                // The centre must be placed on the opening play.
                if(r==7 && (group&128) && fresh!=(1<<n)-1)continue;
                int raw=base;
                for(int b=letterBits&fresh;b;b&=b-1)raw+=bonus[__builtin_ctz(b)];
                int size=__builtin_popcount(fresh);
                int sc=max(1,raw*m+bbonus*(size==7)-fee*(size>=2?size:0));
                for(int j=0;j<s.n;j++){
                    uint32_t h=s.child[j];
                    int part=value[h>>4][x+(h&15)];
                    if(!part){sc=0;break;}
                    sc+=part;
                }
                scores[m]=max(scores[m],sc);
            }
            // Larger final multipliers guarantee larger deductions for zero-value blanks.
            // A smaller multiplier with at least the same score therefore dominates.
            int best=0;
            for(int m:{1,2,3,4,9,27})if(scores[m]>best || (m==27&&scores[m]>0)){
                best=max(scores[m],best);rec.lo=x;rec.end=x+n;rec.mult=m;rec.value=scores[m];
                file.write((char*)&rec,sizeof rec);total++;
            }
            // Zero means no feasible previous history of a nonsingleton run.
            value[id][x]=best;
        }
    }
    file.close();
    if(!file)throw runtime_error("record write failed");
    #pragma omp critical
    cerr<<"type "<<type<<" records "<<total<<"\n";
}
int main(int argc,char**argv){
    if(argc<3)return 1;
    if(argc>3)bbonus=stoi(argv[3]);
    if(argc>4)fee=stoi(argv[4]);
    if(bbonus<0||bbonus>50||fee<0||fee>100)return 1;
    ifstream dict(argv[1]);string w;
    while(dict>>w){
        if(w.size()<2||w.size()>15||w.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=string::npos)return 2;
        words.push_back(w);
    }
    stable_sort(words.begin(),words.end(),[](auto&a,auto&b){return a.size()<b.size();});
    for(int id=0;id<(int)words.size();++id)ids.emplace(words[id],id);
    if(words.empty())return 3;
    splits.resize(words.size());
    #pragma omp parallel for schedule(dynamic,256)
    for(int id=0;id<(int)words.size();++id)precalc(id);
    long num=0;for(auto&v:splits)num+=v.size();
    cerr<<words.size()<<" words, "<<num<<" decompositions\n";
    #pragma omp parallel for schedule(dynamic)
    for(int t=0;t<11;t++)compute(t,argv[2]);
}
