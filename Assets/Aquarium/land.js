function bakeScenery(W,H,dest,index){
  const N = W*H;
  let field;
  switch (index) {
    case 0: case 3: field = amberTerrain(W,H,index===3); break;
    case 1: field = creekTerrain(W,H); break;
    case 2: field = gardenTerrain(W,H); break;
    case 4: case 5: field = nearTerrain(W,H,index); break;
    // Grid 6 is the separate, monochrome Haoliang cell format.
    case 7: field = iwagumiTerrain(W,H); break;
    case 8: field = igarapeTerrain(W,H); break;
    case 9: case 10: field = reefTerrain(W,H,index-9); break;
    case 11: field = bayTerrain(W,H); break;
    case 20: field = capeTerrain(W,H); break;
    case 21: field = channelTerrain(W,H); break;
    default: throw Error('unknown habitat');
  }
  if(index===0||index===2||index===3||(index>=8&&index<=11))laySubstrate(W,H,index,field);
  const {base,depth,key,tag}=field;
  if(key.length!==N||base.length!==3*N)throw Error('grid');
  for(let k=0;k<N;k++){
    const p=k*6;
    for(let j=0;j<3;j++)dest[p+j]=Math.min(255,Math.max(0,Math.round(base[3*k+j]*255)));
    dest[p+3]=key[k];dest[p+4]=Math.min(127,Math.max(-127,Math.round(depth[k]*100)));
    dest[p+5]=tag[k];
  }
}
