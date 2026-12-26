// A second framing of each habitat at the same character size.
// The creek lens looks along the lip of a boulder, the planted lens
// across the edge of the sand. No enlargement of the full-tank grid.
function nearTerrain(W,H,mode){
  const N=W*H,base=new Float32Array(3*N),depth=new Float32Array(N).fill(-1),key=new Uint8Array(N),tag=new Uint8Array(N);
  const {min,max,sin,cos,abs,sqrt,floor}=Math, isGreen=mode===5;
  function ink(k,rgb,ch,kind,l=1){
    base[3*k]=l*rgb[0]/255;base[3*k+1]=l*rgb[1]/255;base[3*k+2]=l*rgb[2]/255;
    tag[k]=kind;key[k]=ch.charCodeAt(0)-32;
  }
  function grain(j){j=Math.imul(j^(j>>>15),0x85ebca6b);j=Math.imul(j^(j>>>13),0xc2b2ae35);return ((j^(j>>>16))>>>0)/4294967296;}
  const noise=Float32Array.from({length:N},(_,k)=>grain(k+472));
  for(let j=0;j<H;j++)for(let i=0,k=j*W;i<W;i++,k++){
    const x=(i+.5)/W,y=(j+.5)/H,g=noise[k];
    if(y<.557-.14*x+.047*sin(7*x)){
      const top=.84+.24*x-.15*y;
      ink(k,isGreen?[20,57,45]:[21,66,82],g>.98?'.':' ',0,top);
    }else{
      const wave=sin(62*y+5*sin(x*5+1.45)+.8*cos(27*x)),fine=g>.944?"o":g>.72?":":g>.41?".":g>.22?",":" ";
      ink(k,isGreen?[162,145,89]:[111,124,116],fine,3,
        (.41+.59*y)*(.80+.28*g+.051*wave));
    }
  }
  // Tapered strokes for the leaves, their ribs and their stems.
  function blade(x,y,X,Y,bend,w,c1,c2,phase,kind=2){
    const dx=X-x,dy=Y-y,len=Math.hypot(dx*16/9,dy);
    const nx=-dy/len,ny=dx*16/9/len;
    const pad=abs(bend)+w+.01;
    for(let j=max(0,floor((min(y,Y)-pad)*H));j<min(H,(max(y,Y)+pad)*H);j++){
      for(let i=max(0,floor((min(x,X)-pad)*W));i<min(W,(max(x,X)+pad)*W);i++){
        const k=j*W+i,px=((i+.5)/W-x)*16/9,py=(j+.5)/H-y;
        const t=(px*ny-py*nx)/len;
        if(t<=0||t>=1)continue;
        const q=(px*nx+py*ny)-bend*4*t*(1-t);
        const h=w*(.09+.91*Math.pow(sin(Math.PI*t),.73))*(1.1-.24*t);
        if(abs(q)>h)continue;
        const mid=abs(q)<.0035;
        const l=mid?1.28:abs(q)>.94*h?.81:1;
        const c=(q>0)^(phase>0)?c2:c1;
        let ch=mid?(abs(dx)<.21*abs(dy)?'|':dx*dy>0?'\\':'/'):noise[k]>.35?(q*dx<0?'/':'\\'):noise[k]>.12?"'":" ";
        if(!mid&&w>.065&&abs((t*8+abs(q)/w*.57+phase)%1-.5)<.04)ch='=';
        ink(k,c,ch,kind,l);
      }
    }
  }
  function cobble(x,y,w,h,rise,light,middle,deep,seed,kind=1){
    const xmin=max(0,floor((x-w-.02)*W)),xmax=min(W,(x+w+.02)*W);
    for(let j=max(0,floor((y-h-abs(rise))*H));j<min(H,(y+h+abs(rise))*H);j++){
      for(let i=xmin;i<xmax;i++){
        const k=j*W+i,u=((i+.5)/W-x)/w,v=((j+.5)/H-y-rise*u)/h;
        const phi=abs(u*u*u)*(1+u*.14)+v*v;
        if(phi>1)continue;
        const a=v+.16*u+.09*sin(3*u+seed);
        const rim=phi>.958&&v<-.12,crest=a<-.37,lower=a>.45;
        const q=noise[k];
        const ch=rim?'_':crest?q>.73?'=':q>.3?'-':'.':lower?q>.61?'.':' ':q>.66?'_':q>.28?'.':'-';
        ink(k,crest?light:lower?deep:middle,ch,kind,rim?1.11:.961+.049*q);
      }
    }
  }
  const jade=[[85,139,61],[55,96,38]],fir=[[60,105,73],[32,71,52]],lemon=[[126,166,72],[79,130,55]];
  if(!isGreen){
    cobble(.96,.365,.405,.333,-.086,[47,84,92],[32,59,69],[21,45,57],.8);
    cobble(.805,.425,.326,.209,-.041,[126,144,125],[70,98,103],[35,58,62],1.3);
    cobble(.216,.404,.352,.359,-.113,[99,121,126],[54,79,87],[25,44,50],.4);
    cobble(.356,.555,.14,.11,.003,[111,129,124],[70,85,94],[44,59,63],.1);
    cobble(.06,.655,.268,.12,-.02,[91,101,91],[54,69,79],[43,51,57],2.3);
    cobble(.86,.655,.176,.079,-.026,[125,144,132],[62,90,98],[37,66,73],2.4);
    for(let i=0;i<9;i++)blade(.883,.62,.56+.42*grain(i+83),.01+.38*grain(i+981),.25*grain(i+183)-.085,.017,...(i%3?fir:jade),i);
  }else{
    for(let m=0;m<41;m++){
      let x=grain(548+m)*1.24-.15;
      let top=-.28+.61*grain(59+m);
      blade(x,.60+.06*cos(7*x),x+.18*grain(149+m)-.08,top,.07*sin(m*1.11),.009+.052*grain(923+m),...(m%6?[[34,73,34],[28,65,39]]:fir),m);
    }
    cobble(.076,.615,.344,.143,.032,[59,85,46],[31,55,34],[19,40,32],2,4);
    cobble(.875,.45,.241,.165,-.04,[64,101,45],[27,63,35],[18,43,32],4,4);
    blade(.05,.731,.028,.043,.043,.136,...fir,.3);
    blade(.092,.712,.48,.096,-.17,.154,...jade,2.4);
    blade(.091,.719,.631,.408,-.116,.113,...lemon,.4);
    blade(.93,.609,.567,.04,.058,.103,...fir,.12);
    blade(.89,.695,1.04,.011,-.11,.17,...jade,.72);
    blade(.993,.606,.636,.402,.092,.108,...jade,1.44);
    for(let n=0;n<19;n++){
      const x=n%2?.984:.01;
      blade(x,.833,x+(n%2?-1:1)*grain(83+n)*.242,.351+grain(693+n)*.42,.042*cos(n),.013,...(n%3?fir:jade),n);
    }
  }
  for(let n=0;n<39;n++){
    const x=grain(n+901),y=.76+.27*grain(n+321),w=.003+grain(n+491)**3*.028;
    cobble(x,y,w,w*.78,w*.23,[110,105,76],[68,72,61],[34,42,42],n);
  }
  return {base,depth,key,tag};
}
