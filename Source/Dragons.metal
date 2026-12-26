// Nine windows, right to left. Coordinates in the 1600 x 900 viewing
// rectangle of each panel. Glints follow curls and scale ridges, while
// heavy strokes stay put. No scroll pixels reach the final render pass.
struct Weather { float2 head, eddy, air; };
constant Weather weather[]={
    {{580,422},{1150,690},{265,400}}, {{550,203},{89,790},{725,650}},
    {{610,180},{145,620},{1310,335}}, {{901,526},{-75,720},{1264,251}},
    {{546,272},{1502,739},{1182,378}}, {{859,658},{76,794},{984,116}},
    {{964,572},{257,715},{494,585}}, {{500,199},{1372,437},{1097,235}},
    {{546,579},{1334,693},{903,230}}
};
inline float spot(float2 p,float2 radius){
    float2 v=p/radius;
    return exp2(-dot(v,v));
}
inline float pigmentAt(texture2d<float> pigment,float2 p,float lod){
    constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
    float2 uv=(p+float2(480,30))/float2(2560,960);
    return pigment.sample(s,uv,level(lod)).r;
}
inline float2 turn(float2 p,float angle){
    float s=sin(angle),c=cos(angle);
    return float2(p.x*c-p.y*s,p.x*s+p.y*c);
}
inline float dragonNoise(float2 site){
    float3 k=fract(site.xyx*float3(.1031f,.11369f,.13787f));
    k+=dot(k,k.yzx+19.19f);
    return fract((k.x+k.y)*k.z);
}
// A few brush marks left in a patch of clear paper between clouds.
inline float smallWing(float2 v,float wing){
    float2 b=turn(v,-.17f);
    b.x=abs(b.x)/wing;
    float2 fore=turn(b-float2(10.8f,-6.9f),.605f)/float2(11.85f,5.65f);
    float2 hind=turn(b-float2(7.2f,6.1f),-.71f)/float2(7.8f,4.6f);
    float d=min(length(fore),length(hind));
    float rim=smoothstep(.26f,.76f,d)*(1-smoothstep(.86f,1.24f,d));
    return max((1-smoothstep(.70f,1.14f,d))*.6f+rim*.38f,
               1-smoothstep(.53f,1.14f,length(b/float2(1.86f,10.8f))));
}
kernel void dragonCells(texture2d<half,access::write> cells [[texture(0)]],
                        texture2d<float> pigment [[texture(1)]],
                        constant PaperFrame &f [[buffer(0)]],uint2 i [[thread_position_in_grid]]){
    uint2 size=uint2(cells.get_width(),cells.get_height());
    if(any(i>=size))return;
    float2 grid=float2(size),uv=(float2(i)+.5f)/grid;
    Weather marks=weather[f.panel-1];
    // A wide window reveals the adjacent brushwork in the scroll. Beyond
    // that, crop vertically around the head. Portrait crops are centred on
    // the same landmark, keeping scale uniform without letterboxing.
    float span=min(900.f,2464.f/f.aspect);
    float2 extent=float2(f.aspect,1)*span;
    float2 center=float2(mix(800.f,marks.head.x,saturate((1.78f-f.aspect)*1.45f)),
                         clamp(marks.head.y,span*.5f,900-span*.5f));
    float2 p=(uv-.5f)*extent+center;
    marks.air=clamp(marks.air,center-.4f*extent,center+.4f*extent);
    float2 head=p-marks.head, v=p-marks.eddy;
    float radius=length(v);
    bool tide=f.panel==7;
    float eye=spot(head,float2(183,156));
    float a=6.283185307f*(f.phase-.618033989f);
    float seed=dragonNoise(float2(i)+.5f);
    float lod=clamp(log2(span/grid.y)-.7f,.02f,3.2f);
    float2 q=p;
    // A breeze lifts the free tips, never the beard at its root.
    if(f.panel==1 || f.panel==8){
        float reach=spot(head+float2(141,87),float2(95,142))*smoothstep(70.f,150.f,-head.x);
        q+=reach*float2(4*sin(a*3),8*sin(2*a)-3*sin(3*a));
    }else if(f.panel==3){
        float reach=spot(head-float2(0,37),float2(244,53))*smoothstep(58.f,184.f,abs(head.x));
        q.y+=reach*(5*sin(a*4)+3*sin(a*3));
    }
    // Only the loose ends of the two whiskers are lifted by the spray.
    if(tide){
        float strands=spot(p-float2(797,461),float2(78,116))*smoothstep(35.f,173.f,-head.x);
        q+=strands*float2(6*sin(3*a),4*sin(4*a)+4*sin(2*a));
        float crest=spot(p-float2(405,288),float2(445,223))+
                    spot(p-float2(1449,510),float2(271,294));
        float sweep=p.x*.009f-p.y*.006f;
        q.y+=5.7f*crest*(sin(sweep+2*a)-sin(sweep))*(1-eye);
    }
    float swirl=1-smoothstep(28.f,tide?198.f:274.f,radius);
    if(tide || f.panel==5 || f.panel==4){
        float spin=(.145f*sin(a)+.072f*sin(3*a))*swirl;
        q+=turn(v,-spin)-v;
    }
    q.y=clamp(q.y,-4.f,920.f);
    float sample=pigmentAt(pigment,q,lod);
    float local=pigmentAt(pigment,q,lod+1.75f);
    float broad=pigmentAt(pigment,q,5.7f);
    float line=sample-local;
    float hair=abs(line);
    float paper=saturate((sample-.10f)*1.87f+line*.78f+.32f*(local-broad));
    float2 grad=float2(pigmentAt(pigment,q+float2(3,0),lod)-pigmentAt(pigment,q-float2(3,0),lod),
                       pigmentAt(pigment,q+float2(0,3),lod)-pigmentAt(pigment,q-float2(0,3),lod));
    // Two families of travelling strokes. The first curls around a fixed
    // centre. In the second, bright patches run obliquely along the ridges.
    float curl=atan2(v.y,v.x);
    float ripple=sin(.102f*radius+3*curl+6*a+1.2f*sin(curl+.024f*radius-3*a));
    float y=q.y+29*sin(q.x*.011f+q.y*.012f-a)+18*sin(q.x*.019f+a*2);
    float river=.61f*sin(.044f*y+.013f*q.x+4*a)+.39f*sin(.083f*y-.009f*q.x+7*a);
    float water=mix(river,ripple,swirl);
    float haze=.53f*sin(.009f*p.x+.013f*y+2*a)+.31f*sin(.004f*p.x-.026f*y-a)+
               .16f*sin(.03f*p.x+.041f*y+a*3);
    float shade=smoothstep(.004f,.125f,hair);
    float glint=pow(saturate(.5f+.5f*cos(.021f*head.x-.017f*head.y-5*a+2*paper)),5.f);
    float motion=tide?water:.37f*water+.63f*haze;
    float air=haze*.059f+motion*.051f;
    float silver=.054f+.43f*paper*paper+.327f*paper;
    silver+=air*(1-.71f*eye)*(.4f+.6f*paper);
    silver+=shade*paper*(glint*.145f+.058f*eye);
    if(f.panel==4){
        // A small pool of light stays inside the pearl in the dragon's claw.
        float pearl=spot(p-float2(1117,464),float2(50,50));
        silver+=paper*pearl*(.18f+.11f*cos(3*a));
    }
    if(f.panel==8){
        // The grain in this section runs down the paper like fine rain.
        float rain=sin(p.x*.129f+p.y*.004f+sin(p.x*.115f));
        float sheet=saturate(.5f+.5f*cos(.032f*p.y-8*a+rain*5+p.x*.014f));
        silver+=.09f*pow(saturate(rain),10.f)*sheet*sheet*(1-eye);
    }
    silver*=1-.15f*smoothstep(.3f,.82f,length(uv-.5f));
    float lift=1-.35f*f.quiet*(1-smoothstep(.12f,.35f,uv.y)+smoothstep(.7f,.98f,uv.y));
    lift+=.058f*f.lift+.19f*f.wake*spot(float2(length(head)-f.progress*1150,0),float2(169,1));
    silver=clamp(silver*lift,.022f,.96f);

    constexpr char values[]=" .,:;-~!=+rs7vcxuoan4X8W#@";
    float strokes=(silver*22+seed*3+motion*2+2);
    char code=values[uint(clamp(strokes,1.f,float(sizeof(values)-2)))];
    if(dot(grad,grad)>.012f && seed>.47f){
        if(abs(grad.x)>2*abs(grad.y))code='|';
        else if(abs(grad.y)>2*abs(grad.x))code='=';
        else code=grad.x*grad.y>0?'/':'\\';
    }else if(tide && seed<.24f)code=motion>.35f?'~':motion<-.35f?'-':'=';
    float wash=.024f+.705f*silver;
    float ink=saturate(.082f+1.52f*silver);
    constexpr char eddyLine[]="Water dreams in scales.";
    if(tide && i.y==uint(grid.y*.713f)){
        uint start=uint(grid.x*.337f);
        if(i.x>=start && i.x-start<sizeof(eddyLine)-1)code=eddyLine[i.x-start];
    }
    float tint=.075f;
    if(f.phase>.05f && f.phase<.29f && distance(p,marks.air)<36){
        float alpha=smoothstep(.05f,.11f,f.phase)*(1-smoothstep(.22f,.29f,f.phase));
        float2 trace=p-marks.air;
        float wing=smallWing(trace,.88f+.12f*cos(12*a))*alpha;
        wash=mix(wash,.028f,wing);
        ink=mix(ink,.058f,wing);
        if(wing>.35f)code=wing>.79f?'@':':';
        float2 antenna=turn(trace,-.17f);
        if(antenna.y< -7 && antenna.y> -15 && abs(abs(antenna.x)+.65f*(antenna.y+7))<1.25f){
            code=antenna.x<0?'\\':'/';
            ink=mix(ink,.06f,alpha);
        }
    }
    cells.write(paperCell(code,wash,ink,tint),i);
}
