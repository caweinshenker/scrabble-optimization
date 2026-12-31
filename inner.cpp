// Assign words to a partly fixed sequence of placements. Each job describes
// which squares arrive together. All dictionary constraints refer to the
// board on that turn, including any short-lived crosswords.
#include <cstdint>
#include <algorithm>
#include <bit>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
constexpr int S=17,N=289;
using Mask=uint32_t;
constexpr Mask ALL=(1u<<26)-1;
const int value[]={1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
const int stock[]={9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
int lm[N],wm[N];
vector<string> words[16];
unordered_set<string> dict;
void init(const string& file){
    ifstream in(file);string w;
    while(in>>w)if(w.size()>=2&&w.size()<=15){
        if(w.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=string::npos)throw runtime_error("Expected uppercase A-Z");
        words[w.size()].push_back(w);
    }
    for(auto &vec:words)for(auto &str:vec)dict.insert(str);
    if(words[15].empty())throw runtime_error("word list");
    for(int r=1;r<=15;r++)for(int c=1;c<=15;c++){
        int a=min(r-1,15-r),b=min(c-1,15-c),p=r*S+c;
        if(a>b)swap(a,b);
        wm[p]=a==0&&(b==0||b==7)?3:a==b&&((a>=1&&a<=4)||a==7)?2:1;
        lm[p]=(a==1||a==5)&&b==5?3:(a==0&&b==3)||(a==2&&b==6)||(a==3&&b==7)||(a==6&&b==6)?2:1;
    }
}
using Cells=vector<int>;
struct Term{Cells q;vector<int> options;};
struct MoveSet{
    vector<Cells> moves;
    vector<Term> terms;
    int weight[N]{},at[N]{},bonus=0;
    Cells filled;
    Mask domain[N]{};
    bool parse(istringstream &ss){
        string row;
        while(ss>>row){
            Cells f;
            for(int i=0;i<int(row.size());i+=3){
                if(i+2>=int(row.size())||row[i]<'A'||row[i]>'O'||row[i+1]<'A'||row[i+1]>'O'||
                   (row[i+2]!='.'&&(row[i+2]<'A'||row[i+2]>'Z')))return false;
                int p=(row[i]-64)*S+row[i+1]-64;
                if(p<0||p>=N||!lm[p]||at[p])return false;
                f.push_back(p);
                domain[p]=row[i+2]=='.'?ALL:1u<<(row[i+2]-65);
            }
            int n=f.size();if(!n||n>7)return false;
            sort(f.begin(),f.end());
            if(adjacent_find(f.begin(),f.end())!=f.end())return false;
            int d=f[0]/S==f.back()/S?1:S;
            bool touch=false;
            for(int p:f){
                if(d==S&&p%S!=f[0]%S)return false;
                if(moves.empty())touch|=p==144;
                else for(int x:{1,-1,S,-S})touch|=at[p+x]>0;
            }
            if(!touch||(moves.empty()&&n<2))return false;
            moves.push_back(f);bonus+=50*(n==7);
            for(int p:f){at[p]=moves.size();filled.push_back(p);}
            for(int p=f[0];p<=f.back();p+=d)if(!at[p])return false;
            auto line=[&](int p,int step){
                while(at[p-step])p-=step;
                if(!at[p+step])return;
                Term t;int m=1;
                for(;at[p];p+=step){
                    t.q.push_back(p);if(at[p]==(int)moves.size())m*=wm[p];
                }
                for(int q:t.q)weight[q]+=m*(at[q]==(int)moves.size()?lm[q]:1);
                terms.push_back(move(t));
            };
            line(f[0],d);for(int p:f)line(p,S+1-d);
        }
        return filled.size()<=100&&filled.size()>0;
    }
    bool propagate(){
        // Reduce overlapping histories: flag any shorter required word in a longer run.
        vector<vector<pair<int,int>>> contained(terms.size());
        vector<int> redundant(terms.size());
        for(int i=0;i<(int)terms.size();i++)for(int j=0;j<(int)terms.size();j++){
            auto&a=terms[i].q;auto&b=terms[j].q;
            if(a.size()<=b.size())continue;
            auto it=search(a.begin(),a.end(),b.begin(),b.end());
            if(it!=a.end())contained[i].push_back({int(it-a.begin()),int(b.size())}),redundant[j]=1;
        }
        // Generalized arc consistency for all scored words.
        bool changed=true,first=true;
        while(changed){
            changed=false;
            int avail[26];copy(stock,stock+26,avail);
            for(int p:filled)if(has_single_bit(domain[p]))--avail[countr_zero(domain[p])];
            int debt=0;Mask left=0;
            for(int a=0;a<26;a++)if(avail[a]>0)left|=1u<<a;else debt-=avail[a];
            if(debt>2)return false;
            if(debt==2)for(int p:filled)if(!has_single_bit(domain[p])){
                if(domain[p]&~left)changed=true;
                if(!(domain[p]&=left))return false;
            }
            for(int ix=0;ix<(int)terms.size();++ix){
                auto &t=terms[ix];if(redundant[ix])continue;
                int n=t.q.size();auto& W=words[n];
                if(first){t.options.resize(W.size());iota(t.options.begin(),t.options.end(),0);}
                Mask pos[15]{};
                int k=0;
                for(int id:t.options){
                    auto &w=W[id];bool ok=true;
                    for(int i=0;i<n;i++)if(!(domain[t.q[i]]>>(w[i]-65)&1)){ok=false;break;}
                    if(ok){
                        int z=debt,a[15],r=0;
                        for(int i=0;i<n;i++)if(!has_single_bit(domain[t.q[i]])){
                            a[r++]=w[i]-65;
                            if(--avail[w[i]-65]<0)z++;
                        }
                        while(r)++avail[a[--r]];
                        if(z>2)continue;
                        if(first)for(auto [x,y]:contained[ix])if(!dict.count(w.substr(x,y))){ok=false;break;}
                        if(!ok)continue;
                        t.options[k++]=id;for(int i=0;i<n;i++)pos[i]|=1u<<(w[i]-65);}
                }
                t.options.resize(k);
                if(!k)return false;
                for(int i=0;i<n;i++){
                    auto &m=domain[t.q[i]];
                    if(m!=pos[i])m=pos[i],changed=true;
                }
            }
            first=false;
        }
        return true;
    }
};
struct Option{char ch[15];int score;};
struct Group{
    Cells old,fresh;
    unordered_map<string,vector<Option>> table;
};
struct Stat{
    long long tried=0,steps=0,done=0,saved=0,passed=0,capped=0;
};
struct Solver: MoveSet {
    string tag;
    Stat st;
    vector<Group> groups;
    int count[26]{},debt=0,score=0;
    char grid[N]{};
    long long budget; int cut,rate;
    bool stopped=false;
    priority_queue<pair<int,string>,vector<pair<int,string>>,greater<pair<int,string>>> pool;
    int keep;
    vector<int> bound;
    bool viable(int upper)const{
        return upper+rate*int(100-filled.size())>=cut&&
          (pool.size()<keep||upper>pool.top().first);
    }
    void build(){
        score=bonus;
        for(int p:filled)if(has_single_bit(domain[p])){
            int a=countr_zero(domain[p]);grid[p]='A'+a;
            score+=value[a]*weight[p];debt+=++count[a]>stock[a];
        }
        vector<int> done(terms.size());
        bool used[N]{};
        for(int p:filled)used[p]=grid[p];
        while(true){
            double best=1e30;int who=-1;
            for(int i=0;i<(int)terms.size();i++)if(!done[i]){
                int n=0;double fan=terms[i].options.size();
                for(int p:terms[i].q){
                    if(!used[p])n++;
                    else fan/=popcount(domain[p]);
                }
                if(terms[i].options.empty())continue;
                double price=n==0?0:pow(max(1.,fan),1./(n+0.1));
                if(n&&fan<=1)price=.5;
                if(price<best)who=i,best=price;
            }
            if(who<0)break;
            done[who]=1;
            auto &t=terms[who];
            Group g;
            for(int p:t.q)if(!has_single_bit(domain[p])){
                if(used[p])g.old.push_back(p);
                else g.fresh.push_back(p);
            }
            if(g.old.empty()&&g.fresh.empty())continue;
            for(int i:t.options){
                Option op{};auto &w=words[t.q.size()][i];
                string key;int k=0;
                for(int j=0;j<(int)t.q.size();j++){
                    int p=t.q[j];
                    if(has_single_bit(domain[p]))continue;
                    if(used[p])key+=w[j];
                    else {op.ch[k++]=w[j];op.score+=weight[p]*value[w[j]-65];}
                }
                g.table[key].push_back(op);
            }
            for(int p:g.fresh)used[p]=true;
            for(auto&[k,v]:g.table)sort(v.begin(),v.end(),[](const Option&x,const Option&y){return x.score>y.score;});
            groups.push_back(move(g));
        }
        // Ignoring tile competition and blank discounts overestimates the
        // remaining prefix score. Options inside each key are descending.
        bound.resize(groups.size()+1);
        for(int i=int(groups.size())-1;i>=0;--i){
            int mx=0;
            for(auto &[k,v]:groups[i].table)mx=max(mx,v[0].score);
            bound[i]=bound[i+1]+mx;
        }
    }
    void accept(int score){
        st.done++;
        int spare=100-filled.size();
        if(score+rate*spare<cut||(pool.size()>=keep&&score<=pool.top().first))return;
        int blanks[2]{},nb=0;
        for(int a=0;a<26;a++)if(count[a]>stock[a]){
            int x=0,y=0;
            for(int p:filled)if(grid[p]==65+a){
                if(!x||weight[p]<weight[x])y=x,x=p;
                else if(!y||weight[p]<weight[y])y=p;
            }
            score-=value[a]*weight[x];blanks[nb++]=x;
            if(count[a]-stock[a]==2)score-=value[a]*weight[y],blanks[nb++]=y;
        }
        if(score+rate*spare<cut||(pool.size()>=keep&&score<=pool.top().first))return;
        string bag,board;
        for(int a=0;a<26;a++)if(count[a]<stock[a])bag.append(stock[a]-count[a],65+a);
        bag.append(2-nb,'?');if(bag.empty())bag="-";
        for(int r=1;r<=15;r++)for(int c=1;c<=15;c++){
            int p=r*S+c;
            board+=!grid[p]?'.':grid[p]+32*(p==blanks[0]||p==blanks[1]);
        }
        pool.emplace(score,bag+" "+board);if(pool.size()>keep)pool.pop();
    }
    void dfs(int depth,int sc,int exc){
        if(depth==(int)groups.size()){accept(sc);return;}
        if(st.steps>=budget){stopped=true;return;}
        auto&g=groups[depth];
        string key;for(int p:g.old)key+=grid[p];
        auto it=g.table.find(key);if(it==g.table.end())return;
        int n=g.fresh.size();
        if(!n){dfs(depth+1,sc,exc);return;}
        for(auto &opt:it->second){
#ifdef PRUNE
            if(!viable(sc+opt.score+bound[depth+1]))break;
#endif
            if(++st.steps>budget){stopped=true;return;}
            int cnt=0,b=exc;
            for(;cnt<n;cnt++){
                int p=g.fresh[cnt],a=opt.ch[cnt]-65;
                grid[p]=a+65;
                b+=++count[a]>stock[a];
                if(b>2){cnt++;break;}
            }
            if(b<=2)dfs(depth+1,sc+opt.score,b);
            for(int j=0;j<cnt;j++){int p=g.fresh[j];count[grid[p]-65]--;grid[p]=0;}
            if(stopped)return;
        }
    }
    void run(string job){
        istringstream ss(job);
        ss>>tag>>budget>>keep>>cut>>rate;
        st.tried++;
        if(!parse(ss)||!propagate())return;
        st.passed++;
        build();dfs(0,score,debt);st.capped+=stopped;
        st.saved=pool.size();
        ostringstream sb;
        while(!pool.empty()){sb<<pool.top().first<<" "<<100-filled.size()<<" "<<pool.top().second<<" "<<tag<<"\n";pool.pop();}
        #pragma omp critical
        {cout<<sb.str();if(stopped)cerr<<"Capped "<<tag<<"\n";}
    }
};
