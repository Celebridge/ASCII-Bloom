function amberTerrain(W,H,detail=false) {
  // A handful of cut-paper shapes drawn from the two views of the old tank.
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
    const r=rand(),shelf=detail?238+18*s(x*6):677+19*s(6*x+.34)+13*s(14*x+.3);
    if(v<shelf){
      const L=clamp(1-Math.abs((x-.5)*2.16))*.93;
      const high=clamp(1-y*1.63),amber=clamp(.95-1.52*Math.abs(x-.38)-2.1*Math.abs(y-.6));
      let c=detail?[35+26*x,25+12*x,32+12*x]:[23+60*L*high+78*amber,18+69*L*high+31*amber,27+86*L*high+19*amber];
      const letter=r<.39?' ':r<.53?'.':r<.73?',':r<.87?'·':r<.935?':':'-';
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
    let dx=ex-x,dy=ey-y,len=Math.hypot(dx,dy);
    let P=(u,a)=>[x+dx*u-dy/len*(bend*4*u*(1-u)+a),y+dy*u+dx/len*(bend*4*u*(1-u)+a)];
    let mid=[P(0,0),P(.26,0),P(.53,0),P(.78,0),P(1,0)];
    for(const s of [-1,1]){
      let side=[P(.83,s*width*.44),P(.64,s*width*.9),P(.39,s*width),P(.19,s*width*.67)];
      piece(s<0?tint1:tint2,[...mid,...side],z,1,s<0?'_-~=':'//|:');
    }
    if(width>30){
      line(mid,'gold',z,2);
      for(const v of [.26,.43,.61])line([P(v,0),P(v+.083,width*.49),P(v+.15,width*.70)],tint1,z,1);
    }
  }
  function stone(x,y,w,h,z){
    piece('ink',[[x-w,y+7],[x-w*.87,y-h*.54],[x-w*.38,y-h*.92],[x+w*.08,y-h],[x+w*.78,y-h*.79],[x+w,y-h*.18],[x+w*.69,y+14],[x,y+21]],z,1,';:+~');
    piece('stone',[[x-w*.87,y-h*.44],[x-w*.37,y-h*.9],[x+w*.16,y-h*.96],[x+w*.61,y-h*.79],[x+w*.29,y-h*.52],[x-w*.12,y-h*.38]],z,1,'+vx=:',true);
    line([[x-w*.52,y-h*.79],[x-w*.16,y-h*.965],[x+w*.186,y-h*.95]],'lit',z,4);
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
    stone(1203,374,410,660,-.4);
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
  stone(442,676,99,151,-.33);
  leaf(710,636,425,448,46,32,'clay','rust',-.28);
  leaf(643,684,466,720,23,24,'lit','ridge',-.15);
  stone(1346,657,183,301,-.47);
  leaf(1368,712,1200,322,-20,62,'ridge','tawny',-.16);
  leaf(1397,719,1484,404,14,63,'tawny','flax',-.14);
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
  arch(98,653,1.06);
  for(const [x,y,w] of [[1307,741,41],[1419,727,31],[1506,714,32]]){
    piece('shade',[[x-w*1.15,y],[x,y-17],[x+w*1.27,y-3],[x+w*.39,y+17],[x-w*.7,y+17]],.395,3);
    piece('pit',[[x-w,y],[x-.68*w,y-w*.68],[x,y-w],[x+.66*w,y-w*.76],[x+w,y],[x+.37*w,y+7],[x-w*.43,y+7]],.41,1,'@8W%');
    for(let j=0;j<7;j++){let a=(rand()-.5)*w*1.45,b=y-w*.33-rand()*w*.35;line([[x+a-6,b-4],[x+a,b],[x+a+6,b-6]],j%2?'lit':'rust',.427,2,1,'v');}
  }
  return {base,depth,key,tag};
}
