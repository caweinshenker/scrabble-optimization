// Direct certificate verifier for the paper. All internal prices are in 0.001 points.
// Compile with C++20. OpenMP is optional and parallelizes words of equal length.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
using Money = int64_t;
constexpr int S=1000;
constexpr int face[]={1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0};
constexpr int bag[]={9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2};
constexpr int factors[]={1,2,3,4,9,27};
void require(bool b, const char* msg){ if(!b) throw runtime_error(msg); }

// Same premium pattern and history restrictions imply the same unpriced
// recurrence. No symmetry of spelling or local price is presumed.
struct Family{ int number, cap; bool singleton_corners; };
constexpr Family family[]={
    {1,27,false}, {2,4,false}, {3,4,false}, {4,4,false},
    {5,4,false}, {6,1,false}, {7,1,false}, {8,9,false},
    {1,9,false}, {1,3,true}, {8,3,false}
};
int category(int k, int line){
    bool col=line>=15;
    int i=line%15;
    if(i==7) return col && k>0 ? 10 : 7;
    if(i!=0 && i!=14) return min(i,14-i);
    if(col) return k==2 ? 9 : 8;
    return (k==2 || (k==1 && i==0)) ? 0 : 8;
}
int letter[11][15], mult[11][1<<15];
void premiums(){
    for(int t=0;t<11;t++){
        int r=family[t].number;
        for(int c=1;c<=15;c++){
            bool tl=(r==2&&(c==6||c==10))||(r==6&&(c==2||c==6||c==10||c==14));
            bool dl=((r==1||r==8)&&(c==4||c==12))||(r==3&&(c==7||c==9))||
                    (r==4&&(c==1||c==8||c==15))||(r==7&&(c==3||c==7||c==9||c==13));
            letter[t][c-1]=tl?3:dl?2:1;
        }
        for(int m=0;m<(1<<15);++m){
            int z=1;
            for(int c=1;c<=15;++c)if(m&(1<<(c-1))){
                if(r==1&&(c==1||c==8||c==15)) z*=3;
                if(r==8&&(c==1||c==15)) z*=3;
                if((r==8&&c==8)||(r>=2&&r<=5&&(c==r||c==16-r))) z*=2;
            }
            mult[t][m]=z;
        }
    }
}
struct Line{
    int price[15][27], cost[28][15][26];
    Money best[15][16]{};  // negative entries can be replaced by zero
    void load(istream& in,int t){
        for(int i=0;i<15;++i){
            for(int& q:price[i]){
                require(bool(in>>q)&&q>=-1000000&&q<=1000000,"local price range");
                if(t!=0) best[i][i+1]=max(best[i][i+1],-Money(q));
            }
            for(int m:factors)for(int a=0;a<26;a++)
                cost[m][i][a]=min(price[i][a],price[i][26]+S*m*face[a]);
        }
    }
    Money maximize()const{
        Money d[16]{};
        for(int y=1;y<=15;++y){
            d[y]=d[y-1];
            for(int x=0;x<y;++x) d[y]=max(d[y],d[max(x-1,0)]+best[x][y]);
        }
        return d[15];
    }
};
struct Certificate{
    Line lines[30];
    Money budget=0;
    void read(istream& in,int k);
} cert[3];
vector<Line*> targets[11];
void Certificate::read(istream& in,int k){
    int fee, b[27];
    require(bool(in>>fee)&&fee==5,"expected fee of five");
    for(int a=0;a<27;a++){
        require(bool(in>>b[a])&&b[a]>=0&&b[a]<=1000000,"bag price range");
        budget+=Money(bag[a])*b[a];
    }
    for(int l=0;l<30;l++){
        int t=category(k,l);
        lines[l].load(in,t);
        targets[t].push_back(&lines[l]);
    }
    for(int r=0;r<15;r++)for(int c=0;c<15;c++)for(int a=0;a<27;a++){
        int q=lines[15+c].price[r][a];
        require(lines[r].price[c][a]+q<=b[a],"uncovered price");
        if(k==1 && (r==0||r==14))
            require(lines[14-r].price[c][a]+q<=b[a],"uncovered row swap");
    }
}

