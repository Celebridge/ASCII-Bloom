function amberTerrain(W,H,detail=false) {
  // Preserve the outline of the owner's driftwood, pod and leaf litter.
  // Shading lives in wood-grain and leaf coordinates on the fixed lattice.
  const N=W*H,base=new Float32Array(N*3),depth=new Float32Array(N),tag=new Uint8Array(N),key=new Uint8Array(N);
  const cx=W/1600,cy=H/900,clamp=v=>Math.max(0,Math.min(1,v));
  let seed=19861;
  const rand=()=>((seed=Math.imul(seed,1664525)+1013904223)>>>0)/4294967296;
  const palette={
    night:[18,15,24], tea:[55,32,41],dusk:[93,57,54],silt:[39,25,32], sky:[59,59,85],ink:[26,16,23],
    umber:[60,32,35],rust:[106,44,36],clay:[154,65,42],ridge:[193,92,51],gold:[236,142,75],paper:[251,181,104],
    pit:[17,12,18],stone:[62,40,39],lit:[132,73,53],tawny:[198,78,33],flax:[230,135,58],dark:[23,14,22],
    terra:[229,91,39],red:[170,64,34],shade:[117,51,35],lime:[225,156,80],moss:[126,88,55]
  };
  function put(i,j,col,z,typ,ch,v=1){
    if(i<0||j<0||i>=W||j>=H)return;
    const k=i+j*W,p=k*3,c=typeof col==='string'?palette[col]:col;
    base[p]=c[0]/255*v;base[p+1]=c[1]/255*v;base[p+2]=c[2]/255*v;
    key[k]=(ch||'.').charCodeAt(0)-32;depth[k]=z;tag[k]=typ;
  }
  const {abs,cos,exp,floor,ceil,hypot,min,max,sin,sqrt}=Math;
  const blend=(a,b,t)=>a+(b-a)*t;
  const bell=x=>exp(-x*x);
  const ease=(a,b,x)=>{const t=clamp((x-a)/(b-a));return t*t*(3-2*t)};
  const mark=(s,v)=>s[Math.min(s.length-1,Math.floor(clamp(v)*s.length))];
  const tex=Float32Array.from({length:65536},()=>2*rand()-1);
  const fleck=(x,y)=>tex[((y&255)<<8)+(x&255)];
  function weather(a,b){
    const i=floor(a),j=floor(b);
    const u=ease(0,1,a-i),v=ease(0,1,b-j);
    return blend(blend(fleck(i,j),fleck(i+1,j),u),blend(fleck(i,j+1),fleck(i+1,j+1),u),v);
  }
  function brush(dx,dy){
    return abs(dx)>2.5*abs(dy)?'-':abs(dy)>2*abs(dx)?'|':dx*dy<0?'/':'\\';
  }
  function curve(pts,closed=true){
    let out=[];
    for(let k=0;k<pts.length-(closed?0:1);k++){
      let at=n=>pts[closed?(n+pts.length)%pts.length:Math.max(0,Math.min(n,pts.length-1))];
      const a=at(k-1),b=at(k),c=at(k+1),d=at(k+2);
      const count=Math.ceil(Math.hypot((c[0]-b[0])*cx,(c[1]-b[1])*cy)*1.3)+3;
      for(let m=0;m<count;m++){
        const f=m/count, pos=[0,0];
        for(let n=0;n<2;n++)pos[n]=b[n]+.5*f*(c[n]-a[n]+f*(2*a[n]-5*b[n]+4*c[n]-d[n]+f*(3*(b[n]-c[n])+d[n]-a[n])));
        out.push(pos);
      }
    }
    return out;
  }
  function piece(col,pts,z,typ=1,letters='-~:;=+',raw=false){
    let points=raw?pts:curve(pts),sweep=Array.from({length:H},()=>[]),b=points[points.length-1];
    for(const a of points){
      const y0=Math.max(0,Math.ceil(Math.min(b[1],a[1])*cy-.5)),y1=Math.min(H,Math.ceil(Math.max(b[1],a[1])*cy-.5));
      for(let j=y0;j<y1;j++)sweep[j].push((b[0]+((j+.5)/cy-b[1])*(a[0]-b[0])/(a[1]-b[1]))*cx);
      b=a;
    }
    for(let j=0;j<H;j++){
      const xs=sweep[j];if(!xs.length)continue;
      xs.sort((a,b)=>a-b);
      for(let k=0;k+1<xs.length;k+=2){
        let row=(j*19)%letters.length;
        for(let i=Math.max(0,Math.ceil(xs[k]-.5));i<Math.min(W,xs[k+1]-.5);i++){
          if(rand()<.19)row=(letters.length*rand())|0;
          put(i,j,col,z,typ,letters[row],.94+rand()*.09);
        }
      }
    }
  }
  function line(pts,col,z,w=1,t=1,hint=''){
    const p=curve(pts,false);
    for(let k=0;k<p.length-1;k++){
      const [x,y]=p[k],q=p[k+1],dx=q[0]-x,dy=q[1]-y;
      const ch=hint?hint[((k/4)|0)%hint.length]:Math.abs(dx)>2.43*Math.abs(dy)?'-':Math.abs(dy)>1.65*Math.abs(dx)?'|':dx*dy<0?'/':String.fromCharCode(92);
      const a=w*(.38+.62*Math.sin(Math.PI*k/p.length));
      for(let u=-Math.floor(a*cy/2);u<=Math.floor(a*cy/2);u++)put((x*cx)|0,((y*cy)|0)+u,col,z,t,ch);
    }
  }
  for(let j=0;j<H;j++)for(let i=0;i<W;i++){
    const x=i/W,y=j/H,s=Math.sin;
    const u=x*1600,v=y*900;
    const r=rand(),shelf=detail?238+18*s(x*6):664+23*s(6*x+.34)+14*s(14*x+.3)+7*weather(x*17,32)+4*weather(x*39,12);
    if(v<shelf){
      const L=clamp(1-Math.abs((x-.5)*2.16))*.93;
      const high=clamp(1-y*1.63),amber=clamp(.95-1.52*Math.abs(x-.38)-2.1*Math.abs(y-.6));
      let c=detail?[35+26*x,25+12*x,32+12*x]:[23+60*L*high+78*amber,18+69*L*high+31*amber,27+86*L*high+19*amber];
      const window=bell((x+.16*y-.53)/.235)*bell((y-.22)/.39);
      const mist=window*(.78+.17*s(24*x+4*y)+.07*weather(x*12+y*3,y*11));
      for(let k=0;k<3;k++)c[k]=c[k]*(.76+.20*L)+mist*[22,33,36][k];
      const letter=r<.87?' ':r<.944?'.':r<.974?',':r<.99?':':'-';
      put(i,j,c,-4,0,letter==='·'?'.':letter);
    }else{
      const d=(v-shelf)/(900-shelf),x0=x+.032*s(4*x+v*.04);
      const shine=(x0>.14 && x0<.83 && v<824+21*s(x*10))?1:.79;
      const tone=(d<.15?'red':v>858+17*s(9*x)?'tawny':'terra');
      const mark=r<.48?' .::,':r<.894?'.+:;*xo':'.=o%';
      put(i,j,tone,.42,3,mark[(rand()*mark.length)|0],shine*(.88+.19*rand()));
    }
  }
  function leaf(x,y,ex,ey,bend,width,tint1,tint2,z){
    const length=hypot(ex-x,ey-y),dx=(ex-x)/length,dy=(ey-y)/length;
    const lo=palette[tint1],hi=palette[tint2],pad=width+abs(bend)+2;
    const edge=min(ey,y)-pad;
    const left=max(0,floor((min(x,ex)-pad)*cx)),right=min(W,ceil((max(x,ex)+pad)*cx));
    const bottom=min(H,ceil((max(y,ey)+pad)*cy));
    const id=(x+y)*.348;
    for(let j=max(0,floor(edge*cy));j<bottom;j++)for(let i=left;i<right;i++){
      const a=(i+.5)/cx-x,b=(j+.5)/cy-y;
      const u=(a*dx+b*dy)/length;
      if(u<0 || u>1)continue;
      const arc=4*u*(1-u);
      const grain=fleck(i+5,j+17),fold=weather(u*16,id);
      const w=width*sqrt(arc)*(.91+.11*fold+.045*grain);
      const v=(b*dx-a*dy-arc*bend)/w;
      const rim=abs(v),c=weather(u*6+2*v,id+v*4);
      if(rim>1+.06*c)continue;
      const ax=dx-dy*(bend*4*(1-2*u)/length),ay=dy+dx*(bend*4*(1-2*u)/length);
      const split=clamp(.51+.49*Math.tanh(v*9)+.15*c);
      const mid=bell(v*28),rib=u-.091*rim-.039*v*v;
      const vein=ease(.89,.99,cos(58*rib+2*fold))*ease(.08,.27,rim)*(1-rim*.66);
      const roll=ease(.2,.99,rim);
      const light=.88+.17*c+.065*grain-.24*roll+.16*fold*roll+
        .29*mid+.13*vein+.18*bell((v+.24)/.46)-.25*abs(u-.62);
      const edgeLight=ease(.88,1,rim)*(.37+.46*max(0,fold));
      const tint=lo.map((p,k)=>blend(p,hi[k],split)*light+palette.paper[k]*edgeLight*.33);
      const glyph=mid>.39 ? brush(ax,ay) : vein>.33 ? brush(ax-.80*ay*Math.sign(v),ay+.80*ax*Math.sign(v)) :
        grain>-.08?mark('.,:~+=xv',.65*light+.23*grain):brush(ax,ay);
      put(i,j,tint,z+.013*(1-rim),1,glyph);
    }
  }
  function stone(x,y,w,h,z){
    const from=max(0,floor((x-w*1.23)*cx)),to=min(W,ceil((x+w*1.23)*cx));
    for(let j=max(0,floor((y-h*1.17)*cy));j<min(H,ceil((y+.16*h)*cy));j++)for(let i=from;i<to;i++){
      const u=((i+.5)/cx-x)/w,v=((j+.5)/cy-y)/h;
      const p=u-.125*v,q=(v+.32)/.725;
      const vein=weather(p*4,v*4+z*7),grain=fleck(i,j);
      const bend=weather(u*1.64+z*3,v*2.25+1.8),chips=weather(p*17,q*19);
      const r=.55*(p*p+q*q)+.45*sqrt(p**4+q**4)+.21*bend+.073*vein+.034*chips;
      if(r>1 || v>.096+.06*bend)continue;
      const lift=sqrt(1-r);
      const light=clamp(.42*lift-.63*q+.29*p+.23*bend+.22*vein+.10*chips);
      const lode=bell((v+.37-.194*u+.09*bend+.03*vein)/.021);
      const glint=clamp(light*.95+.22*grain+.19*lode);
      const tint=[21+83*glint,17+61*glint,23+57*glint];
      put(i,j,tint,z+.047*lift,1,mark(' .,:;-+=vx%M',.16+.56*glint+.19*grain));
    }
  }
  // Wood cells are arranged on a twisted trunk, with two knots around
  // which the fibres turn. A fibre that is nearly horizontal gets a long
  // dash; its broken, exposed edge resolves into open loops and slashes.
  function heartwood(){
    const front=z=>z>=.17&&z<.273;
    const isTrunk=k=>tag[k]===1&&front(depth[k]);
    const ridgeKnots=[[378,770],[472,752],[571,730],[662,701],[729,708],[787,710],
      [849,679],[929,635],[1014,576],[1081,536],[1151,500],[1198,507],[1260,552]];
    function center(x){
      for(let n=1;n<ridgeKnots.length;n++){
        let a=ridgeKnots[n-1],b=ridgeKnots[n];
        if(x>b[0]&&n+1<ridgeKnots.length)continue;
        let s=clamp((x-a[0])/(b[0]-a[0]));
        let m=(b[1]-a[1])/(b[0]-a[0]);
        const l=n>1?ridgeKnots[n-2]:a,r=n+1<ridgeKnots.length?ridgeKnots[n+1]:b;
        const from=(b[1]-l[1])/(b[0]-l[0]),to=(r[1]-a[1])/(r[0]-a[0]);
        return [blend(a[1],b[1],s)+(b[0]-a[0])*s*(1-s)*((from-m)*(1-s)+(m-to)*s),m];
      }
    }
    for(let i=0;i<W;i++) {
      const x=(i+.5)/cx;
      if(x<350||x>1300)continue;
      const [axis,angle]=center(x);
      const width=22+66*bell((x-754)/306)+15*bell((x-692)/121);
      for(let j=ceil(416*cy);j<H;j++) {
        const k=j*W+i;
        if(!isTrunk(k))continue;
        const local=((j+.5)/cy-axis)/width;
        const w=weather(x*.011,local*3), grain=fleck(i,j);
        let stream=local+.086*w+.057*sin(x*.044+1.70*local)+.21*sin(x*.011+.88*local);
        const a=(x-736)/77, b=local-.0028*(x-736)+.17;
        const c=(x-1058)/61, d=local+.27;
        const s1=hypot(a,b*1.94),s2=hypot(c,d*1.51);
        stream+=.51*b*bell(s1*1.3)+.54*d*bell(s2);
        let ring=stream*22+1.45*weather(x*.019+213,stream*8);
        const knot=min(s1,s2);
        ring=blend(ring,33*knot+.5*w,1-ease(.22,.79,knot));
        const strand=sin(ring)+.58*cos(2*ring+.44*w)+.33*sin(3*ring+.92*w);
        const pores=weather(x*.052,81*stream);
        const split=bell((sin(3.5*stream+.53*w+.71*sin(x*.014))+.20*pores)*9)*ease(-.36,.51,w);
        const cap=bell((local+.48+.14*w)/.32);
        const core=bell((local-.066)/.80);
        const edge=(1-ease(.01,.17,knot))+.18*ease(.3,.68,local);
        const scar=ease(.70,1.02,strand)*ease(-.2,.74,w+pores*.52);
        const depthShade=clamp(.11+.28*core+.31*cap+.118*strand+.098*w+.041*pores+
            .041*grain+.21*scar-.33*split-.43*edge);
        const colour=[28+203*depthShade,15+74*depthShade+54*scar,20+40*depthShade+21*scar];
        for(let c=0;c<3;c++)base[3*k+c]=blend(base[3*k+c],colour[c]/255,.78);
        const along=angle+.18*cos(x*.06+local*4)+.65*exp(-knot*2.1)*Math.sign(b);
        key[k]=(grain>.14 || strand>.65 ? brush(1,along) :
            mark("..,:;+-=~vrxso%",.32+.55*depthShade+.21*grain)).charCodeAt(0)-32;
        depth[k]+=.067*core+.017*strand;
      }
    }
  }

  // Short fractured branches and their fibres follow the split in the
  // parent trunk. The lower edge is cut in shadow, the upper edge is wet.
  function spur(pts,wide,tip,z,strength,seed) {
    const axis=curve(pts,false);
    let last=-1;
    for(let q=0;q<axis.length-1;q++){
      const u=q/(axis.length-1);
      const a=axis[q],b=axis[q+1],len=hypot(b[0]-a[0],b[1]-a[1]);
      if(!(len>0))continue;
      const dx=(b[0]-a[0])/len,dy=(b[1]-a[1])/len;
      const radius=blend(wide,tip,u)*(.86+.14*cos(9*u+seed)+.07*weather(17*u,seed));
      for(let j=max(0,floor((a[1]-radius)*cy));j<min(H,ceil((a[1]+radius)*cy));j++)
      for(let i=max(0,floor((a[0]-radius)*cx));i<min(W,ceil((a[0]+radius)*cx));i++) {
        const x=(i+.5)/cx-a[0],y=(j+.5)/cy-a[1],along=x*dx+y*dy;
        if(along<-.64/cy||along>len+.55/cy)continue;
        const t=(y*dx-x*dy)/radius;
        const f=weather(12*u,5*t+seed);
        if(abs(t)>1+.12*f)continue;
        const light=clamp(.38-.29*t+.22*f+.12*sin(19*t+f*3)+.09*fleck(i,j));
        const c=light*strength;
        const letter=light>.47?brush(dx,dy):mark('...::;~+=x',c);
        const k=i+W*j;
        if(k===last||tag[k]===1&&depth[k]>z)continue;
        last=k;
        const blendIn=ease(-.08,.22,u);
        const p=[31+172*c,15+80*c,20+36*c];
        if(tag[k]===1)for(let l=0;l<3;l++)p[l]=blend(base[k*3+l]*255,p[l],blendIn);
        put(i,j,p,z,1,letter);
      }
    }
  }
  function fallen(x,y,w,h,side,z,offset) {
    for(let j=max(0,floor((y-h)*cy));j<min(H,ceil((y+h)*cy));j++)
    for(let i=max(0,floor((x-w)*cx));i<min(W,ceil((x+w)*cx));i++){
      const u=(i/cx-x)/w;
      const t=(j/cy-y)/h;
      const n=weather(13*u+offset,t+4);
      const keel=.19+.26*sin(3.14*u-.13*offset)-.79*u*u;
      const a=t-keel;
      const b=clamp(1-u*u);
      const v=a/(max(.01,b**.62));
      if(v<-.67+.06*n||v>.58+.044*n)continue;
      const vein=ease(.87,1,cos(34*u+4.7*abs(v)+offset))*bell(v*2.4);
      const rim=bell((v+.55)*11.);
      const f=weather(u*5+101*offset,v*5);
      const light=clamp(.53+.19*side*u+.21*sin(v*6+u)+.09*f+.25*vein+.20*rim+.04*fleck(i,j));
      const pigment=[32+197*light,16+110*light,22+33*light];
      put(i,j,pigment,z+.06*v,1,rim>.15?'~':vein>.14?(v<0?'/':'\\'):mark(' .:-~+=os',.8*light+.18*fleck(i,j)));
    }
    const p=u=>[x+u*w,y+h*(.19+.26*sin(3.14*u-.13*offset)-.79*u*u)];
    line([p(-.98),p(-.61),p(-.37),p(-.14),p(.28),p(.65),p(.9)],'flax',z+.038,2.5);
  }
  function arch(x,y,r){
    function P(a){return a.map(p=>[x+p[0]*r,y+p[1]*r])}
    const z=.278;
    piece('shade',P([[-7,101],[86,106],[194,80],[244,60],[229,45],[94,34],[1,61]]),z,3,'..:-');
    piece('pit',P([[2,84],[78,99],[124,72],[213,50],[230,44],[212,14],[132,-2],[35,34]]),z,1,':..');
    piece('rust',P([[147,21],[224,45],[220,50],[183,42],[123,39],[89,56]]),z);
    piece('clay',P([[0,87],[5,47],[47,12],[118,-6],[174,-5],[217,17],[239,49],[222,50],[191,32],[150,32],[112,51],[79,105]]),z,1,';vcx+*ir');
    piece('gold',P([[57,98],[96,47],[150,14],[187,12],[215,29],[234,48],[194,29],[166,26],[118,45],[81,100]]),z,1,'+oX~');
    piece('moss',P([[1,85],[11,36],[63,9],[138,-4],[173,1],[121,19],[80,49],[54,93]]),z,1,':ir+=~');
    line(P([[0,82],[20,31],[78,4],[146,-7],[190,2]]),'paper',z,6*r);
    line(P([[80,101],[108,57],[157,29],[195,29],[220,46]]),'lime',z,4*r);
    for(let k=0;k<26;k++){
      let a=10+rand()*148,f=rand(),b=17-.14*a+f*Math.max(4,68-a*.44);
      let d=3+rand()*6;
      if(a>100&&b>26)continue;
      line(P([[a,b],[a+d,b-d*.8],[a+d*1.5,b-1.1*d]]),k%4===0?'gold':'umber',z,2.5*r,1,'vi/');
    }
  }
  if(detail){
    stone(1371,420,437,545,-.4);
    leaf(880,390,1680,305,93,140,'clay','ridge',-.08);
    arch(-413,198,5.68);
    return {base,depth,key,tag};
  }
  // Widely separated short strokes describe the meniscus below the lamp.
  for(let k=0;k<84;k++){
    let j=1+floorInt(rand()*H*.078),i=floorInt((.17+.64*rand())*W),l=2+rand()*23;
    for(let s=0;s<l;s++)put(i+s,j,[122,142,177],-4,0,s%4?'~':'=',(.35+.48*rand())*(1-.55*j/(.08*H)));
  }
  function floorInt(x){return x|0}
  // Distant spindly stems and handfuls of amber leaves.
  for(const [x,y,dx,dy,w] of [[1112,512,-391,-294,11],[1047,518,72,-342,13],[1086,426,141,-192,8]]){
    const q=(u,n)=>[x+dx*u+n*Math.sin(u*8),y+dy*u+n*Math.cos(u*8)];
    line([q(0,0),q(.34,20),q(.7,10),q(1,10)],'umber',-.6,w);
    for(let i=0;i<7;i++){
      const a=q(.37+.091*i,12),len=.55+.48*rand();
      leaf(...a,a[0]+(i%2?1:-1)*(50+rand()*35)*len,a[1]-(27+rand()*34)*len,6,20*len,'rust',i===3?'ridge':'lit',-.57);
    }
  }
  stone(442,676,106,138,-.33);
  stone(356,696,49,63,-.20);
  stone(512,685,43,67,-.24);
  leaf(710,636,425,448,46,32,'clay','rust',-.28);
  leaf(643,684,466,720,23,24,'lit','ridge',-.15);
  stone(1352,652,189,246,-.47);
  leaf(1368,712,1200,322,-20,62,'ridge','tawny',-.16);
  leaf(1397,719,1484,404,14,63,'tawny','flax',-.14);
  fallen(1297,676,165,81,1,-.10,1.1);
  piece('pit',[[411,755],[845,655],[1231,520],[1350,663],[1240,736],[869,737],[700,790]],-.13);
  piece('shade',[[389,795],[770,805],[1180,740],[1297,735],[1166,709],[769,728]],.17,3,';:..');
  // Jagged rear crown, then the open arch and the long twisted trunk.
  piece('umber',[[590,731],[674,622],[766,599],[823,583],[794,544],[835,519],[800,468],[899,455],[941,469],[1021,441],[1111,469],[1168,510],[1238,554],[1277,612],[1108,688],[884,647]],-.023);
  piece('rust',[[765,599],[846,517],[805,473],[880,459],[953,475],[1033,439],[1099,488],[935,536],[868,583]],-.014,1,'=~:;');
  piece('ridge',[[807,473],[917,460],[960,466],[1029,443],[993,469],[935,480],[838,492]],.01,1,'~=+*');
  for(const p of [[[828,519],[900,503],[988,491],[1078,460]],[[801,562],[874,534],[925,545],[1005,511]],[[660,649],[765,604],[826,611],[896,594]]])line(p,'clay',.018,6);
  piece('dark',[[375,773],[441,723],[528,699],[591,677],[672,624],[769,629],[842,639],[874,597],[951,552],[1038,518],[1110,475],[1193,464],[1230,490],[1281,562],[1255,557],[1232,601],[1205,555],[1151,523],[1109,561],[1061,649],[1004,704],[887,735],[764,797],[599,813],[484,795]],.182,1,'-~=;');
  piece('rust',[[377,773],[483,706],[578,680],[686,627],[777,643],[849,620],[901,580],[1012,540],[1115,482],[1191,462],[1254,517],[1204,504],[1130,529],[1067,593],[983,633],[886,711],[779,759],[654,773],[542,756],[474,783]],.213,1,'=~~+');
  piece('clay',[[398,759],[568,690],[666,634],[804,653],[886,605],[959,560],[885,645],[833,687],[711,682],[599,698],[495,755]],.238,1,'=-~=i');
  piece('tawny',[[743,699],[851,675],[961,585],[1039,538],[1116,481],[1190,468],[1217,492],[1159,485],[1102,509],[1009,581],[930,664],[849,698]],.252,1,'~=//');
  piece('umber',[[447,778],[518,734],[603,739],[709,756],[790,731],[931,654],[886,702],[783,785],[645,797],[534,775]],.258);
  line([[551,730],[632,706],[727,726],[815,725],[936,646],[1029,560],[1141,489],[1182,489]],'ridge',.265,11);
  line([[595,665],[687,642],[780,660],[848,646],[890,613]],'gold',.267,6);
  line([[975,576],[1066,519],[1137,477],[1194,470],[1230,498]],'gold',.26,7);
  line([[484,756],[527,744],[581,752],[705,785],[834,738]],'rust',.271,6);
  piece('rust',[[1138,558],[1178,602],[1252,615],[1234,628],[1153,626],[1114,657]],.14,1,'~--/');
  piece('tawny',[[1118,680],[1188,720],[1276,700],[1356,645],[1348,682],[1293,722],[1187,746],[1129,726]],.28,1,'/~i');
  line([[1121,683],[1183,718],[1267,705],[1355,646]],'lime',.29,6);
  heartwood();
  fallen(1264,686,152,65,1,.136,1.2);
  spur([[918,590],[968,528],[1012,502],[1057,460],[1139,430],[1188,439]],19,1.4,.19,.82,24);
  spur([[840,532],[884,471],[934,459],[967,473],[1010,444]],15,1.5,.041,.83,25);
  spur([[1055,546],[1127,489],[1183,462],[1225,481],[1248,507],[1288,515]],18,2.7,.29,1.05,19);
  spur([[1177,482],[1211,513],[1226,542],[1234,584],[1254,605]],13,3,.31,.79,20);
  spur([[1118,519],[1178,505],[1207,527],[1217,546],[1210,560]],10,2.6,.30,.92,21);
  spur([[1169,519],[1195,578],[1170,643],[1128,669],[1093,711]],19,1.1,.29,.65,22);
  spur([[603,738],[573,743],[510,751],[488,782],[443,797]],14,1.4,.351,.75,27);
  spur([[536,758],[472,759],[432,777],[378,779],[351,786]],9,1.3,.341,.96,36);
  spur([[828,740],[777,797],[736,800],[695,824],[651,829]],13,1.3,.382,.74,37);
  arch(98,653,1.06);
  for(const [x,y,w] of [[1307,741,41],[1419,727,31],[1506,714,32]]){
    piece('shade',[[x-w*1.15,y],[x,y-17],[x+w*1.27,y-3],[x+w*.39,y+17],[x-w*.7,y+17]],.395,3);
    piece('pit',[[x-w,y],[x-.68*w,y-w*.68],[x,y-w],[x+.66*w,y-w*.76],[x+w,y],[x+.37*w,y+7],[x-w*.43,y+7]],.41,1,'@8W%');
    for(let j=0;j<7;j++){let a=(rand()-.5)*w*1.45,b=y-w*.33-rand()*w*.35;line([[x+a-6,b-4],[x+a,b],[x+a+6,b-6]],j%2?'lit':'rust',.427,2,1,'v');}
  }
  return {base,depth,key,tag};
}
