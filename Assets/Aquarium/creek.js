function creekTerrain(W, H) {
  const base = new Float32Array(3 * W * H);
  const depth = new Float32Array(W * H).fill(-4);
  const key = new Uint8Array(W * H);
  const tag = new Uint8Array(W * H);

  const { abs, cos, exp, floor, max, min, sin, sqrt } = Math;
  const mix = (a, b, u) => a + (b - a) * u;
  const clamp = v => max(0, min(1, v));
  const fade = (a, b, v) => {
    const u = clamp((v - a) / (b - a));
    return u * u * (3 - 2 * u);
  };
  const bell = v => exp(-v * v);
  const glyph = c => c.charCodeAt(0) - 32;
  const ink = {
    dot: glyph('.'), comma: glyph(','), low: glyph('_'), dash: glyph('-'),
    wave: glyph('~'), equal: glyph('='), slash: glyph('/'), back: glyph('\\'),
    tick: glyph("'"), colon: glyph(':'), stem: glyph('|'),
    thinLeft: glyph('('), thinRight: glyph(')'),
  };

  function grain(i, j, seed = 0) {
    let n = Math.imul(i + seed, 0x45d9f3b) ^ Math.imul(j - seed, 0x27d4eb2d);
    n = Math.imul(n ^ (n >>> 15), 0x2c1b3c6d);
    return ((n ^ (n >>> 12)) >>> 0) / 4294967296;
  }

  function paint(k, r, g, b, char, z, material) {
    base[3 * k] = r;
    base[3 * k + 1] = g;
    base[3 * k + 2] = b;
    key[k] = char;
    depth[k] = z;
    tag[k] = material;
  }

  // A shallow diagonal wash behind the shoal and a sand tongue widening into the foreground.
  const sandInk = [0.339, 0.365, 0.339];
  for (let i = 0; i < W; i++) {
    const x = (i + 0.5) / W;
    const shelf = 0.80 - 0.093 * bell((x - 0.59) / 0.24) - 0.025 * x + 0.010 * sin(15 * x + 0.4);
    const currentTurn = 0.036 * sin(9.2 * x - 1.7) + 0.054 * x;
    for (let j = 0; j < H; j++) {
      const y = (j + 0.5) / H;
      const k = j * W + i;
      const s = grain(i, j);
      const wash = 0.80 * bell((x - 0.43 - 0.24 * y) / 0.53) * bell((y - 0.37) / 0.54);
      const shoal = bell((y - 0.68 + currentTurn) / 0.24) * bell((x - 0.46) / 0.6);
      const r = 0.045 + 0.099 * wash + 0.017 * shoal;
      const g = 0.105 + 0.202 * wash + 0.035 * shoal;
      const b = 0.151 + 0.208 * wash + 0.010 * shoal;
      if (y < shelf) {
        const stray = 0.024 + 0.050 * fade(0.48, 1.0, shoal);
        paint(k, r, g, b, s < stray ? ink.dot : 0, -4, 0);
        continue;
      }
      const reach = (y - shelf) / (1 - shelf);
      const light = 0.73 * fade(0, 0.54, reach) + 0.27 * reach;
      const bend = 0.58 - 0.27 * reach * reach;
      const silt = bell((x - bend) / (0.11 + 0.24 * reach)) * light;
      const streak = sin(55 * (y - 0.20 * x + 0.22 * x * x) + 0.9 * sin(19 * x + 0.8));
      const ridge = fade(0.43, 0.92, streak) * fade(0.02, 0.22, reach);
      const shadow = bell((x - 0.91) / 0.25) * fade(0.1, 0.9, reach);
      const grit = grain(i >> 1, j >> 1, 23) - 0.5;
      const sand = 0.24 + 0.33 * light + 0.22 * silt + 0.071 * ridge - 0.18 * shadow;
      let mark = s > 0.38 ? ink.dot : 0;
      if (ridge > 0.41 && s > 0.2) mark = streak > 0.88 ? ink.low : ink.dash;
      if (grit > 0.26 && s > 0.81) mark = ink.comma;
      paint(k,
        mix(r, sandInk[0], sand) + 0.054 * silt + 0.017 * grit,
        mix(g, sandInk[1], sand) + 0.023 * silt + 0.017 * grit,
        mix(b, sandInk[2], sand) + 0.007 * silt + 0.014 * grit,
        mark, 0.42, 3);
    }
  }

  // A few broken horizontal cuts give the water direction even before it moves.
  const ripples = [
    [0.04, 0.045, 0.26, -0.009, 0.017, 0.87],
    [0.35, 0.036, 0.36, -0.026, 0.013, 1.4],
    [0.69, 0.044, 0.32, 0.010, 0.019, 2.35],
    [-0.04, 0.074, 0.49, -0.029, 0.017, 0.8],
    [0.47, 0.070, 0.35, -0.017, 0.015, 0.34],
    [0.80, 0.086, 0.24, -0.040, 0.013, 0.5],
    [0.17, 0.118, 0.55, -0.023, 0.017, 1.05],
    [0.61, 0.145, 0.46, -0.047, 0.013, 0.2],
    [0.00, 0.182, 0.32, -0.026, 0.009, 1.2],
    [0.35, 0.338, 0.49, -0.041, 0.008, 0.7],
    [0.03, 0.493, 0.49, -0.031, 0.010, 2.1],
    [0.11, 0.614, 0.35, -0.018, 0.012, 0.2],
    [0.30, 0.642, 0.34, -0.024, 0.011, 1.8],
    [0.03, 0.695, 0.49, -0.026, 0.010, 2.5],
  ];
  for (const [x, y, span, slope, lift, phase] of ripples) {
    for (let i = max(0, floor(x * W)); i < min(W, (x + span) * W); i++) {
      const u = ((i + 0.5) / W - x) / span;
      const stroke = fade(0, 0.11, u) * fade(1, 0.86, u);
      const gap = fade(-0.74, 0.59, sin(u * 23 + phase) + 0.48 * sin(u * 78));
      const row = (y + slope * u + 0.0038 * sin(9 * u + phase)) * H;
      for (let j = max(0, floor(row) - 1); j < min(H, floor(row) + 3); j++) {
        const k = j * W + i;
        const weight = stroke * gap * fade(1.45, 0.1, abs(j + 0.5 - row));
        if (tag[k] || weight < 0.07) continue;
        base[3 * k] += lift * weight * 0.72;
        base[3 * k + 1] += lift * weight;
        base[3 * k + 2] += lift * weight * 1.06;
        if (weight > 0.33) key[k] = gap > 0.83 ? ink.wave : ink.low;
      }
    }
  }

  const quartz = [[0.130, 0.205, 0.222], [0.289, 0.360, 0.351], [0.482, 0.507, 0.456]];
  const shale = [[0.108, 0.164, 0.195], [0.229, 0.293, 0.322], [0.379, 0.438, 0.451]];
  const granite = [[0.160, 0.216, 0.213], [0.355, 0.379, 0.342], [0.490, 0.489, 0.415]];
  const riverSlate = [[0.100, 0.181, 0.207], [0.178, 0.277, 0.299], [0.300, 0.401, 0.404]];
  const sandstone = [[0.167, 0.213, 0.223], [0.293, 0.329, 0.313], [0.449, 0.445, 0.379]];
  const moss = [0.318, 0.397, 0.296];

  const outlines = [
    [[-1, -0.03], [-0.82, -0.57], [-0.49, -0.88], [-0.03, -1], [0.67, -0.68], [0.93, -0.25], [1, 0.24], [0.66, 0.72], [0.08, 0.91], [-0.66, 0.69], [-0.92, 0.36]],
    [[-1, 0.01], [-0.85, -0.55], [-0.36, -0.91], [0.18, -1], [0.58, -0.85], [0.87, -0.42], [0.98, 0.08], [0.67, 0.66], [0.15, 0.92], [-0.50, 0.79], [-0.94, 0.49]],
    [[-1, 0.08], [-0.85, -0.47], [-0.62, -0.79], [-0.13, -0.91], [0.45, -0.93], [0.83, -0.70], [1, -0.08], [0.87, 0.52], [0.49, 0.89], [-0.06, 0.98], [-0.67, 0.63]],
    [[-0.99, 0.18], [-0.89, -0.42], [-0.54, -0.79], [-0.08, -0.99], [0.48, -0.91], [0.88, -0.54], [0.97, 0.03], [0.62, 0.69], [0.07, 0.88], [-0.53, 0.82], [-0.83, 0.59]],
  ].map(loop => {
    // Two corner cuts keep the pebble profiles rounded while retaining the planar faces.
    for (let round = 0; round < 2; round++) {
      loop = loop.flatMap(([x, y], i) => {
        const [nx, ny] = loop[(i + 1) % loop.length];
        return [[mix(x, nx, 0.23), mix(y, ny, 0.23)], [mix(x, nx, 0.77), mix(y, ny, 0.77)]];
      });
    }
    return loop;
  });

  function stone(x, y, width, height, tilt, profile, palette, z, seed, growth = 0) {
    const skew = 0.14 * (grain(seed, 9) - 0.5);
    const curve = outlines[profile].map(([u, v]) => [x + width * (u + skew * v), y + height * v + tilt * u]);
    const vMin = max(0, floor(H * (y - height - abs(tilt))));
    const vMax = min(H, 1 + floor(H * (y + height + abs(tilt))));
    const distant = fade(0.02, -0.72, z);
    const phase = 8 * grain(seed, 4);
    const [shade, body, crest] = palette;
    for (let j = vMin; j < vMax; j++) {
      const cy = (j + 0.5) / H;
      let left = 2;
      let right = -2;
      for (let a = 0, b = curve.length - 1; a < curve.length; b = a++) {
        const [x1, y1] = curve[b];
        const [x2, y2] = curve[a];
        if ((y1 > cy) === (y2 > cy)) continue;
        const edgeX = mix(x1, x2, (cy - y1) / (y2 - y1));
        left = min(left, edgeX);
        right = max(right, edgeX);
      }
      for (let i = max(0, Math.ceil(W * left - 0.5)); i < min(W, W * right - 0.5); i++) {
        const k = j * W + i;
        const px = (i + 0.5) / W;
        const rawX = (px - x) / width;
        const v = (cy - y - tilt * rawX) / height;
        const u = rawX - skew * v;
        const shadeLine = 0.39 + 0.12 * u - 0.145 * u * u + 0.062 * sin(3 * u + phase);
        const crestLine = -0.17 - 0.16 * u + 0.19 * u * u + 0.065 * sin(3 * u + phase * 0.41);
        const cap = fade(0.07, -0.12, v - crestLine) * fade(1.02, 0.46, u);
        const belly = fade(-0.14, 0.47, v - shadeLine + 0.26 * max(0, u));
        const shadowLip = fade(0.11, 0.0, min(px - left, right - px) / width + 0.065 * (1 - abs(v)));
        const rim = fade(0.025, 0.0, min(px - left, right - px) / width) * fade(-0.10, 0.55, v);
        const slab = v + 0.31 * u + 0.092 * sin(u * 2.9 + 0.38 * phase);
        const taper = fade(0.12, 0.42, abs(u - 0.53)) * fade(0.98, 0.54, abs(u));
        const seam = fade(0.070, 0.014, abs(slab + 0.15)) * taper * (1 - cap * 0.73);
        const cut = sin(39 * slab + phase);
        const lash = fade(0.24, 0.88, cut) * bell((v - crestLine - 0.03) / 0.20) * taper;
        const shoulder = fade(-0.18, 0.42, u - 0.13 * v) * fade(0.72, -0.57, v);
        const carving = max(0.12 * shoulder, 0.21 * seam);
        const s = grain(i, j, seed);
        const age = bell((u + 0.36) / 0.64) * bell((v + 0.55) / 0.33);
        const crust = growth * fade(0.35, 0.63, age + 0.10 * sin(24 * u) * sin(11 * v));
        const hue = distant * 0.69;
        const top = cap * (0.73 + 0.27 * fade(-0.22, -0.86, v));
        const dark = max(belly * 0.86, rim * 0.77) + shadowLip * 0.12 + carving;
        const mark = distant > 0.6 ? ink.dash : ink.slash;
        let char = s > 0.61 ? ink.dot : ink.low;
        if (rim > 0.29) char = u < 0 ? ink.thinLeft : ink.thinRight;
        else if (seam > 0.24 || lash > 0.22) char = mark;
        else if (crust > 0.30 && s > 0.53) char = s > 0.82 ? ink.tick : ink.colon;
        else if (cap > 0.48) char = s > 0.94 ? ink.equal : s > 0.26 ? ink.dash : ink.dot;
        else if (s > 0.91) char = dark > 0.71 ? 0 : ink.comma;
        const stroke = -0.029 * seam - 0.014 * lash + 0.012 * (grain(i >> 1, j >> 1, seed) - 0.5);
        const red = mix(mix(body[0], crest[0], top), shade[0], dark);
        const green = mix(mix(body[1], crest[1], top), shade[1], dark);
        const blue = mix(mix(body[2], crest[2], top), shade[2], dark);
        paint(k,
          mix(mix(red, moss[0], crust * 0.60) + stroke, 0.118, hue),
          mix(mix(green, moss[1], crust * 0.65) + stroke, 0.244, hue),
          mix(mix(blue, moss[2], crust * 0.71) + stroke, 0.278, hue),
          char, z, crust > 0.37 ? 4 : 1);
      }
    }
  }

  function pebbleBed(left, right, rows, count, seed) {
    for (let n = 0; n < count; n++) {
      const x = mix(left, right, grain(seed, n, 12));
      const y = mix(rows[0], rows[1], grain(seed, n, 35));
      const u = fade(0.75, 1, y);
      const width = (0.0045 + 0.009 * u) * (0.48 + grain(seed, n, 21));
      const height = width * mix(0.40, 0.93, grain(seed, n, 7));
      const tilt = width * mix(-0.33, 0.12, grain(seed, n, 70));
      const palette = grain(seed, n, 26) > 0.65 ? sandstone : grain(seed, n, 24) > 0.66 ? quartz : shale;
      stone(x, y, width, height, tilt, n % 4, palette, mix(-0.39, 0.19, u), seed + n);
    }
  }

  // Water-softened shelf on the far bank. The main mass rises off screen to the right.
  stone(0.575, 0.733, 0.219, 0.047, -0.027, 2, riverSlate, -0.72, 32);
  stone(0.758, 0.704, 0.227, 0.085, -0.051, 0, riverSlate, -0.72, 74);
  stone(0.269, 0.773, 0.131, 0.048, 0.007, 1, riverSlate, -0.72, 24);
  stone(0.467, 0.762, 0.084, 0.026, -0.006, 1, quartz, -0.72, 43);
  stone(0.963, 0.554, 0.123, 0.202, -0.043, 1, shale, -0.72, 17);
  stone(0.842, 0.608, 0.162, 0.145, -0.060, 0, riverSlate, -0.72, 66);
  stone(0.058, 0.809, 0.146, 0.089, 0.014, 3, riverSlate, -0.72, 94);
  pebbleBed(0.12, 0.83, [0.772, 0.846], 22, 185);

  // Two mostly submerged twigs, with broad lines and no wood grain.
  function twig(points, color, z, leafy = false) {
    for (let n = 1; n < points.length; n++) {
      const [ax, ay, ar] = points[n - 1];
      const [bx, by, br] = points[n];
      const dx = (bx - ax) * 16 / 9;
      const dy = by - ay;
      const length = dx * dx + dy * dy;
      const range = max(ar, br);
      const mark = abs(dy) > abs(dx) * 1.25 ? ink.stem : abs(dy) < abs(dx) * 0.28 ? ink.dash : dx * dy > 0 ? ink.back : ink.slash;
      for (let j = max(0, floor(H * (min(ay, by) - range))); j < min(H, (max(ay, by) + range) * H); j++) {
        for (let i = max(0, floor(W * (min(ax, bx) - range))); i < min(W, (max(ax, bx) + range) * W); i++) {
          const k = j * W + i;
          const ux = ((i + 0.5) / W - ax) * 16 / 9;
          const uy = (j + 0.5) / H - ay;
          const t = clamp((ux * dx + uy * dy) / length);
          const distance = (ux - dx * t) ** 2 + (uy - dy * t) ** 2;
          const radius = mix(ar, br, t);
          if (distance > radius * radius) continue;
          const shade = 0.78 + 0.20 * sqrt(1 - distance / (radius * radius)) + 0.08 * fade(0.24, -0.33, uy / range);
          paint(k, color[0] * shade, color[1] * shade, color[2] * shade, mark, z, leafy ? 2 : 1);
        }
      }
    }
  }

  const bark = [0.248, 0.303, 0.282];
  twig([[1.032, 0.481, 0.023], [0.908, 0.571, 0.014], [0.818, 0.579, 0.011], [0.752, 0.558, 0.008], [0.704, 0.519, 0.003], [0.677, 0.502, 0.002]], bark, -0.32);
  twig([[0.812, 0.579, 0.011], [0.761, 0.587, 0.006], [0.724, 0.608, 0.004], [0.698, 0.641, 0.002]], bark, -0.32);
  twig([[0.756, 0.560, 0.006], [0.728, 0.533, 0.003], [0.712, 0.502, 0.0015]], bark, -0.32);

  stone(1.025, 0.689, 0.156, 0.218, -0.071, 3, shale, 0.00, 122);
  stone(0.841, 0.680, 0.161, 0.184, -0.026, 1, quartz, 0.02, 91, 0.52);
  stone(0.725, 0.813, 0.184, 0.106, -0.048, 2, riverSlate, 0.055, 111, 0.31);
  stone(0.930, 0.876, 0.152, 0.126, -0.026, 2, sandstone, 0.09, 66, 0.15);
  stone(0.992, 0.950, 0.152, 0.128, -0.058, 1, shale, 0.13, 83);
  stone(0.668, 0.869, 0.102, 0.063, -0.017, 3, shale, 0.135, 86);
  stone(0.787, 0.901, 0.087, 0.054, -0.015, 1, granite, 0.14, 31, 0.25);
  stone(0.545, 0.865, 0.049, 0.032, -0.009, 1, quartz, 0.05, 79);
  stone(0.505, 0.882, 0.033, 0.022, -0.006, 3, shale, 0.06, 41);
  stone(0.610, 0.919, 0.055, 0.025, -0.021, 0, sandstone, 0.15, 44);
  stone(0.868, 0.968, 0.107, 0.063, -0.017, 0, riverSlate, 0.23, 16);

  // The low left cluster acts as foreground scale for the open run of water.
  stone(-0.022, 0.887, 0.109, 0.098, -0.022, 0, shale, 0.07, 51);
  stone(0.137, 0.853, 0.127, 0.094, -0.006, 0, quartz, 0.10, 13, 0.38);
  stone(0.257, 0.877, 0.089, 0.052, -0.023, 3, shale, 0.115, 56);
  stone(0.055, 0.944, 0.120, 0.063, -0.037, 2, riverSlate, 0.18, 17);
  stone(0.303, 0.923, 0.057, 0.030, -0.014, 0, granite, 0.19, 40);
  stone(0.21, 0.963, 0.088, 0.049, -0.026, 3, sandstone, 0.22, 49);
  stone(0.375, 0.954, 0.033, 0.024, -0.007, 2, shale, 0.24, 55);
  stone(0.42, 0.983, 0.035, 0.020, -0.008, 2, sandstone, 0.25, 95);
  stone(0.49, 0.939, 0.051, 0.026, -0.015, 0, quartz, 0.22, 36);
  pebbleBed(-0.005, 0.31, [0.902, 1.011], 26, 54);
  pebbleBed(0.52, 0.96, [0.926, 1.011], 22, 31);

  // Sparse tufts of opposite-leaved stream plants with a prevailing downstream bend.
  function tuft(x, y, span, height, seed, z) {
    const dark = [0.217, 0.316, 0.248];
    const greens = [[0.271, 0.373, 0.282], [0.318, 0.438, 0.318], [0.368, 0.467, 0.345]];
    for (let branch = 0; branch < 4; branch++) {
      const reach = span * mix(0.44, 1, grain(seed, branch, 7));
      const rise = height * mix(0.55, 1.07, grain(seed, branch, 29));
      const lean = branch < 3 ? -1 : 0.53;
      const path = t => [x + lean * reach * t * t + 0.014 * branch * t, y - rise * t + 0.20 * rise * t * t];
      const stems = Array.from({ length: 7 }, (_, i) => [...path(i / 6), mix(0.0026, 0.0012, i / 6)]);
      twig(stems, dark, z, true);
      for (let pair = 1; pair < 5; pair++) {
        const t = (pair + 0.06 * branch) / 5.25;
        const [cx, cy] = path(t);
        for (let direction = -1; direction <= 1; direction += 2) {
          const length = height * mix(0.23, 0.10, t) * mix(0.65, 1.36, grain(seed, pair, 11 * branch + direction));
          const lx = direction * length * (0.50 + 0.27 * grain(seed, pair, branch));
          const ly = -length * (direction < 0 ? 0.25 : 0.57);
          const blade = length * 0.23;
          twig([[cx, cy, blade * 0.3], [cx + 0.46 * lx, cy + 0.40 * ly, blade],
            [cx + 0.78 * lx, cy + 0.75 * ly, blade * 0.70], [cx + lx, cy + ly, blade * 0.13]],
            greens[(pair + branch) % greens.length], z, true);
        }
      }
    }
  }

  tuft(0.839, 0.854, 0.062, 0.119, 93, 0.21);
  tuft(0.213, 0.907, 0.049, 0.083, 38, 0.25);
  tuft(0.977, 0.917, 0.069, 0.086, 72, 0.27);

  return { base, depth, key, tag };
}
