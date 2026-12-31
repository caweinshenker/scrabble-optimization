// Independent bound using 30 priced lines. No cross-line word matching.
// Usage: ./check30 NORMALIZED_WORD_LIST THIRTY_LINE_PRICES
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif

namespace {
using namespace std;
using Score = int64_t;
constexpr int copies[27]={9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2};
constexpr int face[27]={1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0};
constexpr int scale=1000, fee=5;
constexpr Score absent=-(Score(1)<<50);
void check(bool ok,const string &message) {
    if(!ok) throw runtime_error(message);
}

// The physical premium pattern in each line, counting from the closest
// edge. Uppercase multiplies words, lowercase multiplies letters.
constexpr string_view pattern[8]={
    "T..d...T...d..T", ".D...t...t...D.", "..D...d.d...D..", "d..D...d...D..d",
    "....D.....D....", ".t...t...t...t.", "..d...d.d...d..", "T..d...D...d..T"
};
// Types 0..7 use these physical patterns directly. Types 8 and 9 are
// perpendicular outer and centre lines with reduced multipliers.
constexpr int types=10;
constexpr int physical(int type) {return type==8?0:type==9?7:type;}
struct Rule {int type; bool force27;};
Rule rule(int count,int line) {
    const bool column=line>=15;
    const int index=line%15;
    const int depth=min(index,14-index);
    if(column && depth==0 && count==2) return {8,false};
    if(column && depth==7 && count>0) return {9,false};
    return {depth,!column && depth==0 && (count==2 || (count==1 && index==0))};
}
struct Charge {
    int tile[27], local[30][15][27];
    Score budget=0;
};
array<Charge,3> book;
int next_integer(istream &input){
    int result;
    check(bool(input>>result),"missing or invalid price data");
    check(result>=-10000000 && result<=10000000,"price out of range");
    return result;
}
void read_prices(const char* path){
    ifstream input(path);
    check(next_integer(input)==3,"expected three certificates");
    for(int k=0;k<3;++k){
        Charge &table=book[k];
        check(next_integer(input)==fee,"expected a five-point deduction");
        for(int a=0;a<27;++a){
            table.tile[a]=next_integer(input);
            check(table.tile[a]>=0,"negative bag price");
            table.budget+=Score(copies[a])*table.tile[a];
        }
        for(auto &line:table.local)for(auto &square:line)
            for(int &v:square)v=next_integer(input);
        for(int r=0;r<15;++r)for(int c=0;c<15;++c)for(int a=0;a<27;++a){
            int q=table.local[15+c][r][a];
            check(q+table.local[r][c][a]<=table.tile[a],"crossing inequality failed");
            // Case 1 may have its sole x27 play on row 15 instead. Exchange
            // the two row-price tables without reversing any word.
            if(k==1 && (r==0 || r==14))
                check(q+table.local[14-r][c][a]<=table.tile[a],"edge swap inequality failed");
        }
    }
    string extra;
    check(!(input>>extra) && input.eof(),"extra data or read failure in prices");
}

// Precompute premium effects by the physical set of new squares.
struct Premium {int factor, bonus_mask;};
array<array<Premium,types>,32768> premiums;
void init_premiums(){
    for(unsigned mask=1;mask<32768;++mask)for(int t=0;t<types;++t){
        auto &p=premiums[mask][t];
        p.factor=1;
        for(int j=0;j<15;++j)if(mask&(1u<<j)){
            char mark=pattern[physical(t)][j];
            if(mark=='D')p.factor*=2;
            if(mark=='T')p.factor*=3;
            if(mark=='d'||mark=='t')p.bonus_mask|=1<<j;
        }
        if(t>=8 && p.factor>3)p.factor=0;
        if(t==8 && (mask&0x4001) && popcount(mask)>1)p.factor=0;
    }
}

vector<string> words;
unordered_map<string_view,int> offset;
vector<int> where;
// Entry (word,start,type) stores a gross history score. Zero means
// impossible. Gross scores need at most 15*(15*30*27+50) points.
vector<array<int,types>> past;
array<int,17> boundary{};
void read_words(const char* path){
    ifstream input(path);
    string w;
    while(input>>w){
        check(w.size()>=2 && w.size()<=15 && w.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")==string::npos,
              "expected uppercase spellings of length 2 to 15");
        check(words.empty() || words.back()<w,"the input must be sorted and duplicate-free");
        words.push_back(w);
    }
    check(input.eof() && words.size()==280887,"expected the normalized 280887-word transcription");
    sort(words.begin(),words.end(),[](const string& a,const string& b){return a.size()<b.size();});
    int total=0;
    for(int id=0;id<int(words.size());++id){
        int n=int(words[id].size());
        ++boundary[n+1];
        where.push_back(total);
        offset.emplace(words[id],total);
        total+=16-n;
    }
    for(int i=1;i<=16;++i)boundary[i]+=boundary[i-1];
    past.resize(total);
}

// A backward interval DP. Each proposed terminal play picks its fresh
// positions from right to left. An intervening old run must be a singleton
// or a proper dictionary word. Child indices are addresses at start zero.
struct Split {
    unsigned mask=0;
    int amount=0, count=0;
    int child[5]{}; // five disjoint old pairs require at least 14 cells
};
struct Enumerate {
    int gap[16][16]{};
    vector<Split> choices;
    void generate(int end,Split &s) {
        // [0,end) remains undecided. A leading old run may close the split.
        if(s.amount && gap[0][end]!=-1){
            if(end>=2)s.child[s.count++]=gap[0][end];
            choices.push_back(s);
            if(end>=2)--s.count;
        }
        if(s.amount==7)return;
        for(int j=end-1;j>=0;--j){
            if(gap[j+1][end]==-1)continue;
            if(j+2<end)s.child[s.count++]=gap[j+1][end];
            s.mask|=1u<<j;
            ++s.amount;
            generate(j,s);
            --s.amount;
            s.mask^=1u<<j;
            if(j+2<end)--s.count;
        }
    }
    explicit Enumerate(string_view word){
        int n=int(word.size());
        for(int i=0;i<n;++i)for(int j=i+2;j<=n;++j){
            auto child=offset.find(word.substr(i,j-i));
            gap[i][j]=child==offset.end()?-1:child->second+i;
        }
        Split s;
        generate(n,s);
    }
};

struct Intervals {
    Score net[3][30][15][16]{};
    int eligible=0;
    void inspect(int id){
        const auto& w=words[id];
        const int n=int(w.size());
        int a[15],freq[26]{},required=0,base=0;
        for(int i=0;i<n;++i){
            a[i]=w[i]-'A';
            required+=++freq[a[i]]>copies[a[i]];
            base+=face[a[i]];
        }
        if(required>2)return;
        Enumerate all(w);
        for(int x=0;x+n<=15;++x){
            int best[types][28]{};
            auto &history=past[where[id]+x];
            for(const Split &s:all.choices){
                unsigned mask=s.mask<<x;
                bool late_centre=(mask&128) && s.amount<n;
                int adjustment=(s.amount==7?50:0)-(s.amount>=2?fee*s.amount:0);
                for(int t=0;t<types;++t){
                    if(late_centre && physical(t)==7)continue;
                    const auto &premium=premiums[mask][t];
                    int m=premium.factor;
                    if(!m)continue;
                    int prior=0;
                    for(int i=0;i<s.count;++i){
                        int h=past[s.child[i]+x][t];
                        if(!h){prior=-1;break;}
                        prior+=h;
                    }
                    if(prior<0)continue;
                    int points=base;
                    for(unsigned bits=premium.bonus_mask;bits;bits&=bits-1){
                        int p=countr_zero(bits);
                        points+=face[a[p-x]]*(pattern[physical(t)][p]=='t'?2:1);
                    }
                    int total=prior+max(1,m*points+adjustment);
                    best[t][m]=max(best[t][m],total);
                    history[t]=max(history[t],total);
                }
            }
            // A prior run is strictly shorter than 15, hence never x27.
            // Ordinary outer lines and required x27 lines can share type 0.
            if(best[0][27])++eligible;
            for(int k=0;k<3;++k)for(int l=0;l<30;++l){
                auto [t,force]=rule(k,l);
                Score &slot=net[k][l][x][x+n];
                int seen=0;
                for(int m:{1,2,3,4,9,27}){
                    if((m==27)!=force)continue;
                    int gross=best[t][m];
                    // A higher multiplier cannot make a blank cheaper.
                    if(gross<=seen)continue;
                    seen=gross;
                    Score candidate=Score(scale)*gross;
                    for(int i=0;i<n;++i){
                        auto &p=book[k].local[l][x+i];
                        candidate-=min(p[a[i]],p[26]+scale*m*face[a[i]]);
                    }
                    slot=max(slot,candidate);
                }
            }
        }
    }
    void merge(const Intervals& rhs){
        eligible+=rhs.eligible;
        for(int k=0;k<3;++k)for(int l=0;l<30;++l)for(int x=0;x<15;++x)
            for(int y=x+2;y<=15;++y)net[k][l][x][y]=max(net[k][l][x][y],rhs.net[k][l][x][y]);
    }
    Score line(int k,int l)const{
        // Prefix recursion. Another run must have one empty separator.
        // Nonpositive intervals can be dropped because gaps score zero.
        Score dp[16]{};
        for(int end=1;end<=15;++end){
            dp[end]=dp[end-1];
            for(int x=0;x<end;++x){
                Score amount=net[k][l][x][end];
                if(end==x+1 && !rule(k,l).force27)
                    for(int charge:book[k].local[l][x])amount=max(amount,-Score(charge));
                dp[end]=max(dp[end],dp[max(x-1,0)]+amount);
            }
        }
        return dp[15];
    }
};
} // namespace

