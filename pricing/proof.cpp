// Independent integer verifier. Reads a normalized dictionary and multiple
// arrays of integer prices. No LP solver, pre-generated history tables,
// or floating point arithmetic are used.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <stdexcept>
using namespace std;
constexpr int S=1000;
constexpr int MAXBOOK=10;
int books;
bool trace_pairs=false;
int target=5000;
constexpr int face[]={1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0};
constexpr int bag[]={9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2};
void require(bool cond,const string& why){if(!cond)throw runtime_error(why);}
struct Category{
    int line;          // One-based board position for this row or column
    int maxMult;
    bool singleEnds;
};
// Centre, edges and distinct interior lines. Reflections here identify
// premium patterns only. No word is ever reversed.
const Category kind[]={{1,27,0},{2,4,0},{3,4,0},{4,4,0},{5,4,0},{6,1,0},{7,1,0},{8,9,0},{1,9,0},{1,3,1},{8,3,0}};
const int special[3][6]={{8,8,7,8,8,7},{0,8,7,8,8,10},{0,0,7,9,9,10}};
int idx(int p){return p==0?0:p==14?1:p==7?2:2+min(p,14-p);}
struct Line {
    int price[15][27], best[15][16]{},type;
    bool only27;
    int cost[28][15][27]{};
    int calculate()const{
        // best[x][y] uses [x,y). Separate consecutive runs by an empty square.
        int v[16]={};
        for(int y=1;y<=15;y++){
            v[y]=v[y-1];
            for(int x=0;x<y;x++)v[y]=max(v[y],v[max(x-1,0)]+best[x][y]);
        }
        return v[15];
    }
    void init(int t){
        type=t;only27=(t==0);
        for(int x=0;x<15;x++)for(int a=0;a<27;a++){
            if(!only27)best[x][x+1]=max(best[x][x+1],-price[x][a]);
            for(int m:{1,2,3,4,9,27})cost[m][x][a]=min(price[x][a],price[x][26]+S*m*face[a]);
        }
    }
};
struct Certificate{
    Line lines[18];
    long long budget=0;
    int fee;
    int b[27]{};
    void read(int c,istream& in){
        in>>fee;
        require(fee>=0&&fee<=100,"bad fee");
        for(int a=0;a<27;a++){
            in>>b[a];require(b[a]>=0&&b[a]<=10000000,"invalid bag price");
            budget+=bag[a]*b[a];
        }
        for(int l=0;l<18;l++){
            auto &r=lines[l];
            for(auto&row:r.price)for(int&k:row){
                in>>k;require(in.good()&&k>=-10000000&&k<=10000000,"invalid price");
            }
            int i=l%9;
            r.init(i<3?special[c][i+3*(l/9)]:i-2);
        }
        for(int i=0;i<15;i++)for(int j=0;j<15;j++)for(int a=0;a<27;a++){
            int col=lines[9+idx(j)].price[i][a];
            require(lines[idx(i)].price[j][a]+col<=b[a],"uncovered crossing price");
            if(c==1&&(i==0||i==14))require(col==lines[9+idx(j)].price[14-i][a],"edge swap invalid");
        }
    }
    long long bound(int c)const{
        long long linesum=0;
        for(int l=0;l<18;l++)linesum+=(l%9<3?1:2)*lines[l].calculate();
        long long result=budget+linesum+100*fee*S;
        cout<<c<<" x27 | bag "<<budget<<" | lines "<<linesum<<" | fee reserve "<<100*fee*S<<" | "<<result<<"/1000 -> "<<result/S<<"\n";
        return result/S;
    }
} cert[MAXBOOK];
// A special row must contain a word supplied by an x27 play. Keep each
// spelling. Across the perpendicular direction, require identical endpoint
// letters on all 15 lines, charging the entire tile price on the special row.
constexpr int impossible=-1000000000;
struct Cross {
    int left[16][26],right[15][26],through[26][26];
    int lo[16][26],hi[15][26],one[26],last[26];
    int pairBest[26][26], wantL[26][26],wantR[26][26],wantBoth[26][26];
    Cross(){
        for(auto& r:left)fill(r,r+26,impossible);
        for(auto& r:right)fill(r,r+26,impossible);
        for(auto& r:through)fill(r,r+26,impossible);
        for(auto& r:lo)fill(r,r+26,impossible);
        for(auto& r:hi)fill(r,r+26,impossible);
        for(int a=0;a<26;a++)left[1][a]=right[14][a]=lo[1][a]=hi[14][a]=0;
    }
    void update(int x,int y,int a,int b,int net,int first,int final){
        if(!x)lo[y][a]=max(lo[y][a],net+first);
        if(y==15)hi[x][b]=max(hi[x][b],net+final);
        if(!x&&y==15)through[a][b]=max(through[a][b],net+first+final);
        else if(!x)left[y][a]=max(left[y][a],net+first);
        else if(y==15)right[x][b]=max(right[x][b],net+final);
    }
    void build(Line& l){
        // dp[i][j] is the optimum over optional separated runs in [i,j).
        int dp[17][17]{};
        for(int i=14;i>=0;--i)for(int j=i+1;j<=15;++j){
            dp[i][j]=dp[i+1][j];
            for(int k=i+1;k<=j;k++)dp[i][j]=max(dp[i][j],l.best[i][k]+dp[k+1][j]);
        }
        for(int a=0;a<26;a++){
            one[a]=last[a]=impossible;
            for(int i=1;i<=15;i++)one[a]=max(one[a],lo[i][a]+dp[i+1][15]);
            for(int i=0;i<15;i++)last[a]=max(last[a],hi[i][a]+dp[0][max(i-1,0)]);
            for(int b=0;b<26;b++){
                int v=through[a][b],l=v,r=v,lr=v;
                for(int y=1;y<=13;++y)for(int x=y+1;x<15;++x)
                {
                    int pts=left[y][a]+right[x][b]+dp[y+1][x-1];
                    v=max(v,pts);
                    if(y>1)l=max(l,pts);
                    if(x<14)r=max(r,pts);
                    if(y>1&&x<14)lr=max(lr,pts);
                }
                wantL[a][b]=min(1000000,v-l);
                wantR[a][b]=min(1000000,v-r);
                wantBoth[a][b]=min(1000000,v-lr);
                pairBest[a][b]=v;
            }
        }
    }
} crossing[MAXBOOK][9];
#ifdef _OPENMP
#include <omp.h>
int thread_id(){return omp_get_thread_num();}
#else
int thread_id(){return 0;}
#endif
struct Storage{Cross row[MAXBOOK][9];};
vector<Storage> temp;
struct Edge{
    string word;
    int raw,net;
    vector<pair<unsigned,int>> configs;
    // Each old run was linked to the centre before this x27 turn.
    // It therefore requires a neighbour on the adjacent inner strip.
    int loss(const int penalty[15])const{
        int result=100000000;
        for(auto [fresh,score]:configs){
            int d=(raw-score)*S;
            for(int x=0;x<15;){
                if(fresh>>x&1u){x++;continue;}
                int smallest=penalty[x];
                while(x<15 && !(fresh>>x&1u))smallest=min(smallest,penalty[x++]);
                d+=smallest;
            }
            result=min(result,d);
        }
        return result;
    }
    array<unsigned char,26> n{};
    Edge(const string& w,int r):word(w),raw(r),net(0){
        for(char c:w)++n[c-65];
    }
};
vector<Edge> specials;
int support_charge(int c,const Edge& u,const Edge& v){
    int l[15],r[15],p[15],q[15];
    for(int i=0;i<15;i++){
        int a=u.word[i]-65,b=v.word[i]-65;
        auto &cr=crossing[c][idx(i)];
        l[i]=p[i]=cr.wantL[a][b];
        r[i]=q[i]=cr.wantR[a][b];
        int joint=cr.wantBoth[a][b];
        // Allocate a lower bound on the common loss to the two
        // sides. The charges must also hold when only one is used.
        if(l[i]+r[i]>joint){
            int cap=joint/2;
            l[i]=min(l[i],cap);
            r[i]=min(r[i],joint-l[i]);
            l[i]=min(p[i],joint-r[i]);
        }
    }
    return max({u.loss(l)+v.loss(r),u.loss(p),v.loss(q)});
}
long long join_edges(int c){
    long long reserve[MAXBOOK]{},before=0,after=0;
    if(c==2)for(int k=3;k<books;k++){
        auto& extra=cert[k];
        reserve[k]=extra.budget+100*extra.fee*S;
        for(int l=2;l<9;l++)reserve[k]+=(l<3?1:2)*extra.lines[l].calculate();
        for(int i=0;i<9;i++)crossing[k][i].build(extra.lines[9+i]);
    }

    auto& book=cert[c];
    for(int t=0;t<9;t++)crossing[c][t].build(book.lines[9+t]);
    long long base=book.budget+100*book.fee*S;
    for(int l=c;l<9;l++)base+=(l<3?1:2)*book.lines[l].calculate();
    int delta[26]{};
    for(int a=0;a<26;a++)delta[a]=book.b[a]-book.b[26]-27*S*face[a];
    for(auto&e:specials){
        e.net=e.raw*S;
        for(char v:e.word)e.net-=book.b[v-65];
    }
    // A mandatory blank changes the charged price and loses at least
    // 27 times the face value. For spare blanks take the two best gains.
    auto adjust=[&](const Edge&u,const Edge*v){
        int debt=0,change=0,big=0,second=0;
        for(int a=0;a<26;a++){
            int n=u.n[a]+(v?v->n[a]:0);
            int extra=max(0,n-bag[a]);
            debt+=extra;
            if(debt>2)return impossible;
            change+=extra*delta[a];
            for(int k=0;k<min(2,n-extra);k++)
                if(delta[a]>big)second=big,big=delta[a];else second=max(second,delta[a]);
        }
        return change+(debt<2?big:0)+(debt==0?second:0);
    };
    long long branches=0,live=0,expanded=0,profit=-1000000000000LL;
    string best;
    if(c==1){
        for(auto &u:specials)for(int side=0;side<2;side++){
            ++branches;
            int fix=adjust(u,nullptr);
            if(fix==impossible)continue;
            long long z=u.net+fix;
            for(int i=0;i<15;++i){
                auto& cross=crossing[c][idx(i)];
                z+=(side?cross.last:cross.one)[u.word[i]-65];
            }
            if(z>profit)profit=z,best=u.word;
            live+=base+z>=4084*S;
        }
    }else{
        // Visit promising pairs first. Screening at 4084 separately
        // counts how many ordered spellings pass the cheaper bound.
        sort(specials.begin(),specials.end(),[](auto& x,auto& y){
            return x.net!=y.net?x.net>y.net:x.word<y.word;
        });
        for(auto&u:specials)for(auto&v:specials){
            ++branches;
            int fix=adjust(u,&v);
            if(fix==impossible)continue;
            long long z=u.net+v.net+fix;
            for(int i=0;i<15;i++)z+=crossing[c][idx(i)].pairBest[u.word[i]-65][v.word[i]-65];
            live+=base+z>=4084*S;
            if(z<=profit && z+base<target*S)continue;
            ++expanded;
            z-=support_charge(c,u,v);
            long long firstEstimate=base+z;
            if(firstEstimate>=target*S)++before;
            for(int k=3;k<books && (z>profit || base+z>=target*S);++k){
                auto& extra=cert[k];
                long long projected=reserve[k]+S*(u.raw+v.raw);
                for(int i=0;i<15;i++){
                    int a=u.word[i]-65,b=v.word[i]-65;
                    projected+=crossing[k][idx(i)].pairBest[a][b];
                    for(int ch:{a,b})projected-=min(extra.b[ch],extra.b[26]+27*S*face[ch]);
                }
                projected-=support_charge(k,u,v);
                z=min(z,projected-base);
            }
            if(trace_pairs && firstEstimate>=target*S)
                cerr<<u.word<<" "<<v.word<<" "<<firstEstimate<<" "<<base+z<<"\n";
            if(base+z>=target*S)++after;
            if(z>profit)profit=z,best=u.word+" "+v.word;
        }
    }
    if(c==2)cout<<target<<"-point candidates before / after extra tables: "<<before<<" / "<<after<<"\n";
    cout<<c<<" x27 | "<<branches<<" ordered choices | "<<live<<" pass first cutoff | "<<expanded<<" support tests | max relaxation at "<<best<<" | "<<base+profit<<"/1000 -> "<<(base+profit)/S<<"\n";
    return (base+profit)/S;
}

