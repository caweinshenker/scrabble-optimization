// Branch over spelling domains of disjoint full lines, then complete every
// surviving assignment subject to every word on every turn.
#define PRUNE
#include "inner.cpp"
#include <array>
#include <chrono>
#include <limits>
using namespace std;
using I=long long;
const int level[]={0,1,2,3,4,5,8,10};
struct Candidate{int id,net;};
struct LongLine{
    Cells q;
    vector<Candidate> options;
};
struct Counts{
    I tested=0,pruned=0,shortage=0,tight=0,joins=0,fit=0,leaves=0,survived=0;
};
struct Branch:MoveSet{
    string tag;
    vector<LongLine> lines;
    vector<int> freeweights;
    int price[11]{},base=0;
    int limit,initial;
    int count[26]{},cost[26][2]{};
    char forced[N]{};
    Counts stats;
    string winner;
    I cap=0;
    bool capped=false;
    int net(int p,int a)const{return max(0,weight[p]*value[a]-price[value[a]]);}
    void prepare(){
        // Take all parallel 15-cell runs in the direction of greater total
        // exposure. The perpendicular runs remain mandatory in the inner search.
        int sum[2]={};
        for(auto&t:terms)if(t.q.size()==15)
            for(int p:t.q)sum[t.q[1]-t.q[0]==S]+=weight[p];
        int d=sum[1]>=sum[0]?S:1;
        bool taken[N]={};
        for(auto&t:terms)if(t.q.size()==15&&t.q[1]-t.q[0]==d){
            lines.push_back({t.q,{}});
            for(int p:t.q)taken[p]=true;
        }
        for(int p:filled)if(!taken[p])freeweights.push_back(weight[p]);
        sort(freeweights.rbegin(),freeweights.rend());
        // Integer dual prices. Rank guesses affect speed only; the full
        // bag price is always added back. A blank has price zero.
        const int k[]={0,54,18,13,7,2,1,0};
        for(int j=1;j<=7;++j){
            int a=level[j-1],b=level[j];
            int idx=min(int(freeweights.size())-1,k[j]);
            price[b]=price[a]+(b-a)*(idx<0?0:freeweights[idx]);
        }
        base=bonus;
        for(int a=0;a<26;++a)base+=stock[a]*price[value[a]];
        for(int w:freeweights){
            int best=0;for(int b:level)best=max(best,w*b-price[b]);
            base+=best;
        }
        for(auto& L:lines){
            string sig;
            for(auto&t:terms)if(t.q.size()<15){
                auto it=search(L.q.begin(),L.q.end(),t.q.begin(),t.q.end());
                if(it!=L.q.end()){sig+=char(it-L.q.begin());sig+=char(t.q.size());}
            }
            static thread_local unordered_map<string,vector<int>> saved;
            auto [it,fresh]=saved.try_emplace(sig);
            if(fresh)for(int i=0;i<int(words[15].size());++i){
                auto&w=words[15][i];bool ok=true;
                for(int j=0;j<int(sig.size());j+=2)if(!dict.count(w.substr(sig[j],sig[j+1]))){ok=false;break;}
                if(ok)it->second.push_back(i);
            }
            for(int id:it->second){
                auto&w=words[15][id];int sc=0;
                for(int i=0;i<15;i++)sc+=net(L.q[i],w[i]-65);
                L.options.push_back({id,sc});
            }
            sort(L.options.begin(),L.options.end(),[](auto a,auto b){return a.net!=b.net?a.net>b.net:a.id<b.id;});
        }
        sort(lines.begin(),lines.end(),[](const LongLine&a,const LongLine&b){
            return a.options.size()!=b.options.size()?a.options.size()<b.options.size():a.q[0]<b.q[0];});
    }
    // Refine at a complete long-line assignment. For each value threshold
    // choose the most profitable of zero, one or two optional blank exchanges.
    int tight_bound(){
        int left[11]={},pay[11]={},loss[11][2];
        for(auto &v:loss)v[0]=v[1]=10000;
        int sc=bonus,blanks=2;
        for(int a=0;a<26;++a){
            left[value[a]]+=max(0,stock[a]-count[a]);
            blanks-=max(0,count[a]-stock[a]);
        }
        int skip[26][2];
        for(auto&v:skip)v[0]=v[1]=10000;
        for(auto &L:lines)for(int p:L.q){
            int a=forced[p]-65;
            auto &v=skip[a];int w=weight[p];
            if(w<v[0])v[1]=v[0],v[0]=w;else v[1]=min(v[1],w);
        }
        bool removed[26][2]{};
        for(auto&L:lines)for(int p:L.q){
            int a=forced[p]-65;bool omit=false;
            for(int j=0;j<count[a]-stock[a];++j)
                if(!removed[a][j]&&skip[a][j]==weight[p]){removed[a][j]=true;omit=true;break;}
            if(omit)continue;
            sc+=weight[p]*value[a];
            for(int j=1;j<=7&&level[j]<=value[a];j++){
                auto &v=loss[j];int w=weight[p];
                if(w<v[0])v[1]=v[0],v[0]=w;else v[1]=min(v[1],w);
            }
        }
        int k=0,sum=0;
        for(int j=7;j>=1;--j){
            for(int z=0;z<left[level[j]];z++)sum+=freeweights[k++];
            int v=sum;
            for(int b=0;b<blanks&&k+b<int(freeweights.size());b++)
                v+=max(0,freeweights[k+b]-loss[j][b]);
            sc+=(level[j]-level[j-1])*v;
        }
        return sc;
    }
    void complete(){
        if(tight_bound()<limit){stats.tight++;return;}
        ++stats.leaves;
        Solver s;
        static_cast<MoveSet&>(s)=static_cast<MoveSet&>(*this);
        for(auto&L:lines)for(int p:L.q)s.domain[p]=1u<<(forced[p]-65);
        if(!s.propagate())return;
        ++stats.survived;
        s.budget=cap?max<I>(1,cap-stats.joins):numeric_limits<I>::max();
        s.cut=limit;s.keep=1;s.rate=0;s.build();s.dfs(0,s.score,s.debt);
        stats.joins+=s.st.steps;stats.fit+=s.st.done;
        if(!s.pool.empty()){
            auto [pts,data]=s.pool.top();limit=pts+1;winner=data.substr(data.find(' ')+1);
        }
        if(s.stopped)capped=true;
    }
    void visit(int i,int ub,int excess,int needed){
        if(capped)return;
        if(i==int(lines.size())){complete();return;}
        const auto&L=lines[i];
        int prev=L.options[0].net;
        for(int z=0;z<int(L.options.size());++z){
            if(capped)return;
            auto &c=L.options[z];int next=ub-prev+c.net;
            if(next-needed<limit){stats.pruned+=L.options.size()-z;break;}
            ++stats.tested;
            auto&w=words[15][c.id];
            int old[15][2],n=0,e=excess,diff=needed;
            for(int j=0;j<15;++j){
                int p=L.q[j],a=w[j]-65;
                forced[p]=w[j];
                int *b=cost[a],x=net(p,a);
                old[j][0]=b[0];old[j][1]=b[1];n++;
                int oldn=count[a]++-stock[a];
                if(oldn>=0&&++e>2)break;
                if(oldn>=1)diff-=b[0];
                if(x<b[0])b[1]=b[0],b[0]=x;else b[1]=min(b[1],x);
                if(oldn>=0)diff+=b[0];
                if(oldn>=1)diff+=b[1];
            }
            if(e>2)stats.shortage++;
            else if(next-diff>=limit)visit(i+1,next,e,diff);
            else stats.pruned++;
            while(n){
                --n;int a=w[n]-65;--count[a];cost[a][0]=old[n][0];cost[a][1]=old[n][1];
            }
        }
    }
    string solve(const string&input,int target,I maxsteps){
        istringstream row(input);
        row>>tag;
        if(input.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ .",input.find(' '))!=string::npos)
            throw runtime_error("Unexpected input");
        if(!parse(row)||filled.size()!=100)throw runtime_error("Bad geometry "+tag);
        for(int p:filled)if(domain[p]!=ALL)throw runtime_error("Letter locks are not allowed");
        limit=initial=target;cap=maxsteps;
        prepare();
        for(auto&v:cost)v[0]=v[1]=100000;
        int ub=base;
        ostringstream out;out<<tag<<" "<<lines.size()<<" ";
        bool impossible=false;
        for(auto&L:lines){
            out<<L.options.size()<<",";
            if(L.options.empty())impossible=true;else ub+=L.options.front().net;
        }
        if(lines.empty())out<<"-";
        if(!impossible)visit(0,ub,0,0);
        out<<" "<<(capped?"OPEN":"DONE")<<" "<<(winner.empty()?0:limit-1)<<" "<<stats.tested<<" "<<stats.pruned<<" "<<stats.shortage<<" "<<stats.tight<<" "<<stats.leaves<<" "<<stats.survived<<" "<<stats.joins<<" "<<stats.fit<<" "<<(winner.empty()?"-":winner);
        return out.str();
    }
};
int main(int argc,char**argv){
    if(argc<3){cerr<<"Usage: search WORDLIST MIN_SCORE [join_cap] <schedules\n";return 1;}
    init(argv[1]);int target=stoi(argv[2]);I cap=argc>3?stoll(argv[3]):0;
    vector<string> jobs;string line;
    while(getline(cin,line))if(line.size())jobs.push_back(line);
    cout<<"name long domains status best tried bound_prunes bag_prunes tight_prunes surviving propagated joins completions grid"<<endl;
    #pragma omp parallel for schedule(dynamic,1)
    for(int i=0;i<int(jobs.size());++i){
        Branch b;auto result=b.solve(jobs[i],target,cap);
        #pragma omp critical
        cout<<result<<endl;
    }
}
