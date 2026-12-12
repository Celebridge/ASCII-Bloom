// Freeze the selected camera, using the exact same sampler as the angle study.
// Usage from any directory: node Design/Orbit-Pixels-03/bake-icon.cjs [--check]
// The app build consumes the committed grid, so it doesn't need Node.
const orbit = require('./orbit.js')();
const fs = require('node:fs'), path = require('node:path');
const pose = {elevation:16, roll:19, time:6.30};
const lines = [
  '#pragma once',
  '// Frozen pixel samples. Regenerate with Design/Orbit-Pixels-03/bake-icon.cjs.',
  '// Elevation '+pose.elevation+' degrees, roll +'+pose.roll+' degrees, '+pose.time.toFixed(2)+' seconds.',
  '// Row zero is the top of the image. A dot leaves the matte untouched.',
  'namespace BloomIcon {'
];
for(const n of [80,64,48]){
  const frame = orbit.field(n).render(pose.elevation,pose.roll,pose.time);
  lines.push('inline constexpr const char frame'+n+'[]['+(n+1)+'] = {');
  for(let y=0;y<n;y++){
    const row = [...frame.slice(y*n,y*n+n)].map(v=>'.1234567'[v]).join('');
    lines.push('    "'+row+'",');
  }
  lines.push('};');
}
lines.push('} // namespace BloomIcon','');
const header=path.resolve(__dirname,'../../Source/IconFrame.hpp');
if(process.argv.includes('--check')){
  require('node:assert/strict').equal(fs.readFileSync(header,'utf8'),lines.join('\n'));
  console.log('80, 64 and 48 pixel maps match 16 deg / +19 deg / 6.30 s');
}else fs.writeFileSync(header,lines.join('\n'));
