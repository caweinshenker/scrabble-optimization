#include <bits/stdc++.h>
using namespace std;
#include "common.hpp"
vector<Record> cand[30];
struct Cut{ int t,x,y,g,letter[15]; };
constexpr int types[]={11,1,2,3,4,5,6,7,6,5,4,3,2,1,11,9,1,2,3,4,5,6,10,6,5,4,3,2,1,9};
struct Costs {
 double c[28][15][27];int let[28][15][27];
 Costs(const double p[15][27]){
  for(int m:{0,1,2,3,4,9,27})for(int i=0;i<15;i++)for(int a=0;a<27;a++){
   double blank=p[i][26]+m*face[a]*1000.;
   c[m][i][a]=min(p[i][a],blank);let[m][i][a]=p[i][a]<=blank?a:26;
  }
 }
 double val(const Record&r) const{
  double v=r.value*1000.;
  const auto &pr=c[r.mult];
  for(int i=r.lo;i<r.end;i++)v-=pr[i][r.ch[i-r.lo]];
  return v;
 }
 Cut cut(int t,const Record&r) const{
  Cut a{};a.t=t;a.x=r.lo;a.y=r.end;a.g=r.value*1000;
  for(int i=a.x;i<a.y;i++){
   int x=r.ch[i-a.x];a.letter[i]=let[r.mult][i][x];
   if(x!=a.letter[i])a.g-=1000*r.mult*face[x];
  }
  return a;
 }
};
extern "C" int load(const char *path,const double p[][15][27],double range,double best[][15][16]){
 int count=0;
 for(int t=0;t<30;t++){
  cand[t].clear();
  int g=types[t];
  ifstream f(string(path)+"/"+to_string(g==11?0:g)+".dat",ios::binary|ios::ate);
  if(!f||f.tellg()%sizeof(Record))return -1;
  vector<Record> all(f.tellg()/sizeof(Record));
  f.seekg(0);f.read((char*)all.data(),all.size()*sizeof(Record));if(!f)return -2;
  Costs cost(p[t]);auto&v=cand[t];
  for(int x=0;x<15;x++)for(int y=0;y<16;y++)best[t][x][y]=-100000000;
  if(g!=11)for(int x=0;x<15;x++)for(int a=0;a<27;a++){
   Record r{};r.lo=x;r.end=x+1;r.ch[0]=a;
   v.push_back(r);best[t][x][x+1]=max(best[t][x][x+1],cost.val(r));
  }
  for(const auto&r:all){
   if(g==11&&r.mult!=27)continue;
   double z=cost.val(r);auto &b=best[t][r.lo][r.end];b=max(z,b);
   if(z>=-range*(r.end-r.lo)*(1+(t>=15)))v.push_back(r);
  }
  v.shrink_to_fit();count+=v.size();
 }
 return count;
}
// If tol>=0 return all nearly active rows. Otherwise give most violated winner per interval.
extern "C" int query(const double p[][15][27],const double floor[][15][16],double tol,double vals[][15][16],int n,Cut *out){
 int cnt=0;
 for(int t=0;t<30;t++){
  Costs cost(p[t]);const Record* selected[15][16]{};
  for(int x=0;x<15;x++)for(int y=0;y<16;y++)vals[t][x][y]=-100000000;
  for(const auto&r:cand[t]){
   double z=cost.val(r);auto &b=vals[t][r.lo][r.end];
   if(z>b){b=z;selected[r.lo][r.end]=&r;}
   if(tol>=0&&z+tol>=floor[t][r.lo][r.end]){
    if(cnt<n)out[cnt]=cost.cut(t,r);
    cnt++;
   }
  }
  if(tol<0)for(int x=0;x<15;x++)for(int y=x+1;y<=15;y++)if(selected[x][y]&&vals[t][x][y]+tol>=floor[t][x][y]){
   if(cnt<n)out[cnt]=cost.cut(t,*selected[x][y]);cnt++;
  }
 }
 return cnt;
}