int main(int argc,char **argv)try{
    check(argc==3,"Usage: check30 NORMALIZED_WORD_LIST THIRTY_LINE_PRICES");
    read_prices(argv[2]);
    read_words(argv[1]);
    init_premiums();
    int num=1;
#ifdef _OPENMP
    num=omp_get_max_threads();
#endif
    vector<Intervals> workers(num);
    for(int n=2;n<=15;++n){
        // The implicit barrier after each length makes all proper children available.
        #pragma omp parallel for schedule(dynamic,64)
        for(int id=boundary[n];id<boundary[n+1];++id){
            int tid=0;
#ifdef _OPENMP
            tid=omp_get_thread_num();
#endif
            workers[tid].inspect(id);
        }
    }
    Intervals result;
    for(auto &worker:workers)result.merge(worker);
    cout<<"Eligible x27 spellings: "<<result.eligible<<'\n';
    Score overall=0;
    for(int k=0;k<3;++k){
        Score sum=0;
        cout<<"Case "<<k<<" | rows";
        for(int l=0;l<30;++l){
            if(l==15)cout<<" | columns";
            Score s=result.line(k,l);
            cout<<' '<<s;
            sum+=s;
        }
        Score full=book[k].budget+sum+Score(100)*fee*scale;
        cout<<"\nCase "<<k<<" | bag "<<book[k].budget<<" | lines "<<sum
            <<" | reserve "<<100*fee*scale<<" | "<<full<<"/1000 -> "<<full/scale<<'\n';
        overall=max(overall,full/scale);
    }
    cout<<"Global upper bound "<<overall<<'\n';
    return 0;
}catch(const exception &e){
    cerr<<"Check failed: "<<e.what()<<'\n';
    return 1;
}