// Intervals are zero-based and half open. Old singletons have history zero.
// There are at most five nonsingleton runs in 15 positions with separating gaps.
struct Pattern{
    unsigned mask;
    int n;
    pair<int,int> old[5];
};
vector<Pattern> patterns[16];
void init_patterns(){
    for(int n=2;n<=15;n++)for(unsigned mask=1;mask<(1u<<n);mask++){
        if(popcount(mask)>7) continue;
        Pattern p{mask,0,{}};
        for(int i=0;i<n;){
            if(mask&(1u<<i)){i++;continue;}
            int j=i+1;
            while(j<n&&!(mask&(1u<<j))) j++;
            if(j>i+1){
                require(p.n<5,"too many old runs");
                p.old[p.n++]={i,j};
            }
            i=j;
        }
        patterns[n].push_back(p);
    }
}
struct History{int v[11][15]{};}; // zero means impossible for length >= 2
struct Split{
    unsigned mask;
    int n;
    pair<const History*,int> child[5];
};
vector<History> hist;
vector<string> words;
unordered_map<string,int> ids;
void process(int id){
    const string&w=words[id];
    int n=w.size(),sum=0,excess=0,cnt[26]{};
    const History* sub[15][16]{};
    const auto& lookup=ids;
    for(int i=0;i<n;i++){
        int a=w[i]-65;
        sum+=face[a]; excess+=++cnt[a]>bag[a];
        for(int j=i+2;j<=n;j++)
            if(auto p=lookup.find(w.substr(i,j-i));p!=lookup.end()) sub[i][j]=&hist[p->second];
    }
    if(excess>2)return;
    vector<Split> splits;
    for(const auto &p:patterns[n]){
        Split q{p.mask,p.n,{}};
        bool ok=true;
        for(int k=0;k<p.n;k++){
            auto[i,j]=p.old[k];
            if(!sub[i][j]){ok=false;break;}
            q.child[k]={sub[i][j],i};
        }
        if(ok)splits.push_back(q);
    }
    for(int t=0;t<11;t++){
        auto& pool=targets[t];
        Money local[15][12]{};  // at most 4 lines per case in any family
        for(int x=0;x+n<=15;x++){
            int scores[28]{},extra[15]{};
            unsigned special=0;
            for(int j=0;j<n;j++)if(letter[t][x+j]>1){
                extra[j]=face[w[j]-65]*(letter[t][x+j]-1);
                special|=1u<<j;
            }
            for(const auto &q:splits){
                unsigned fresh=q.mask<<x;
                int m=mult[t][fresh],k=popcount(fresh);
                if(m>family[t].cap) continue;
                if(family[t].singleton_corners&&(fresh&16385)&&k>1) continue;
                if(family[t].number==8&&(fresh&128)&&k!=n) continue;
                int pts=sum;
                for(unsigned b=q.mask&special;b;b&=b-1)pts+=extra[countr_zero(b)];
                int val=max(1,m*pts+50*(k==7)-(k>1?5*k:0));
                for(int j=0;j<q.n;j++){
                    auto [h,off]=q.child[j];
                    int part=h->v[t][x+off];
                    if(!part){val=0;break;}
                    val+=part;
                }
                scores[m]=max(scores[m],val);
            }
            for(int m:factors)if(scores[m]){
                hist[id].v[t][x]=max(hist[id].v[t][x],scores[m]);
                if(t==0&&m!=27)continue; // applies to the final word only
                for(size_t j=0;j<pool.size();j++){
                    Money net=Money(S)*scores[m];
                    for(int i=0;i<n;i++)net-=pool[j]->cost[m][x+i][w[i]-65];
                    local[x][j]=max(local[x][j],net);
                }
            }
        }
        #pragma omp critical
        {
            for(size_t j=0;j<pool.size();j++)for(int x=0;x+n<=15;++x){
                auto& v=pool[j]->best[x][x+n];
                v=max(v,local[x][j]);
            }
        }
    }
}
int main(int argc,char**argv){
    require(argc==3,"expected normalized dictionary and price file");
    ifstream d(argv[1]),p(argv[2]);string w;
    while(d>>w){
        require(w.size()>=2&&w.size()<=15&&w.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")==string::npos,"bad word");
        words.push_back(w);
    }
    require(words.size()==280887,"word count");
    sort(words.begin(),words.end(),[](const auto&a,const auto&b){return a.size()<b.size();});
    for(int i=0;i<int(words.size());++i)ids.emplace(words[i],i);
    require(ids.size()==words.size(),"duplicate word");
    init_patterns(); premiums();
    int count;
    require(bool(p>>count)&&count==3,"expected three tables");
    for(int k=0;k<3;k++)cert[k].read(p,k);
    require(!(p>>w),"trailing data");
    for(auto& pool:targets)require(pool.size()<=12,"pool size");
    hist.resize(words.size());
    int start=0;
    for(int n=2;n<=15;n++){
        int stop=start;
        while(stop<int(words.size())&&int(words[stop].size())==n)++stop;
        #pragma omp parallel for schedule(dynamic,32)
        for(int i=start;i<stop;i++)process(i);
        start=stop;
    }
    Money answer=0;
    for(int k=0;k<3;++k){
        Money total=0;
        cout<<"case "<<k<<" | lines";
        for(const auto& l:cert[k].lines){ Money q=l.maximize(); total+=q; cout<<" "<<q; }
        Money v=cert[k].budget+total+500*S;
        cout<<"\nbag "<<cert[k].budget<<" | line sum "<<total<<" | reserve 500000 | total "<<v<<" / 1000\n";
        answer=max(answer,v/S);
    }
    cout<<"integer upper bound "<<answer<<'\n';
}
