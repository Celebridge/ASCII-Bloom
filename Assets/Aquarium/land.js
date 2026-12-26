function bakeScenery(W,H,dest,index){
  const N=W*H,field=index>=4?nearTerrain(W,H,index):index===1?creekTerrain(W,H):index===2?gardenTerrain(W,H):amberTerrain(W,H,index===3);
  const {base,depth,key,tag}=field;
  if(key.length!==N||base.length!==3*N)throw Error('grid');
  for(let k=0;k<N;k++){
    const p=k*6;
    for(let j=0;j<3;j++)dest[p+j]=Math.min(255,Math.max(0,Math.round(base[3*k+j]*255)));
    dest[p+3]=key[k];dest[p+4]=Math.min(127,Math.max(-127,Math.round(depth[k]*100)));
    dest[p+5]=tag[k];
  }
}
