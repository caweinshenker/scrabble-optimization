// Exact certificates for fixed 15 x 15 letter grids. C++20.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
using namespace std;
using Mask = uint64_t;
using Blanks = array<int, 2>;
constexpr int S = 17, N = S*S, middle = 8*S+8;  // padded board
constexpr int values[] = {1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
constexpr int bag[] = {9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
constexpr int impossible = -1;
unordered_set<string> words;
void require(bool valid, const string &why) {
    if (!valid) throw runtime_error(why);
}
bool lower(char a) { return a >= 'a' && a <= 'z'; }
char upper(char a) { return lower(a) ? a - 'a' + 'A' : a; }
string coord(int p) { return string(1, char('A' + p%S - 1)) + to_string(p/S); }

struct Board {
    array<char,N> letter{};  // uppercase, zero at empty squares
    array<int,N> lm{}, wm{};
    vector<int> tiles;
    vector<Blanks> placements;  // supplied assignment comes first
    explicit Board(const string &path) {
        ifstream file(path);
        string row;
        vector<int> given;
        array<int,26> counts{};
        for (int r=1; r<=15; ++r) {
            require((file >> row) && row.size()==15, "Expected 15 rows of 15 cells");
            for (int c=1; c<=15; ++c) {
                int p=r*S+c;
                char a=row[c-1];
                if (a=='.') continue;
                require(upper(a)>='A' && upper(a)<='Z', "Invalid tile");
                tiles.push_back(p);
                if (lower(a)) given.push_back(p);
                else ++counts[a-'A'];
                letter[p]=upper(a);
                int u=min(r-1,15-r), v=min(c-1,15-c);
                if (u>v) swap(u,v);
                wm[p]=lm[p]=1;
                if (u==0 && (v==0 || v==7)) wm[p]=3;
                if ((u==v && u>=1 && u<=4) || p==middle) wm[p]=2;
                if ((u==1 || u==5) && v==5) lm[p]=3;
                if ((u==0 && v==3) || (u==2 && v==6) ||
                    (u==3 && v==7) || (u==6 && v==6)) lm[p]=2;
            }
        }
        require(!(file >> row), "Extra data in board file");
        require(given.size()==2 && equal(counts.begin(),counts.end(),bag),
                "Board must use the full standard English set");
        placements.push_back({given[0],given[1]});
        // Counts force the multiset of letters represented by blanks.
        char a=letter[given[0]], b=letter[given[1]];
        for (int x:tiles) for (int y:tiles) if (x<y &&
            ((letter[x]==a && letter[y]==b) || (letter[x]==b && letter[y]==a)) &&
            Blanks{x,y}!=placements.front()) placements.push_back({x,y});
    }
};

// The witness check is an ordinary full-board replay, independent of the search.
int replay(const Board &g, const string &path) {
    ifstream file(path);
    require(file.good(),"Cannot open moves file");
    array<char,N> table{};
    auto [a,b]=g.placements.front();
    int count=0, turns=0, total=0;
    string pos, text;
    while (file >> pos) {
        ++turns;
        const string err=path+", turn "+to_string(turns)+" ("+pos+")";
        require((file >> text) && pos.size()>=2 && pos.size()<=3 &&
                text.size()>=2 && text.size()<=15, err);
        bool down=pos.front()>='A' && pos.front()<='O';
        int c=(down ? pos.front() : pos.back())-'A'+1;
        string digits=down ? pos.substr(1) : pos.substr(0,pos.size()-1);
        require(digits.find_first_not_of("0123456789")==string::npos,err);
        int r=stoi(digits), step=down ? S : 1, start=r*S+c;
        require(r>=1 && r<=15 && c>=1 && c<=15 &&
                (down?r:c)+int(text.size())<=16,err);
        require(!table[start-step] && !table[start+step*text.size()],
                err+" must give the entire word");
        array<bool,N> fresh{};
        int added=0;
        bool touches=false;
        for (int i=0; i<int(text.size()); ++i) {
            int p=start+i*step;
            char tile=text[i];
            require(g.letter[p] && g.letter[p]==upper(tile) && lower(tile)==(p==a||p==b),
                    err+" wrong tile at "+coord(p));
            if (table[p]) { touches=true; continue; }
            touches |= table[p-S] || table[p+S] || table[p-1] || table[p+1];
            fresh[p]=true;
            ++added;
        }
        require(added>0 && added<=7 && (!count ? fresh[middle] : touches),err);
        for (int i=0; i<int(text.size()); ++i) table[start+i*step]=text[i];
        auto line = [&](int p, int d) {
            while (table[p-d]) p-=d;
            string word;
            int sum=0,mult=1;
            for (;table[p];p+=d) {
                char ch=table[p];
                word+=upper(ch);
                if (!lower(ch)) sum+=values[ch-'A']*(fresh[p]?g.lm[p]:1);
                if (fresh[p]) mult*=g.wm[p];
            }
            if (word.size()==1) return 0;
            require(words.contains(word),err+" invalid word "+word);
            return sum*mult;
        };
        total+=line(start,step)+(added==7?50:0);
        for (int i=0; i<int(text.size()); ++i) {
            int p=start+i*step;
            if (fresh[p]) total+=line(p,1+S-step);
        }
        count+=added;
    }
    require(count==100, "Witness did not finish the given board");
    cout<<"Replay: "<<turns<<" turns, "<<count<<" tiles, "<<total<<" points\n";
    return total;
}

// Each witness uses a separate cut. The central sector scores the
// vertical direction at each junction, the side scores the horizontal.
// Verify that every adjacent pair in the input agrees on its owner.
struct Cut {
    array<int,N> side{}, junction{};
    int bits=0;
    explicit Cut(const Board &g) {
        for (int r=1;r<=15;++r) require(g.letter[r*S+8],"Column H must be full");
        // The 4084 grid has columns D and H in the center. On the
        // 4083 grid H, KAIL in G, and horizontal AS and IS stay there.
        const bool useD = g.letter[11*S+4] != 0;
        for(int p:g.tiles){
            int x=p%S,y=p/S;
            if(useD && (x==4||x==8)){
                if(y==8||y==11||(x==4&&y==3)){
                    junction[p]=1<<bits++;
                    side[p]=y==11?2:1;
                }
            } else if(!useD && (x==8||(x==7&&y>=8&&y<=11))){
                if(y==8||y==11||(x==8&&y==2)){
                    junction[p]=1<<bits++;
                    side[p]=y==11?2:1;
                }
            } else {
                side[p]=(x<8 && y!=11) || (y==11 && x<(useD?4:5)) ? 1 : 2;
            }
        }
        require(bits==5 && junction[middle],"Expected five junctions including H8");
        for(int p:g.tiles)for(int d:{1,S})if(g.letter[p+d]){
            int own1=owner(p,d),own2=owner(p+d,d);
            require(own1==own2,"wrong partition");
        }
    }
    int owner(int p,int d) const{
        if(junction[p])return d==S?0:side[p];
        return side[p];
    }
};

struct Play {
    int start,step,len;
    Mask span,border;
};
struct Score {
    int points=0;
    array<int,64> loss{};  // deduct the entire contribution of any blank
};

struct Sector {
    const Board &g;
    const Cut &cut;
    int owner;
    int cells=0, flags=0;
    Mask full=0, junctions=0, imports=0;
    array<Mask,N> bit{};
    array<int,N> face{};
    bool legal[N][2][16]{};
    vector<Play> moves;
    vector<Blanks> local;
    vector<size_t> classOf;
    unordered_map<Mask,size_t> memo;
    vector<int> cache;
    uint64_t states=0;

    Sector(const Board &board,const Cut &partition,int which):
        g(board),cut(partition),owner(which) {
        for (int p:g.tiles) if (owner==0 ? (cut.side[p]==0||cut.junction[p]) : cut.side[p]==owner) {
            require(cells<63,"Sector exceeds local mask capacity");
            bit[p]=Mask{1}<<cells++;
            full|=bit[p];
            face[p]=values[g.letter[p]-'A'];
            if (cut.junction[p]) {
                junctions|=bit[p];
                flags|=cut.junction[p];
            }
        }
        for (int p:g.tiles) if (bit[p]) for (int d:{1,S}) {
            // A junction belongs to both sectors but each direction has one owner.
            if (cut.owner(p,d)!=owner) continue;
            string word;
            Mask span=0;
            for (int q=p; bit[q]; q+=d) {
                word+=g.letter[q];
                span|=bit[q];
                int len=int(word.size());
                if (len>=2 && words.contains(word)) {
                    legal[p][d==S][len]=true;
                    moves.push_back({p,d,len,span,bit[p-d]|bit[q+d]});
                }
            }
        }
        // Different global choices can induce the same local blank positions.
        for (auto [p,q]:g.placements) {
            Blanks key{index(p),index(q)};
            if (key[0]>key[1]) swap(key[0],key[1]);
            auto it=find(local.begin(),local.end(),key);
            classOf.push_back(size_t(it-local.begin()));
            if (it==local.end()) local.push_back(key);
        }
    }
    int index(int p) const { return bit[p]?countr_zero(bit[p]):63; }
    bool available(int p,int d) const {
        return cut.owner(p,d)==owner;
    }

    // Charge the premium of every new square separately in every new word.
    void add(Score &s,int p,int d,int n,Mask fresh) const {
        int mult=1;
        for (int i=0,q=p;i<n;++i,q+=d) if (fresh&bit[q]) mult*=g.wm[q];
        for (int i=0,q=p;i<n;++i,q+=d) {
            int pts=face[q]*mult*((fresh&bit[q])?g.lm[q]:1);
            s.points+=pts;
            s.loss[index(q)]+=pts;
        }
    }
    bool cross(Score &s,int p,int d,Mask old,bool &contact) const {
        if (!available(p,d)) return true;
        int l=p, r=p;
        while (bit[l-d]&old) l-=d;
        while (bit[r+d]&old) r+=d;
        if (l==r) return true;
        contact=true;
        int n=1+(r-l)/d;
        if (!legal[l][d==S][n]) return false;
        add(s,l,d,n,bit[p]);
        return true;
    }

    // Return an offset into the flat cache. The cache may reallocate during
    // recursion, so no pointer or reference into it is kept across a call.
    unordered_map<Mask,Mask> trace;
    size_t solve(Mask old) {
        if (auto it=memo.find(old); it!=memo.end()) return it->second;
        size_t at=cache.size();
        cache.resize(at+local.size(), old==full?0:impossible);
        memo.emplace(old,at);
        if (old==full) return at;

        auto update=[&](const Score &s, Mask fresh) {
            size_t next=solve(old|fresh);
            for (size_t k=0;k<local.size();++k) {
                if (cache[next+k]==impossible) continue;
                auto [a,b]=local[k];
                int value=s.points-s.loss[a]-s.loss[b]+cache[next+k];
                if(k==0 && value>cache[at+k]) trace[old]=fresh;
                cache[at+k]=max(cache[at+k],value);
            }
        };
        Mask need=(!old?bit[middle]:0);
        // Incoming junctions can be deposited freely, even without local
        // contact. Only the perpendicular word, if any, is scored here.
        for (int p:g.tiles) if (bit[p]&imports&~old) {
            if (need && !(need&bit[p])) continue;
            Score s;
            bool contact=false;
            if (cross(s,p,owner==0?S:1,old,contact)) update(s,bit[p]);
        }
        for (const Play &m:moves) {
            Mask fresh=m.span&~old;
            if (!fresh || (fresh&imports) || (m.border&old) ||
                (need && !(need&fresh)) || popcount(fresh)>7) continue;
            bool contact=(m.span&old) || (fresh&junctions);
            Score s;
            bool valid=true;
            for (int i=0,p=m.start;i<m.len;++i,p+=m.step) if (fresh&bit[p]) {
                if (!cross(s,p,1+S-m.step,old,contact)) { valid=false; break; }
            }
            if (!valid || !contact) continue;
            add(s,m.start,m.step,m.len,fresh);
            if (popcount(fresh)==7) s.points+=50;
            update(s,fresh);
        }
        return at;
    }

    vector<vector<int>> bounds() {
        vector<vector<int>> result(1<<cut.bits);
        for (int assignment=0;assignment<int(result.size());++assignment) {
            int id=assignment&flags;
            if (id!=assignment) {result[assignment]=result[id];continue;}
            imports=0;
            for (int p:g.tiles) if (cut.junction[p] && bit[p]) {
                bool givenBySide=bool(assignment&cut.junction[p]);
                if ((owner==0)==givenBySide) imports|=bit[p];
            }
            memo.clear();cache.clear();trace.clear();
            size_t base=solve(0);
            states+=memo.size();
            if(cache[base]>=0){
                cout<<"Part "<<owner<<" "<<assignment<<" "<<cache[base]<<" ";
                for(Mask x=0;x!=full;){
                    Mask f=trace.at(x);
                    cout<<(f&imports?" imported":" play");
                    for(int p:g.tiles)if(f&bit[p])cout<<" "<<coord(p);
                    x|=f;
                }
                cout<<endl;
            }
            for (size_t k:classOf) result[id].push_back(cache[base+k]);
        }
        return result;
    }
};

void check(const string &base) {
    Board board(base+".board");
    int witness=replay(board,base+".moves");
    Cut cut(board);
    cout<<"Junctions (low bit first):";
    for (int p:board.tiles) if (cut.junction[p]) cout<<" "<<coord(p);
    cout<<"\n";
    array<vector<vector<int>>,3> best;
    for (int i=0;i<3;++i) {
        Sector part(board,cut,i);
        best[i]=part.bounds();
        cout<<"Sector "<<i<<": "<<part.cells<<" cells, "<<part.states<<" states\n";
    }
    vector<int> upper(board.placements.size(),impossible);
    cout<<" mask  west  core  east   sum  best over blanks\n";
    for (int m=0;m<(1<<cut.bits);++m) {
        int maximum=impossible;
        for (size_t k=0;k<upper.size();++k) {
            int left=best[1][m][k], spine=best[0][m][k], right=best[2][m][k];
            if (min({left,spine,right})==impossible) continue;
            maximum=max(maximum,left+spine+right);
            upper[k]=max(upper[k],left+spine+right);
        }
        int w=best[1][m][0], h=best[0][m][0], e=best[2][m][0];
        int sum=min({w,h,e})==impossible ? impossible : w+h+e;
        cout<<setw(5)<<m<<setw(6)<<w<<setw(6)<<h<<setw(6)<<e
            <<setw(6)<<sum<<setw(18)<<maximum<<"\n";
    }
    int overall=*max_element(upper.begin(),upper.end());
    cout<<"Supplied blanks: upper bound "<<upper[0]<<"\n"
        <<"All "<<upper.size()<<" blank assignments: upper bound "<<overall<<"\n";
    require(witness==upper[0] && witness==overall,
            "Upper bound and witness do not coincide. No optimality certificate.");
    cout<<"CERTIFIED "<<base<<" = "<<witness<<"\n\n";
}
} // namespace

int main(int argc,char **argv) {
    try {
        if (argc!=3) throw runtime_error("Usage: partition WORDLIST witness");
        ifstream input(argv[1]);
        if (!input) throw runtime_error("Cannot open word list");
        string word;
        while (input>>word) {
            for (char &a:word) a=upper(a);
            words.insert(word);
        }
        cout<<"Lexicon size: "<<words.size()<<"\n";
        check(argv[2]);
    } catch (const exception &e) {
        cerr<<"Check failed: "<<e.what()<<"\n";
        return 1;
    }
}
