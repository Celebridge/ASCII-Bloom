// ASCII Bloom | Pixel camera. Shared by the interactive viewer and offline renders.
// All lengths below are in M. Null rays lie in the plane through the camera,
// one sample on the sensor and the origin. The material lives in a 3D disk.
function createOrbit(){
  const {sin,cos,atan2,hypot,PI,sqrt,floor,round,min,max,exp,log} = Math;
  const tau=2*PI,rad=PI/180,bc=sqrt(27),period=12;
  const N=3800,step=148,stride=step*3+2;
  const table=new Float32Array((N+1)*stride);
  function smooth(a,b,x){let z=min(1,max(0,(x-a)/(b-a)));return z*z*(3-2*z)}
  // u = M/r. Integrate u'' = 3u² - u once for each impact parameter, with
  // 4th-order Runge–Kutta. No image, texture, or pre-rendered sprite inputs.
  const h=PI/step;
  function acc(u){return u*(3*u-1)}
  for(let j=1;j<=N;j++){
    let u=0,v=1000/(bc*j);
    for(let k=1;k<stride;k++){
      let a1=acc(u), v2=v+.5*h*a1,a2=acc(u+.5*h*v);
      let v3=v+.5*h*a2,a3=acc(u+.5*h*v2);
      let v4=v+h*a3,a4=acc(u+h*v3);
      u+=h/6*(v+2*(v2+v3)+v4);
      v+=h/6*(a1+2*(a2+a3)+a4);
      if(u<=0)break;
      if(u>=.5){table.fill(.5,j*stride+k,(j+1)*stride);break;}
      table[j*stride+k]=u;
    }
  }
  function sample(b,t) {
    const i=b|0,q=t|0,fx=b-i,fy=t-q,base=i*stride+q;
    const u0=table[base]+(table[base+1]-table[base])*fy;
    const u1=table[base+stride]+(table[base+stride+1]-table[base+stride])*fy;
    return u0+(u1-u0)*fx;
  }
  function field(n,quality=0) {
    const ss=quality|| (n<=16?7:n<=32?4:n<=64?2:2);
    const n2=n*n, size=n2*ss*ss, light=new Float32Array(n2);
    const hits=new Float32Array(size*3*4), ring=new Float32Array(n2);
    const out=new Uint8Array(n2);
    const small=smooth(58,16,n),tiny=smooth(40,16,n);
    const jitter=new Float32Array(n2);
    const dither=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5];
    let prevEl,prevRoll,len=0;
    for(let k=0;k<n2;k++) jitter[k]=(dither[(k&3)+4*((k/n|0)&3)]-7.5)/16;
    function trace(elevation,roll){
      if(prevEl===elevation&&prevRoll===roll)return;
      prevEl=elevation;prevRoll=roll;len=0;
      ring.fill(0);
      const ca=cos(rad*roll),sa=sin(rad*roll);
      const se=sin(elevation*rad),ce=cos(elevation*rad);
      const z=1/(n*(.19+.015*tiny)), coverage=1/(ss*ss);
      const shift=.037*cos(elevation*rad);
      for(let j=0;j<n*ss;j++){
        const y=((j+.5)/ss-n*(.5+shift))*z;
        for(let i=0;i<n*ss;i++){
          const x=((i+.5)/ss-n*.5)*z;
          const d=hypot(x,y);
          if(d<.02||d>2.58) continue;
          const k=(j/ss|0)*n+(i/ss|0);
          const ex=(x*ca-y*sa)/d,ey=(x*sa+y*ca)/d;
          const ringD=(d-1.0)/(.035+.016*small);
          ring[k]+=coverage*(exp(-ringD*ringD)*(1.35+.13*small)+.065*exp(-.11*ringD*ringD));
          // Rotate the observer above the accretion plane. Successive plane
          // intersections are half an orbit apart along the bent light ray.
          const phi=atan2(se,ey*ce),sn=sin(phi),cs=cos(phi);
          const impact=d*1000, base=phi/h;
          for(let order=0;order<3;order++){
            const u=sample(impact,base+order*step);
            if(u<1/11.68||u>1/5.96)continue;
            const r=1/u;
            const az=atan2(-ce*cs-ey*se*sn,ex*sn)+order*PI;
            const l=log(r/6);
            const fall=smooth(5.96,6.27,r)*smooth(11.68,10.53,r)*(.41+.65*exp(-1.6*l));
            const approach=1-(.50-.28*small)*ex*ce*sqrt(6/r);
            const gain=order===0?1+small*.62*smooth(.24,.94,-sin(az)):(order===1?.46-.36*small:.1-.09*small);
            hits[len++]=k;hits[len++]=l;hits[len++]=az;
            hits[len++]=coverage*fall*approach*gain;
          }
        }
      }
    }
    function render(elevation,roll,seconds){
      trace(elevation,roll);
      light.set(ring);
      const t=tau*(seconds/period);
      for(let i=0;i<len;i+=4){
        const k=hits[i], l=hits[i+1], a=hits[i+2];
        const inner=1-smooth(.08,.58,l);
        const curl=.58*sin(3*a+4*t+8*l)+.28*sin(8*a+10*t+12*l);
        const filament=.5+.5*cos(30*l-1+curl+.6*sin(2*a+3*t-4*l));
        const ribbon=.5+.5*cos(3*a+3*t+10*l+.4*sin(5*a+6*t));
        const edge=exp(-((l-.076)**2)*430);
        const knots=(.5+.5*cos(4*a+7*t-13*l))**3*inner+(.5+.5*cos(3*a+2*t-15*l))**3*(1-inner);
        const strand=.5+.5*cos(64*l+curl+.4*sin(3*a+5*t-6*l));
        const energy=.10+.88*edge+.96*filament**3+.32*strand**4+.58*knots;
        light[k]+=hits[i+3]*energy*(.53+.70*ribbon);
      }
      for(let k=0;k<n2;k++){
        let value=1-exp(-light[k]*(1.93+.32*small));
        value+=.16*jitter[k]*(1-small)*smooth(0,.1,value);
        value=(value-.074-.076*small)*(1.21+.25*small);
        out[k]=min(7,max(0,round(7*value)));
      }
      return out;
    }
    return {render};
  }
  return {field,period};
}
if(typeof module!=="undefined"&&module.exports)module.exports=createOrbit;

// A closed, eased camera path. Angles are in degrees above the disk and
// counterclockwise on the screen. Disk rotation is independent of the camera.
function cameraAt(seconds) {
  const x=((seconds%12)+12)%12;
  const stops=[[0,16,18],[1.1,16,18],[4.9,48,18],[5.4,48,18],[9.7,6,5],[10,6,5],[12,16,18]];
  for(let i=1;i<stops.length;i++){
    const a=stops[i-1],b=stops[i];
    if(x<=b[0]){
      const f=(x-a[0])/(b[0]-a[0]),u=f*f*(3-2*f);
      return [a[1]+u*(b[1]-a[1]),a[2]+u*(b[2]-a[2])];
    }
  }
}
if(typeof module!=="undefined"&&module.exports)module.exports.cameraAt=cameraAt;
