// Prefix recurrence for the endpoint-conditioned upper bound.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <utility>

namespace {
using namespace std;
constexpr int face[] = {1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
constexpr int stock[] = {9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2};
constexpr int absent = -100000000;
// W,D are triple/double word. T,L are triple/double letter.
// The other seven rows are reflections. The board is symmetric about the diagonal.
constexpr const char* board[] = {
    "W..L...W...L..W", ".D...T...T...D.", "..D...L.L...D..", "L..D...L...D..L",
    "....D.....D....", ".T...T...T...T.", "..L...L.L...L..", "W..L...D...L..W"
};
void require(bool ok, const string& why) { if (!ok) throw runtime_error(why); }
int readInt(istream& in) {
    int x;
    if (!(in >> x)) throw runtime_error("missing or invalid table entry");
    return x;
}
void endInput(istream& in) {
    in >> ws;
    require(in.eof(), "unexpected trailing data");
}

struct Slice { int begin,end,id; };
struct Entry {
    string text;
    int points;
    vector<Slice> children;
};
vector<Entry> words;
void load(const char* path) {
    ifstream in(path);
    string w;
    int seen = 0;
    while (in >> w) {
        require(2 <= w.size() && w.size() <= 15, "invalid spelling length");
        int used[26]{}, excess = 0, sum = 0;
        for (char c : w) {
            require('A' <= c && c <= 'Z', "non-letter");
            int a = c-'A';
            sum += face[a];
            excess += ++used[a] > stock[a];
        }
        ++seen;
        if (excess <= 2) words.push_back({w,sum,{}});
    }
    require(seen == 280887 && in.eof(), "wrong dictionary size");
    stable_sort(words.begin(),words.end(),[](const Entry& a,const Entry& b){
        return a.text.size() < b.text.size();
    });
    unordered_map<string,int> index;
    index.reserve(words.size());
    for (int id=0; id<int(words.size()); ++id) {
        auto& e = words[id];
        int n = e.text.size();
        for (int i=0; i<n; ++i) for (int j=i+2; j<=n; ++j) {
            if (j-i == n) continue;
            auto hit = index.find(e.text.substr(i,j-i));
            if (hit != index.end()) e.children.push_back({i,j,hit->second});
        }
        require(index.emplace(e.text,id).second,"duplicate spelling");
    }
}

struct Endpoint {
    int single[2][26][16],best[26][26];
    Endpoint(){
        for(auto& side:single)for(auto& a:side)fill_n(a,16,absent);
        for(auto& a:best)fill_n(a,26,absent);
        for(int a=0;a<26;a++)single[0][a][1]=single[1][a][14]=0;
    }
    void see(int lo,int hi,int a,int b,int score) {
        auto update=[=](int& v){v=max(v,score);};
        if(!lo&&hi==15)update(best[a][b]);
        else if(!lo)update(single[0][a][hi]);
        else if(hi==15)update(single[1][b][lo]);
    }
    // V[k] is the best score through k cells with specified first letter.
    // A following run starting at k+1 leaves cell k unused.
    void seal(const int (&interior)[15][16]) {
        for(int a=0;a<26;a++) {
            int V[15]{};
            V[0]=absent;
            for(int k=1;k<14;k++) {
                V[k]=max(V[k-1],single[0][a][k]);
                for(int x=2;x<k;x++)V[k]=max(V[k],V[x-1]+interior[x][k]);
            }
            for(int b=0;b<26;b++)for(int x=2;x<=14;x++)
                best[a][b]=max(best[a][b],V[x-1]+single[1][b][x]);
        }
    }
};
struct Line {
    Endpoint end; bool col;
    int price[15][27];
    int best[15][16];
};
constexpr int Max=12;
Line lines[Max][30];
int books;
vector<pair<string,int>> eligible;
long long budget[Max]{};
int stockRate[Max][27];
using Family = pair<int,int>; // reflected row number, cap
map<Family,vector<Line*>> groups;
void prices(const char* path) {
    ifstream in(path);
    books=readInt(in); require(books>=3&&books<=Max,"bad number of books");
    for (int q=0; q<books; ++q) {
        require(readInt(in)==5,"expected five-point tile fee");
        int rates[27];
        budget[q]=500000;
        for (int a=0; a<27; ++a) {
            int r=readInt(in);
            require(0<=r && r<=1000000,"invalid stock price");
            stockRate[q][a]=rates[a]=r;
            budget[q]+=r*stock[a];
        }
        for (int s=0; s<30; ++s) {
            int row = min(s%15,14-s%15);
            int cap = row==0 ? 9 : row==7 ? 9 : row>=5 ? 1 : 4;
            if ((s==0 && q>=1) || (s==14 && q>=2)) cap=27;
            if ((row==0 && s>=15 && q>=2) || (s==22 && q>=1)) cap=3;
            auto& l=lines[q][s]; l.col=q>=2&&s>=15;
            for (int x=0; x<15; ++x) {
                fill_n(l.best[x],16,absent);
                for (int& p:l.price[x]) {
                    p=readInt(in);
                    require(-1000000<=p && p<=1000000,"price out of range");
                }
                if (cap!=27) l.best[x][x+1] = -*min_element(l.price[x],l.price[x]+27);
            }
            groups[{row,cap}].push_back(&l);
        }
        for (int r=0;r<15;++r) for (int c=0;c<15;++c) for (int a=0;a<27;++a) {
            require(lines[q][r].price[c][a]+lines[q][15+c].price[r][a]==rates[a],
                    "crossing mismatch");
            if (q==1) require(lines[q][0].price[c][a]==lines[q][14].price[c][a],
                               "outer row exchange mismatch");
        }
    }
    endInput(in);
    require(groups.size()==11,"unexpected family count");
}

// Two objectives for a fixed final multiplier M. Taking their maximum at
// termination implements the one-point floor even if different paths win.
// plain = sum of completed old histories
// extra = plain + M times the fresh letter extras so far
struct Value { int plain, extra; };
constexpr int adjustment(int k) { return (k==7 ? 50 : 0) - (k>=2 ? 5*k : 0); }
struct Step { int end,history; };
using History = array<int,15>;
vector<History> solve(Family f,const vector<Line*>& targets) {
    auto [row,cap]=f;
    const int base=(row==0 || row==7) ? 3 : 2;
    vector<History> history(words.size());
    for (int id=0;id<int(words.size());++id) {
        const Entry& e=words[id];
        const int n=e.text.size();
        for (int start=0; start+n<=15; ++start) {
            int old[16][16]{}; // Positive for feasible nonsingletons only.
            for (const auto& sub:e.children)
                old[sub.begin][sub.end]=history[sub.id][start+sub.begin];
            Step arcs[15][16];
            int out[15]{},extra[15],mult[15],countPremium=0;
            for (int j=0;j<n;++j) {
                const int x=start+j;
                const char mark=board[row][x];
                extra[j]=(mark=='T' ? 2 : mark=='L' ? 1 : 0)*face[e.text[j]-'A'];
                mult[j]=(mark=='W' ? 3 : mark=='D' ? 2 : 1);
                // A fresh center forces the entire word fresh. A restricted
                // fresh corner forces one fresh tile. Handle these below.
                if ((row==7 && x==7) || (row==0 && cap==3 && (x==0 || x==14))) continue;
                countPremium += mult[j]>1;
                for (int i=0;i<=j;++i)
                    if (j-i<=1 || old[i][j]) arcs[i][out[i]++]={j,old[i][j]};
            }
            // Terminal values indexed by multiplier, before positional prices.
            int top[28]{};
            if (row==7 && start<=7 && start+n>7 && n<=7) {
                int m=1, value=e.points;
                for (int j=0;j<n;++j) { m*=mult[j]; value+=extra[j]; }
                if (m<=cap) top[m]=max(1,m*value+adjustment(n));
            }
            if (row==0 && cap==3) {
                for (int j : {0,n-1}) if (start+j==0 || start+j==14) {
                    int prior=j==0 ? old[1][n] : old[0][n-1];
                    if (n==2 || prior>0) top[3]=max(top[3],prior+3*(e.points+extra[j]));
                }
            }
            for (int M=1,d=0; M<=cap && d<=countPremium; M*=base,++d) {
                // dp[i][k][a] ends with the kth fresh tile, consumed i
                // characters and a word premiums. All non-special word
                // premiums on one line have the same base.
                Value dp[16][8][4];
                for (int i=0;i<=n;++i) for (int k=0;k<=min(7,i);++k)
                    for (int a=0;a<=d;++a) dp[i][k][a]={-1,-1};
                dp[0][0][0]={0,0};
                for (int i=0;i<=n;++i) for (int k=(i!=0);k<=min(7,i);++k) {
                    for (int a=0;a<=min(d,k);++a) {
                        Value src=dp[i][k][a];
                        if (src.plain<0) continue;
                        if (k && a==d && (n-i<=1 || old[i][n]>0)) {
                            int net=max(src.plain+1,src.extra+M*e.points+adjustment(k));
                            top[M]=max(top[M],net+old[i][n]);
                        }
                        if (k==7 || i==n) continue;
                        for (int h=0;h<out[i];++h) {
                            const auto [j,prior]=arcs[i][h];
                            int b=a+(mult[j]>1);
                            if (b>d) continue;
                            auto& dest=dp[j+1][k+1][b];
                            dest.plain=max(dest.plain,src.plain+prior);
                            dest.extra=max(dest.extra,src.extra+prior+M*extra[j]);
                        }
                    }
                }
            }
            for (int m=1;m<=cap;++m) if (top[m]) {
                history[id][start]=max(history[id][start],top[m]);
                if (cap==27 && (m!=27 || n!=15)) continue;
                if(m==27)eligible.emplace_back(e.text,top[m]);
                for (auto line:targets) {
                    int value=1000*top[m]; int crossing=value;
                    for (int j=0;j<n;++j) {
                        int a=e.text[j]-'A';
                        auto p=line->price[start+j];
                        int fee=min(p[a],p[26]+1000*m*face[a]);value-=fee;
                        if(start+j>0&&start+j<14)crossing-=fee;
                    }
                    if(line->col&&(start==0||start+n==15)) line->end.see(start,start+n,e.text.front()-65,e.text.back()-65,crossing);
                    auto& answer=line->best[start][start+n];
                    answer=max(answer,value);
                }
            }
        }
    }
    return history;
}
long long base[Max];
struct Edge {
    string w;
    int net[Max][2]{};
    int count[26]{};
    int loss[Max][2][26]{};
    Edge(const string& word,int score):w(word) {
        for (char c:w) count[c-'A']++;
        for(int q=2;q<books;q++) for(int k=0;k<2;k++){
            int v=1000*score;
            fill_n(loss[q][k],26,10000000);
            for (int j=0;j<15;j++) {
                int a=w[j]-'A';
                auto p=stockRate[q];
                int blank=p[26]+27000*face[a];
                v-=min(p[a],blank);
                loss[q][k][a]=min(loss[q][k][a],max(0,blank-p[a]));
            }
            net[q][k]=v;
        }
    }
};
long long pack(int q,int j){
    auto &b=lines[q][j].best;
    int dp[16]{};
    for(int y=1;y<=15;y++){
        dp[y]=dp[y-1];
        for(int x=0;x<y;x++)dp[y]=max(dp[y],dp[max(0,x-1)]+b[x][y]);
    }
    return dp[15];
}
}
int main(int argc,char**argv){
    require(argc==3,"expected normalized dictionary and price file");
    prices(argv[2]);load(argv[1]);
    vector<Family> todo;
    for(auto& [f,g]:groups)todo.push_back(f);
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<int(todo.size());i++) solve(todo[i],as_const(groups).at(todo[i]));
    require(eligible.size()==5875,"unexpected number of edges");
    vector<Edge> edges;
    for(auto& [s,v]:eligible)edges.emplace_back(s,v);
    long long global=0;
    for(int q=0;q<books;q++){
        base[q]=budget[q];
        for(int j=0;j<30;j++)if(q<2||(j>0&&j<14))base[q]+=pack(q,j);
        if(q>=2)for(int j=15;j<30;++j)lines[q][j].end.seal(lines[q][j].best);
        if(q<2)global=max(global,base[q]);
        cout<<q<<" base "<<base[q]<<endl;
    }
    long long hard=-999999999999LL; int N=0;
    for(auto& u:edges)for(auto& v:edges){
        long long z=9999999999LL;
        long long val[Max];
        for(int q=2;q<books;q++){
            val[q]=base[q]+u.net[q][0]+v.net[q][1];
            for(int j=0;j<15;j++)val[q]+=lines[q][15+j].end.best[u.w[j]-65][v.w[j]-65];
            z=min(z,val[q]);
        }
        int d=0,letters[2]{};
        for(int a=0;a<26&&d<=2;a++){
            int extra=u.count[a]+v.count[a]-stock[a];
            while(extra-->0&&d<=2){if(d<2)letters[d]=a;d++;}
        }
        if(d>2)continue;
        N++;
        if(z<=hard)continue;
        for(int q=2;q<books;q++){
            long long vq=val[q];
            for(int i=0;i<d;i++)vq-=min(u.loss[q][0][letters[i]],v.loss[q][1][letters[i]]);
            z=min(z,vq);
        }
        hard=max(hard,z);
    }
    cout<<"pairs "<<edges.size()*edges.size()<<" feasible "<<N<<" adjusted "<<hard<<endl;
    cout<<"Upper bound "<<max(global,hard)/1000<<endl;
}