struct Pattern{
    unsigned mask;
    int n;
    pair<int,int> before[5];
};
vector<Pattern> patterns[16];
void init_patterns(){
    for(int n=2;n<=15;n++)for(unsigned mask=1;mask<(1u<<n);mask++){
        if(popcount(mask)>7)continue;
        Pattern p{mask,0,{}};
        for(int i=0;i<n;){
            if(mask&(1u<<i)){i++;continue;}
            int j=i+1;
            while(j<n&&!(mask&(1u<<j)))j++;
            if(j>i+1)p.before[p.n++]={i,j};
            i=j;
        }
        patterns[n].push_back(p);
    }
}
struct History{int16_t v[11][15]{};};
struct Split{
    unsigned mask;
    int n;
    pair<const History*,int> child[5];
};
vector<History> hist;
vector<string> words;
unordered_map<string,int> ids;
int lm[11][15], wm[11][32768];
void square_values(){
    // Explicit premiums for one side of the symmetric board.
    for(int t=0;t<11;t++){
        int r=kind[t].line;
        for(int c=1;c<=15;c++){
            bool tl=(r==2&&(c==6||c==10))||(r==6&&(c==2||c==6||c==10||c==14));
            bool dl=((r==1||r==8)&&(c==4||c==12))||(r==3&&(c==7||c==9))||
                    (r==4&&(c==1||c==8||c==15))||(r==7&&(c==3||c==7||c==9||c==13));
            lm[t][c-1]=tl?3:dl?2:1;
        }
        for(int m=0;m<32768;m++){
            int z=1;
            for(int c=1;c<=15;c++)if(m&(1<<(c-1))){
                if(r==1&&(c==1||c==8||c==15))z*=3;
                if(r==8&&(c==1||c==15))z*=3;
                if((r==8&&c==8)||(r>=2&&r<=5&&(c==r||c==16-r)))z*=2;
            }
            wm[t][m]=z;
        }
    }
}
// Lines of the same category and fee share the unpriced word recurrence.
void process(int id,int fee,vector<Line*>& targets){
    const string&w=words[id];int n=w.size(),sum=0,excess=0,cnt[26]{};
    const History* sub[15][16]{};
    for(int i=0;i<n;i++){
        int a=w[i]-65;
        sum+=face[a];excess+=++cnt[a]>bag[a];
        for(int j=i+2;j<=n;j++)if(auto p=ids.find(w.substr(i,j-i));p!=ids.end())sub[i][j]=&hist[p->second];
    }
    if(excess>2)return;
    vector<Split> splits;
    for(auto &p:patterns[n]){
        Split q{p.mask,p.n,{}};
        bool ok=true;
        for(int k=0;k<p.n;k++){
            auto[i,j]=p.before[k];
            if(!sub[i][j]){ok=false;break;}
            q.child[k]={sub[i][j],i};
        }
        if(ok)splits.push_back(q);
    }
    bool needed[11]{};
    for(auto line:targets)needed[line->type]=true;
    for(int t=0;t<11;t++)if(needed[t]){
        int local[15][18*MAXBOOK]{};
        int edgeScore=0; vector<pair<unsigned,int>> edgeConfigs;
        for(int x=0;x+n<=15;x++){
            int scores[28]={},extra[15]{};
            unsigned specialLetters=0;
            for(int k=0;k<n;k++)if(lm[t][x+k]>1){
                extra[k]=face[w[k]-65]*(lm[t][x+k]-1);specialLetters|=1u<<k;
            }
            for(auto &q:splits){
                unsigned fresh=q.mask<<x;
                int m=wm[t][fresh],num=popcount(fresh);
                if(m>kind[t].maxMult)continue;
                if(kind[t].singleEnds&&(fresh&16385)&&num>1)continue;
                if(kind[t].line==8&&(fresh&128)&&num!=n)continue;
                int pts=sum;
                for(unsigned bit=q.mask&specialLetters;bit;bit&=bit-1)pts+=extra[countr_zero(bit)];
                int value=max(1,m*pts+50*(num==7)-(num>1?fee*num:0));
                for(int k=0;k<q.n;k++){
                    auto [h,offset]=q.child[k];
                    int part=h->v[t][x+offset];
                    if(!part){value=0;break;}
                    value+=part;
                }
                if(m==27 && value>0)edgeConfigs.emplace_back(fresh,value);
                scores[m]=max(scores[m],value);
            }
            if(t==0 && scores[27])edgeScore=scores[27];
            int best=0;
            for(int m:{1,2,3,4,9,27})if(scores[m]){
                best=max(best,scores[m]);
                for(int h=0;h<(int)targets.size();h++){
                    Line &line=*targets[h];
                    if(line.type!=t||(line.only27&&m!=27))continue;
                    int net=S*scores[m];
                    for(int i=0;i<n;i++)net-=line.cost[m][x+i][w[i]-65];
                    if(h>=27 && h%18>=9 && (!x||x+n==15)){
                        int a=w[0]-65,b=w[n-1]-65;
                        // One thread owns a given copy of the table below.
                        temp[thread_id()].row[h/18][h%18-9].update(x,x+n,a,b,net,line.cost[m][x][a],line.cost[m][x+n-1][b]);
                    }
                    local[x][h]=max(local[x][h],net);
                }
            }
            hist[id].v[t][x]=best;
        }
        if(edgeScore){
            #pragma omp critical
            {
                specials.emplace_back(w,edgeScore);
                specials.back().configs=move(edgeConfigs);
            }
        }
        #pragma omp critical
        for(int h=0;h<(int)targets.size();h++)if(targets[h]->type==t){
            for(int x=0;x+n<=15;x++){
                int& out=targets[h]->best[x][x+n];
                out=max(out,local[x][h]);
            }
        }
    }
}
int main(int argc,char**argv){
    trace_pairs=(argc==4 || argc==5) && string(argv[3])=="--trace";
    require(argc==3 || trace_pairs,"expected dictionary, prices, and optional --trace [threshold]");
    if(argc==5){target=stoi(argv[4]);require(target>=1 && target<=100000,"invalid threshold");}
    ifstream d(argv[1]),p(argv[2]);string w;
    while(d>>w){
        require(w.size()>=2 && w.size()<=15 && w.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")==string::npos,"bad word");
        words.push_back(w);
    }
    require(words.size()==280887,"wrong word count");
    sort(words.begin(),words.end(),[](auto&a,auto&b){return a.size()<b.size();});
    for(int i=0;i<(int)words.size();i++)ids[words[i]]=i;
    init_patterns();square_values();
    p>>books;
    require(books>=3 && books<=MAXBOOK,"bad table count");
    for(int c=0;c<books;c++){
        cert[c].read(min(c,2),p);
        require(cert[c].fee==5,"common fee 5 required");
    }
#ifdef _OPENMP
    temp.resize(omp_get_max_threads());
#else
    temp.resize(1);
#endif
    for(int fee=0;fee<=100;fee++){
        vector<Line*> targets;
        for(int c=0;c<books;c++)if(cert[c].fee==fee)for(auto& l:cert[c].lines)targets.push_back(&l);
        if(targets.empty())continue;
        hist.assign(words.size(),History{});
        int start=0;
        for(int n=2;n<=15;n++){
            int stop=start;
            while(stop<(int)words.size()&&int(words[stop].size())==n)stop++;
            #pragma omp parallel for schedule(dynamic,32)
            for(int i=start;i<stop;i++)process(i,fee,targets);
            start=stop;
        }
    }
    for(auto& s:temp)for(int c=1;c<books;c++)for(int i=0;i<9;i++){
        Cross&a=crossing[c][i],&b=s.row[c][i];
        auto reduce=[](auto& lhs,auto& rhs){
            for(int x=0;x<int(size(lhs));x++)for(int j=0;j<26;j++)lhs[x][j]=max(lhs[x][j],rhs[x][j]);
        };
        reduce(a.left,b.left);reduce(a.right,b.right);reduce(a.through,b.through);
        reduce(a.lo,b.lo);reduce(a.hi,b.hi);
    }
    sort(specials.begin(),specials.end(),[](auto& a,auto& b){return a.word<b.word;});
    cout<<specials.size()<<" possible x27 spellings"<<endl;
    long long answer=0;
    for(int c=0;c<3;c++){
        auto v=cert[c].bound(c);
        if(c)v=min(v,join_edges(c));
        answer=max(answer,v);
    }
    cout<<"Global upper bound "<<answer<<"\n";
}
