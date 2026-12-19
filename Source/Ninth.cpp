#include "Ninth.hpp"
#include "Inscription.hpp"
#include <cstring>
#include <cassert>
#include <cstdint>
#include <array>
namespace ninth {
namespace {
constexpr float pi=3.14159265f;
float saturate(float t){return std::clamp(t,0.f,1.f);}
float mix(float x,float y,float t){return x+(y-x)*t;}
float smooth(float a,float b,float t){float q=saturate((t-a)/(b-a));return q*q*(3-2*q);}
float sq(float x){return x*x;}
using Color=simd_float3;
Color rgb(int c){return Color{float(c>>16),float((c>>8)&255),float(c&255)};}
int pack(Color c){return (int(c.x+.5f)<<16)|(int(c.y+.5f)<<8)|int(c.z+.5f);}
int hash(int x,int y){
    uint32_t a=(uint32_t(x)*0x9e3779b1u)^(uint32_t(y)*0x85ebca6bu);
    a^=a>>16; a*=0x7feb352d; a^=a>>15; return a&0xffff;
}
void write(Glyph &g,char ch,int ink,int ground){
    auto c=rgb(ink);
    g.ink={c.x/255,c.y/255,c.z/255,float(ground)};
    g.position.w=float(ch-32);
}
Point plus(Point a,Point b,float k){return {a.x+k*b.x,a.y+k*b.y};}
Point delta(Point a,Point b){return {a.x-b.x,a.y-b.y};}
#include "Path.inc"
void glow(Glyph &g,float v,int salt){
    if(v<.009f)return;
    auto back=rgb(int(g.ink.w));auto ink=Color{g.ink.r,g.ink.g,g.ink.b}*255;
    auto light=rgb(0xffc064);
    const char *soft=".:*~+rsv";
    int k=std::clamp(int(v*21+float(salt%43)/43),1,7);
    float f=k/22.f;
    write(g,soft[(salt+k)%8],pack(ink+(light-ink)*f),pack(back+(rgb(0xdc6b20)-back)*(.45f*f)));
}
struct Overlay {
    Glyph *out;
    Layout grid;
    size_t count=grid.count();
    Glyph& operator[](size_t i){return out[i];}
    void push_back(Glyph g){assert(count<grid.count()+windowExtra);out[count++]=g;}
};
void carve(Overlay &dst,int col,int row,int split,int i,int j,char ch,int ink,int paper){
    int cols=dst.grid.width,rows=dst.grid.height;
    int id=row*cols+col;
    const auto src=dst[id].position;
    // The upper left subdivision takes the original slot. Recover its
    // parent rectangle for later subdivisions without moving a single cell.
    const float h=1080.f/rows/split;
    const float left=960+(col-cols/2-.5f)*.625f*(1080.f/rows);
    const float top=row*(1080.f/rows);
    Glyph g={{left+(i+.5f)*.625f*h,top+(j+.5f)*h,h,src.w},{}};
    write(g,ch,ink,paper);
    if(i==0&&j==0)dst[id]=g;else dst.push_back(g);
}
// Only substitute character indices. Each letter, space and punctuation
// mark inherits its cell's two pigments, position and font size. Leave the
// print untouched in the gaps, including the spaces between the four lines.
void inscription(Overlay& cells,float lit){
    if(lit<=0)return;
    static_assert(std::size(inscriptionData::story)==std::size(inscriptionData::sites));
    for(size_t k=0;k<std::size(inscriptionData::sites);++k){
        auto at=inscriptionData::sites[k];
        auto grid=cells.grid;
        int cols=grid.width,rows=grid.height;
        at.row=grid.row(at.row);at.col=grid.column(at.col);
        const char *line=inscriptionData::story[k];
        const size_t count=std::strlen(line);
        assert(at.row>=0 && at.row<rows && at.col>=0 && at.col+count<=size_t(cols));
        for(size_t j=0;j<count;j++){
            const size_t x=at.col+j;
            if(lit<1 && lit*65536.f<=hash(x,at.row))continue;
            cells[at.row*cols+x].position.w=float(line[j]-32);
        }
    }
}
void window(Overlay &buf,const std::vector<Glyph> &raw,float lit){
    int xo=buf.grid.x,yo=buf.grid.y,cols=buf.grid.width;
    constexpr const char *shutters[]={"'----..----'","|.::..:...:|","|..:....:..|","|.:..::..:.|","|:..:....:.|","'=========='"};
    for(int y=0;y<windowRows*2;++y)for(int x=0;x<windowCols*2;++x){
        int i=xo+x/2,j=yo+y/2,seed=hash(x+23,y+17);
        bool side=x==0||x==11,rail=y==0||y==5;
        bool letters=(y==1||y==3)&&!side;
        float progress=lit*1.25f-.25f*float(seed%47)/47.f;
        int phase=std::clamp(int(progress*7),0,6);
        char ch=shutters[y][x];
        auto &rawCell=raw[j*cols+i];
        int ground=pack(.54f*rgb(0x081629)+.46f*rgb(int(rawCell.ink.w)));
        int ink=0x394a57;
        if(phase>0){
            float light=phase/6.f;
            Color litColor=rgb(side?0x64371a:rail?0x512e18:0xc17315);
            if(!side&&!rail)litColor+=rgb(0x251b0e)*(1.f-fabsf(x-5.5f)/6.f);
            ground=pack(rgb(ground)*(1-light)+litColor*light);
            ink=pack(rgb(0x795638)+(rgb(0xffec9c)-rgb(0x795638))*light);
            ch=".:'*+vo"[phase];
            if(phase==6){
                if(letters) { ch=inscriptionData::names[y==1?0:1][x-1];ink=0xfff8cf; }
                else if(side){ch='|';ink=0xd68231;}
                else if(y==0){ch=x==5||x==6?'^':'-';ink=0xc68131;}
                else if(y==5){ch='=';ink=0xe3a445;}
                else{ch=y==2?'.':(x<5?'~':'-');ink=0xffc347;}
            }
        }
        carve(buf,i,j,2,x%2,y%2,ch,ink,ground);
    }
}
// A tiny articulated butterfly. Each half folds about the thorax. The two
// lobes, dark veins, eyespots and antennae are sampled on the original grid.
void moth(Overlay &dst,Phase phase,Pose a){
    if(a.flight<=0)return;
    float theta=a.yaw;
    float s=sinf(theta),c=cosf(theta);
    float scale=a.flight*(1.13f-.19f*a.rest);
    int cx=int(std::round(a.spot.x)),cy=int(std::round(a.spot.y));
    auto paintWing=[&](Glyph &g){
        float i=cols/2+(g.position.x-960)/(.625f*1080.f/rows);
        float j=g.position.y*rows/1080.f-.5f;
        float dx=(i-a.spot.x),dy=(j-a.spot.y)*1.60f;
        float rx=(c*dx+s*dy)/scale, ry=(-s*dx+c*dy)/scale;
        float v=std::abs(rx);
        float side=rx<0?-1.f:1.f;
        float flap=a.span*(1+side*(.032f*sinf(phase.age*4)-.18f*a.bank+.12f*a.rest));
        float u=v/flap;
        float y=ry+v*(1-flap)*.32f+rx*a.bank*.10f;
        float fore=sq((u-4.53f)/4.36f)+sq((y+2.56f+(u-4.53f)*.61f)/3.84f);
        float hind=sq((u-3.62f)/3.04f)+sq((y-2.26f-(u-3.62f)*.46f)/3.04f);
        float d=std::min(fore,hind);
        int seed=hash(i+157,j+453);
        if(dx*dx+dy*dy<107*scale*scale)glow(g,.19f*scale*expf(-(dx*dx+dy*dy)/47.f),seed);
        int ch=0,ink=0xfee7a0,back=0x593c21;
        if(d<1.055f){
            float eye=sq((u-5.86f)/1.63f)+sq((y+3.88f)/1.62f);
            bool right=rx>0;
            if(d>.72f){
                ch=fore<hind?(right?'/':'\\'):(right?')':'(');
                ink=0xffe79c;back=0x905328;
            }else if(eye<.68f){
                ch=eye<.21f?'*':'o';ink=0xfff3b9;back=0x134362;
            }else if(fore<hind){
                ch=(y<-.8f*u)?'+':right?'/':'\\';
                ink=0xfffce7;back=0xffc95a;
            }else{
                ch=(u>3.9f?'*':(right?'j':'l'));ink=0xffffe0;back=u>3.9f?0xfaad32:0xd68024;
            }
            if(fabsf(y+.12f*u)<.45f&&u>2.5f) {ch='-';back=0x2c3344;ink=0xffbb4e;}
        }
        if(v<.89f&&ry>=-4.1f&&ry<4.2f){
            ch=ry< -1.7f?'o':ry>1.5?'!':'i';ink=0xfff0c0;back=0x413022;
        }
        if(sq(rx/1.23f)+sq((ry+3.58f)/1.29f)<1){
            ch='o';ink=0xfff1b3;back=0x241f29;
        }
        if(ry< -4.0f&&ry> -7.6f&&fabsf(v+.72f*(ry+3.4f))<.68f){
            ch=rx<0?'\\':'/';ink=0xfff9ce;back=0x9c672c;
        }
        if(ry< -6.5f && ry> -8.5f && fabsf(v-3.f)<.85f){
            ch='*';ink=0xfff7ce;back=0xde9933;
        }
        if(ch)write(g,char(ch),ink,back);
    };
    auto grid=dst.grid;
    for(int j=std::max(0,grid.row(cy-10));j<=std::min(grid.height-1,grid.row(cy+10));j++)
        for(int i=std::max(0,grid.column(cx-16));i<=std::min(grid.width-1,grid.column(cx+16));i++)
            paintWing(dst[j*grid.width+i]);
    // Only the window has a finer grid. Sample its subcells on takeoff.
    if(cy>=156)for(size_t n=grid.count();n<dst.count;++n)paintWing(dst[n]);
    // A few brief specks of light on the wake, drawn with punctuation.
    if(scale>.4f && a.rest<.25f) for(int k=0;k<7;k++){
        float age=phase.age*1.67f+k/11.f;age-=floorf(age);
        auto q=plus(a.spot,logical(phase.forward),-(.035f+.30f*age));
        int x=int(roundf(q.x+age*5*sinf(k*73.f+age*3)));
        int y=int(roundf(q.y+age*4*cosf(k*51.f)+2*age));
        if(x<0||x>=cols||y<0||y>=rows||y>=167||sq(x-a.spot.x)+sq((y-a.spot.y)*1.6f)<38)continue;
        float amount=std::min(1.f,scale)*std::sin(pi*age);
        if(amount<.17f)continue;
        int u=grid.column(x),v=grid.row(y);
        if(u<0||u>=grid.width||v<0||v>=grid.height)continue;
        auto &g=dst[v*grid.width+u];
        int t=std::clamp(int(amount*4),0,4);
        write(g,".:'*+"[t],t>=2?0xffdb86:0xdfad64,pack(.74f*rgb(int(g.ink.w))+.26f*rgb(0x905326)));
    }
}
}
#include "Travel.inc"
const std::vector<Glyph>& Layer::draw(const std::vector<Glyph>& field,Phase p){
    if(field.size()!=size_t(cols*rows))return field;
    work.resize(field.size()+windowExtra);
    compose(work.data(),field,p);
    return work;
}
// Write the sky once, directly into the current in-flight Metal buffer.
void Layer::compose(Glyph *out,const std::vector<Glyph>& field,Phase p,Layout grid){
    assert(field.size()==grid.count());
    std::memcpy(out,field.data(),field.size()*sizeof(Glyph));
    Overlay work{out,grid};
    auto a=pose(p);
    if(a.light>0){
        for(int j=grid.row(171);j<=grid.row(180);++j)for(int i=grid.column(259);i<=grid.column(274);++i){
            if(j==grid.row(171)||(i>=grid.x && i<grid.x+windowCols && j>=grid.y && j<grid.y+windowRows))continue;
            float d=sq(((i-grid.width/2)/grid.ratio+cols/2-home.x)/5.0f)+sq(((j+.5f)/grid.ratio-.5f-home.y)/2.84f);
            glow(work[j*grid.width+i],.33f*a.light*expf(-d),hash(i,j));
        }
    }
    inscription(work,a.light);
    window(work,field,a.light);
    assert(work.count==grid.count()+windowExtra);
    moth(work,p,a);
}
}
