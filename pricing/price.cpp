// Exact separation oracle for integer tile prices.
#include <bits/stdc++.h>
using namespace std;
#include "common.hpp"
constexpr int scale=1000;
vector<Record> catalogue[12];
extern "C" int load_data(const char* dir){
    for(int type=0;type<11;type++){
        auto &v=catalogue[type];v.clear();
        string path=string(dir)+"/"+to_string(type)+".dat";
        ifstream f(path,ios::binary|ios::ate);
        if(!f||f.tellg()%sizeof(Record))return 1;
        v.resize(size_t(f.tellg())/sizeof(Record));
        f.seekg(0);f.read((char*)v.data(),v.size()*sizeof(Record));
        if(!f)return 1;
        if(type==0)for(auto &r:v)if(r.mult==27)catalogue[11].push_back(r);
        for(int i=0;i<15;i++)for(int a=0;a<27;a++){
            Record r{};r.ch[0]=a;r.lo=i;r.end=i+1;v.push_back(r);
        }
    }
    return 0;
}
struct Choice{
    int net,gross;
    int letter[15];
};
void get_line(int type,const int price[15][27],Choice out[15][16]){
    int cost[28][15][27];
    for(int m:{0,1,2,3,4,9,27})for(int i=0;i<15;i++)for(int a=0;a<27;a++)
        cost[m][i][a]=min(price[i][a],price[i][26]+scale*m*face[a]);
    for(int x=0;x<15;++x)for(int y=x+1;y<=15;y++)out[x][y].net=-1000000000;
    for(const Record &rec:catalogue[type]){
        int x=rec.lo,y=rec.end,m=rec.mult;
        auto &p=cost[m];int score=rec.value*scale;
        for(int i=x;i<y;i++)score-=p[i][rec.ch[i-x]];
        Choice& q=out[x][y];
        if(score>q.net){
            q.net=score;q.gross=rec.value;
            for(int i=x;i<y;i++){
                int a=rec.ch[i-x];
                if(price[i][a]>p[i][a]){
                    q.gross-=m*face[a];a=26;
                }
                q.letter[i]=a;
            }
        }
    }
}
extern "C" void measure(int count,const int*types,const int prices[][15][27],Choice best[][15][16]){
    #pragma omp parallel for schedule(dynamic,1)
    for(int t=0;t<count;t++)get_line(types[t],prices[t],best[t]);
}
