constexpr int face[]={1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0};
constexpr int bag[]={9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2};
struct Record {
    uint8_t ch[15],lo,end,mult;
    int16_t value;
};
int physical(int t){return t<8?t:t==10?7:0;}
std::pair<int,int> prem(int r,int c){
    int a=std::min(r,14-r),b=std::min(c,14-c);if(a>b)std::swap(a,b);
    if(a==0 && (b==0||b==7))return {1,3};
    if(a==b && ((a>=1&&a<=4)||a==7))return {1,2};
    if((a==1||a==5)&&b==5)return {3,1};
    if((a==0&&b==3)||(a==2&&b==6)||(a==3&&b==7)||(a==6&&b==6))return {2,1};
    return {1,1};
}
