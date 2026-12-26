function haoliangTerrain(W,H) {
  const N=W*H, ar=16/9, tau=2*Math.PI;
  const {abs,min,max,sin,cos,sqrt,floor,exp,pow,atan2}=Math;
  const clip=(x,l=0,h=1)=>x<l?l:x>h?h:x, sq=x=>x*x;
  const mix=(a,b,t)=>a+(b-a)*t;
  function fade(a,b,v){const t=clip((v-a)/(b-a));return t*t*(3-2*t)}
  function randomizer(n) {
    return ()=>{n=(Math.imul(n,1664525)+1013904223)>>>0;return n/4294967296};
  }
  const beads=randomizer(60812), noiseKey=randomizer(90384);
  const noiseMap=Float32Array.from({length:65536},()=>2*noiseKey()-1);
  function noise(x,y){
    const a=floor(x),b=floor(y),i=a&255,j=b&255,u=(a+1)&255,v=(b+1)&255;
    x-=a;y-=b;x*=x*(3-2*x);y*=y*(3-2*y);
    return mix(mix(noiseMap[(j<<8)+i],noiseMap[(j<<8)+u],x),mix(noiseMap[(v<<8)+i],noiseMap[(v<<8)+u],x),y);
  }
  const bed=new Float32Array(N), depth=new Float32Array(N), shade=new Uint8Array(N);
  const mark=new Uint8Array(N), grain=Float32Array.from({length:N},beads);
  const grain2=new Float32Array(N);
  const soil=new Float32Array(W), rough=new Float32Array(N),streak=new Int32Array(N);
  const grass=[],dust=[],bubbles=[];
  const bot=randomizer(194181);
  const code=s=>s.charCodeAt(0)-32,raySpace=code(' '),slopeUp=code('/'),slopeDown=60;
  const loam='.:;*+x/~=!oa3M%8',woodT='.:;~=+!(|i/xvI#%',leafT='.:;|~:+=/rvaxuMW';
  const dash=code('-'),tilde=code('~'),pole=code('|'),dot=code('.');
  function mineral(x,y,rx,ry,z,angle,id){
    const ca=cos(angle),sa=sin(angle);
    const l=max(0,floor((x-rx*1.32)*W)),r=min(W,(x+rx*1.32)*W);
    const top=max(0,floor((y-ry-rx*.83)*H)),bottom=min(H,(y+ry+rx*.83)*H);
    for(let j=top;j<bottom;j++)for(let i=l;i<r;i++){
      let k=i+j*W;
      if(z<depth[k])continue;
      let u=((i+.5)/W-x),v=((j+.5)/H-y);
      const xx=(u*ca+v*sa/ar)/rx,yy=(v*ca-u*sa*ar)/ry;
      const small=noise(xx*11+id,yy*6)+.46*noise(xx*31,yy*18+id);
      const chip=.10*noise(xx*3.4,yy*2.6+id*6)+.034*small;
      const placard=.89+.172*noise(xx*1.67+22*id,yy*1.06);
      const radius=max(abs(xx*.92+yy*.28),abs(xx*.36-yy*.95),abs(.87*yy+.58*xx),abs(.85*xx-.54*yy));
      if(radius>placard+chip)continue;
      const plane=.43-.45*yy+.15*xx+.20*noise(xx*3.8-yy,yy*3.5+id)+.11*small;
      const wet=fade(.44,.83,plane)*fade(.3,1,radius);
      const tone=.025+.126*clip(plane)+.112*wet+.085*grain[k]*clip(plane+.2);
      const vein=max(0,1-14*abs(noise(2.3*xx+2.8*yy,yy*1.2+id)+.18*small));
      bed[k]=tone*(.65+.48*bot())+.05*vein;
      mark[k]=code(loam[clip(floor(plane*9+grain[k]*4),0,loam.length-1)]);
      depth[k]=z;shade[k]=2;
    }
  }
  function branch(pts,r0,r1,z,id){
    let total=0;const arc=[];
    for(let seg=0;seg<pts.length-1;seg++){
      const a=pts[max(0,seg-1)],b=pts[seg],c=pts[seg+1],d=pts[min(seg+2,pts.length-1)];
      const n=1+Math.ceil(1.6*H*Math.hypot(ar*(c[0]-b[0]),c[1]-b[1]));
      for(let s=0;s<n;s++){
        const u=s/n;
        let p=[0,0];
        for(let k=0;k<2;k++)
          p[k]=b[k]+.5*u*(c[k]-a[k]+u*(2*a[k]-5*b[k]+4*c[k]-d[k]+u*(3*(b[k]-c[k])+d[k]-a[k])));
        if(arc.length){const q=arc[arc.length-1];total+=Math.hypot(ar*(p[0]-q[0]),p[1]-q[1])}
        p.push(total);arc.push(p);
      }
    }
    for(let n=0;n<arc.length;n++){
      let p=arc[n],a=arc[max(0,n-1)],b=arc[min(arc.length-1,n+1)];
      let dx=(b[0]-a[0])*ar,dy=b[1]-a[1];
      const len=Math.hypot(dx,dy)||1;dx/=len;dy/=len;
      let u=p[2]/total,w=mix(r1,r0,pow(1-u,1.21))*(.97+.155*noise(id,u*12)+.08*sin(u*38));
      const half=1.1*w;
      for(let j=max(0,floor((p[1]-half)*H));j<min(H,(p[1]+half)*H+.5);j++)
        for(let i=max(0,floor((p[0]-half/ar)*W));i<min(W,(p[0]+half/ar)*W+.5);i++){
          const k=i+j*W;
          let x=((i+.5)/W-p[0])*ar,y=(j+.5)/H-p[1];
          const cross=(dx*y-dy*x)/w,along=(x*dx+y*dy);
          if((abs(along)>1/H && n>0&&n<arc.length-1)||z<depth[k]||abs(cross)>1.08)continue;
          const roughness=grain[k]*.077;
          if(abs(cross)>1+roughness || ((n===0||n===arc.length-1)&&x*x+y*y>w*w))continue;
          let bark=sin(12*cross+3.7*noise(5*u+id,cross)+u*3)+.6*sin(23*cross+4*noise(1.4+id,cross*1.6+u*3));
          const top=clip(.44-.64*cross*dx+.19*cross*dy+.31*noise(14*u,id+cross)+.12*bark);
          let edge=fade(.76,1.,abs(cross))*(.50+.5*noise(u*22,id));
          bed[k]=.026+.196*top*top+top*(.157*grain[k]+.062*bark)+.087*edge;
          mark[k]=abs(bark)>.86?(abs(dx)>.84?dash:(dx*dy>0?slopeDown:slopeUp)):code(woodT[clip(floor(top*8+grain[k]*5),0,woodT.length-1)]);
          depth[k]=z;shade[k]=3;
        }
    }
  }
  function grove(x,y,height,radius,n,z,brightness,fan,thickness,tilt=0){
    for(let j=0;j<n;j++){
      const wind=bot()*tau, f=(j+.5)/n*2-1;
      const bx=x+radius*(bot()-.5),by=y+bot()*.045;
      const dx=height*(f*fan+tilt)*(.35+.44*bot())/ar;
      const h=height*(.41+.59*bot())*(1-.33*f*f);
      const width=thickness*(.46+.7*bot());
      grass.push({bx,by,dx,h,width,z:z+bot()*.065,wind,shade:brightness*(.45+.55*bot()),twist:bot()-.42,
        curve:(bot()-.5)*height*.35,flex:bot()*.6+.65});
    }
  }
  function landscape(){
    for(let i=0;i<W;i++){
      const x=(i+.5)/W;
      soil[i]=.826+.043*sin(4.11*x+.63)-.064*sq(x-.54)+.022*noise(12*x,.49)+.008*noise(46*x,9);
    }
    for(let j=0;j<H;j++){
      for(let i=0;i<W;i++){
        const x=(i+.5)/W,y=(j+.5)/H,k=i+j*W;
        const r=grain[k],f=noise(3.6*x+.4,5*y),d=noise(13*x,11*y+.2);
        const veil=exp(-sq((x-.49)/.457)-sq((y-.237)/.548));
        let m=.035+.120*veil+.017*f+.010*d;
        const banks=fade(.34,.88,y)*(.52+.48*abs(2*x-1));
        const mist=noise(5*x+4,3.4*y)+.56*noise(11*x-2*y,9*y);
        m+=banks*(.014+.016*mist);
        m+=.060*exp(-sq((x-.62)*3.6)-sq((y-.66)*6));
        bed[k]=m+.004*r;
        rough[k]=.45*f+.42*d+.13*(r-.5);
        grain2[k]=.37+.39*noise(x*18+3.7,y*8)+.24*noise(x*34,y*21);
        depth[k]=-10;
        streak[k]=clip(floor(W*(x+.286*y+.012*f+.005*d+.002*r)),0,2*W);
        if(y>soil[i]){
          const v=(y-soil[i])/(1-soil[i]);
          const n=noise(x*49,y*139);
          const m=clip(.67+.18*f+.17*n+.21*d+.33*(r-.5));
          const shine=exp(-sq((x-.54)/.275))*(1-fade(.16,.99,v));
          bed[k]=.031+(.093+.250*shine)*m*(.50+.68*r);
          depth[k]=mix(-.66,.57,v);shade[k]=1;
          mark[k]=code(loam[clip(floor(2+5*m+4*n+2*r),0,loam.length-1)]);
        }
      }
    }
    // A root arch, its broken antlers and a second bank across an open sand bar.
    const br=(p,a,b,z)=>branch(p,a,b,z,3+bot()*83);
    br([[-.12,.98],[.025,.854],[.112,.783],[.194,.758],[.301,.771],[.362,.737],[.397,.707]],.054,.002,-.34);
    br([[-.09,.905],[.074,.843],[.167,.87],[.257,.865],[.293,.847],[.342,.863]],.064,.004,-.08);
    br([[-.07,.96],[.061,.81],[.128,.711],[.186,.593],[.236,.526],[.269,.436],[.292,.392],[.314,.349]],.073,.0018,-.09);
    br([[.134,.71],[.175,.612],[.235,.563],[.311,.576],[.356,.552],[.381,.556]],.033,.002,-.065);
    br([[.235,.561],[.295,.548],[.327,.505],[.356,.49]],.011,.0016,-.06);
    br([[.233,.526],[.247,.472],[.246,.417],[.258,.374]],.011,.0012,-.07);
    br([[.133,.704],[.137,.625],[.11,.558],[.106,.502],[.079,.441],[.083,.382]],.029,.0017,-.03);
    br([[.112,.567],[.097,.527],[.058,.494],[.034,.45]],.011,.0017,-.02);
    br([[.014,.859],[.127,.782],[.161,.75],[.228,.733],[.278,.679],[.288,.636]],.048,.003,.01);
    br([[.168,.748],[.222,.73],[.266,.747],[.324,.733]],.013,.001,.021);
    br([[.03,.842],[.085,.775],[.155,.821],[.202,.858],[.277,.894],[.315,.884]],.032,.0017,.2);
    br([[.951,.898],[.892,.814],[.822,.764],[.794,.683],[.747,.629],[.729,.594]],.037,.002,-.24);
    br([[.826,.77],[.808,.716],[.773,.692],[.731,.694]],.013,.001,-.235);
    br([[.808,.716],[.788,.64],[.79,.578]],.011,.001,-.231);
    const rocks=[[.051,.898,.138,.109,.32,-.31],[.147,.898,.065,.058,.39,.29],
      [.247,.930,.06,.051,.40,-.13],[.29,.89,.031,.028,.31,.05],
      [.909,.826,.128,.125,.05,.27],[.871,.829,.067,.133,.065,-.47],
      [.808,.872,.096,.067,.145,-.09],[.767,.89,.042,.039,.28,-.63],
      [.99,.90,.085,.095,.42,.42],[.936,.938,.088,.092,.49,.45],
      [.729,.871,.044,.042,.02,.09],[.681,.883,.017,.011,.24,-.11]];
    rocks.forEach((v,k)=>mineral(...v,k+1));
    for(let n=0;n<146;n++){
      let x=bot(),h=.002+pow(bot(),4)*.016;
      const y=soil[floor(x*W)]+.025+.154*bot();
      mineral(x,y,h*(.54+.71*bot()),h,.2+(y-.90)*4,bot()-.5,17+n);
    }
    grove(.016,.83,.57,.148,24,-.29,.117,.94,.018,.03);
    grove(.093,.84,.26,.089,19,.07,.178,1.25,.021,-.12);
    grove(.165,.853,.188,.06,16,.14,.171,1.32,.019,.29);
    grove(.204,.844,.115,.036,7,.15,.21,1.13,.016,.25);
    grove(.93,.855,.534,.127,31,-.26,.171,.82,.018,-.07);
    grove(.861,.863,.31,.085,17,-.17,.22,.92,.027,-.28);
    grove(1.013,.926,.476,.118,23,.14,.119,.88,.024,-.07);
    grove(.752,.872,.158,.052,12,.166,.175,1.08,.016,-.29);
    grove(.903,.943,.184,.075,14,.45,.19,1.27,.027,-.19);
    grove(.039,.975,.246,.09,18,.57,.176,1.23,.033,.42);
    grove(.279,.952,.109,.038,10,.55,.18,.96,.012,-.25);
    grove(.699,.94,.097,.039,9,.46,.175,1.35,.014,.37);
    for(let n=0;n<460;n++)dust.push({x:bot(),y:bot(),z:bot(),phase:bot()*tau,g:bot()});
    for(let n=0;n<35;n++)bubbles.push({x:(n%3?.221:.857)+(bot()-.5)*.035,y:bot(),t:bot()*16,s:bot(),ph:bot()*tau});
  }
  landscape();
  // Quantize once at build time. Keep the reed, bubble and mote parameters
  // as floats so that they continue to move freely at display time.
  if(grass.length!==200||dust.length!==460||bubbles.length!==35)throw Error("Bad scenery");
  const out=new Uint8Array(N*10+(200*11+460*5+35*5)*4);
  const data=new DataView(out.buffer);
  let cursor=0;
  const put=value=>{data.setFloat32(cursor,value,true);cursor+=4};
  for(const q of grass)for(const v of [q.bx,q.by,q.dx,q.h,q.width,q.z,q.wind,q.shade,q.twist,q.curve,q.flex])put(v);
  for(const d of dust)for(const v of [d.x,d.y,d.z,d.phase,d.g])put(v);
  for(const b of bubbles)for(const v of [b.x,b.y,b.t,b.s,b.ph])put(v);
  for(let k=0;k<N;k++,cursor+=10){
    data.setUint16(cursor,Math.round(clip(bed[k])*65535),true);
    data.setInt16(cursor+2,Math.round(depth[k]*3000),true);
    data.setUint16(cursor+4,streak[k],true);
    out[cursor+6]=mark[k];out[cursor+7]=shade[k];
    data.setInt8(cursor+8,Math.round(clip(rough[k],-1,1)*127));
    data.setInt8(cursor+9,Math.round(clip(grain2[k],-1,1)*127));
  }
  return out;
}
