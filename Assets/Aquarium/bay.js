function bayTerrain(W, H) {
    const count = W * H;
    const base = new Float32Array(3 * count);
    const depth = new Float32Array(count).fill(-1.27);
    const key = new Uint8Array(count);
    const tag = new Uint8Array(count);
    const aspect = 16 / 9;
    const { abs, atan2, cos, exp, floor, hypot, imul, max, min, sin, sqrt } = Math;
    const clamp = t => min(1, max(0, t));
    const mix = (a, b, t) => a + (b - a) * t;
    const bell = t => exp(-t * t);
    const ease = (a, b, x) => {
        const t = clamp((x - a) / (b - a));
        return t * t * (3 - 2 * t);
    };
    const mark = c => c.charCodeAt(0) - 32;
    const dot = mark('.');
    const dash = mark('-');
    const low = mark('_');
    const wave = mark('~');
    const up = mark('/');
    const down = mark('\\');
    const pipe = mark('|');
    const tick = mark("'");
    const comma = mark(',');
    const colon = mark(':');
    const ring = mark('o');

    const sand = [[.115, .232, .246], [.775, .784, .674]];
    const shoal = [[.075, .215, .219], [.313, .435, .335]];
    const ledge = [[.060, .159, .158], [.279, .388, .284]];
    const marl = [[.113, .198, .179], [.413, .467, .317]];
    const fringe = [[.035, .103, .108], [.168, .268, .217]];
    const distant = [[.075, .226, .235], [.230, .434, .383]];
    const pine = [[.054, .199, .180], [.228, .536, .376]];
    const jade = [[.079, .255, .187], [.392, .789, .440]];
    const lagoon = [[.069, .240, .240], [.287, .692, .581]];
    const lime = [[.143, .252, .163], [.654, .747, .371]];
    const rose = [[.249, .106, .185], [.872, .470, .526]];
    const mulberry = [[.165, .101, .198], [.535, .303, .432]];
    const clay = [[.158, .102, .127], [.523, .346, .369]];
    const peach = [[.279, .157, .146], [.889, .607, .341]];
    const cups = [[.103, .247, .208], [.534, .753, .487]];
    const roots = [[.096, .127, .108], [.376, .329, .235]];

    function grain(x, y, salt) {
        let n = imul(x + salt, 0x85ebca6b) ^ imul(y - salt, 0xc2b2ae35);
        n = imul(n ^ (n >>> 15), 0x27d4eb2d);
        return ((n ^ (n >>> 13)) >>> 0) / 4294967296;
    }

    function paint(i, z, material, glyph, ink, tone, opacity = 1) {
        if (tag[i] !== 3 && depth[i] > z + .00001) return;
        const p = 3 * i;
        const t = clamp(tone);
        for (let c = 0; c < 3; c++) {
            base[p + c] = mix(base[p + c], mix(ink[0][c], ink[1][c], t), opacity);
        }
        key[i] = glyph;
        depth[i] = z;
        tag[i] = material;
    }

    const leftOf = u => max(0, floor(u * W));
    const rightOf = u => min(W, Math.ceil(u * W));
    const above = v => max(0, floor(v * H));
    const below = v => min(H, Math.ceil(v * H));

    // The white shoal runs from the near left around the far end of the bank.
    // A few long, low crests carry the surface rhythm into the sand.
    const waterDeep = [.035, .115, .147];
    const waterTop = [.146, .380, .383];
    const waterWash = [.041, .098, .083];
    for (let y = 0; y < H; y++) {
        const v = (y + .5) / H;
        for (let x = 0; x < W; x++) {
            const u = (x + .5) / W;
            const i = y * W + x;
            const n = grain(x, y, 83);
            const haze = bell((u - .40 + .09 * v) / .37) * bell((v - .27) / .53);
            const water = (1 - v) ** 1.8 * (.48 + .45 * haze);
            const skim = .014 * ease(.22, .015, v) * sin(73 * v + 9 * u + sin(12 * u));
            for (let c = 0; c < 3; c++) {
                base[3 * i + c] = clamp(mix(waterDeep[c], waterTop[c], water)
                    + waterWash[c] * haze + skim);
            }
            if (n < .012 && v > .09) key[i] = n < .003 ? tick : dot;

            const shoreline = .817 - .181 * ease(.15, .86, u)
                + .010 * sin(9.6 * u + .7) - .027 * bell((u - .051) / .168);
            if (v < shoreline) continue;
            const reach = (v - shoreline) / (1 - shoreline);
            const ribbons = sin(62 * v + 16 * u + 1.35 * sin(8 * u - 5 * v));
            const pulse = .59 + .41 * cos(14 * u + 5 * v);
            const crest = ease(.68, .99, ribbons) * ease(.04, .28, reach) * pulse;
            const inlet = bell((u - .53 + .24 * reach) / .27);
            const toe = bell((u - .83 + .12 * reach) / .22) * (1 - .62 * reach);
            const shallows = .063 * bell((u - .10) / .21) * bell((reach - .24) / .28);
            const tone = .19 + .34 * ease(0, .87, reach) + .28 * inlet * ease(0, .85, reach)
                + .22 * crest - .15 * toe + shallows + .075 * (n - .5);
            const glyph = crest > .36 && n < .61 ? (n < .15 ? low : dash)
                : n < .25 ? dot : n < .31 ? comma : 0;
            paint(i, -.67 + 1.06 * reach, 3, glyph, sand, tone, ease(0, .24, reach));
        }
    }

    const surface = [[.080, .267, .284], [.380, .634, .607]];
    for (let k = 0; k < 13; k++) {
        const from = 1.05 * grain(k, 8, 42) - .14;
        const span = .12 + .28 * grain(k, 9, 42);
        for (let x = leftOf(from); x < rightOf(from + span); x++) {
            const t = ((x + .5) / W - from) / span;
            const y = floor(H * (.012 + .0076 * k + .007 * sin(7.8 * t + k)));
            const trace = ease(0, .22, t) * ease(1, .72, t)
                * ease(-.56, .64, sin(38 * t + k) + .47 * sin(97 * t - k));
            if (y < 0 || y >= H || trace < .20) continue;
            paint(y * W + x, -1.27, 0, trace > .72 ? wave : low, surface, .44, .38 * trace);
        }
    }

    // Each contour gives the top and foot of a shelf from its receding tip
    // to its near shoulder. The shared palette lets the shelves read as one bank.
    function shelf(contour, z, ink, salt) {
        for (let k = 1; k < contour.length; k++) {
            const [x0, top0, foot0] = contour[k - 1];
            const [x1, top1, foot1] = contour[k];
            for (let x = max(0, rightOf(x0)); x < rightOf(x1); x++) {
                const u = (x + .5) / W;
                const t = ease(x0, x1, u);
                const scallop = .0045 * sin(86 * u + salt) + .0024 * sin(155 * u);
                const top = mix(top0, top1, t) + scallop;
                const foot = mix(foot0, foot1, t) + .003 * cos(69 * u);
                for (let y = above(top); y < below(foot); y++) {
                    const v = (y + .5) / H;
                    if (v < top || v > foot) continue;
                    const d = (v - top) / (foot - top);
                    const edge = ease(0, .008, v - top) * ease(0, .012, foot - v);
                    if (edge < .17) continue;
                    const n = grain(x, y, salt);
                    const strata = sin(68 * v + 18 * u + 1.7 * sin(16 * u + salt));
                    const rim = bell((d - .12) / .27);
                    const glyph = strata > .81 && n < .42 ? dash
                        : n < .22 ? dot : n < .36 ? comma : 0;
                    const tone = .30 + .26 * rim + .06 * strata
                        + .12 * sin(19 * u + salt) + .08 * (n - .5);
                    paint(y * W + x, z, 1, glyph, ink, tone, .95 * edge);
                }
            }
        }
    }

    const direction = (dx, dy) => {
        if (abs(dx) > 2.4 * abs(dy)) return dash;
        if (abs(dy) > 3.0 * abs(dx)) return pipe;
        return dx * dy > 0 ? down : up;
    };

    // Short tapered strokes make the partly exposed rhizomes and forked algae.
    // Width is in screen-height units so elbows and tips keep the same weight.
    function stem(a, b, ra, rb, z, material, ink, tone, salt) {
        const dx = (b[0] - a[0]) * aspect;
        const dy = b[1] - a[1];
        const length2 = dx * dx + dy * dy;
        if (length2 === 0) return;
        const radius = max(ra, rb);
        const glyph = direction(dx, dy);
        for (let y = above(min(a[1], b[1]) - radius); y < below(max(a[1], b[1]) + radius); y++) {
            const vy = (y + .5) / H - a[1];
            for (let x = leftOf(min(a[0], b[0]) - radius / aspect);
                x < rightOf(max(a[0], b[0]) + radius / aspect); x++) {
                const ux = ((x + .5) / W - a[0]) * aspect;
                const t = clamp((ux * dx + vy * dy) / length2);
                const d = hypot(ux - t * dx, vy - t * dy) / mix(ra, rb, t);
                if (d > 1) continue;
                const n = grain(x, y, salt);
                paint(y * W + x, z, material, n < .13 ? dot : glyph, ink,
                    tone - .20 * d + .11 * (n - .5), .93 - .20 * ease(.75, 1, d));
            }
        }
    }

    function rhizome(points, z, salt) {
        for (let k = 1; k < points.length; k++) {
            const [a, b] = [points[k - 1], points[k]];
            stem(a, b, a[2], b[2], z, 1, roots, .71, salt);
        }
    }

    const plants = { roots: [], strokes: [] };
    function blade(x, y, height, lean, bend, curl, width, z, ink, salt, light) {
        const flex = .142 + .044 * grain(9, 6, salt);
        const root = plants.roots.push([x, y, height, flex]) - 1;
        plants.strokes.push([x, y, lean, -height, width, bend, curl, z,
            root, ...ink[0], ...ink[1], light, 4]);
    }

    function grass(x, y, spread, height, lean, width, z, inks, salt, blades) {
        for (let k = 0; k < blades; k++) {
            const n = grain(k, 7, salt);
            const splay = 2 * grain(k, 13, salt) - 1;
            const root = x + spread * splay;
            const lift = height * (.47 + .62 * n) * (1 - .25 * abs(splay));
            const bow = lift * (.045 + .15 * grain(k, 9, salt));
            const drift = -lift * lean + splay * spread * .58;
            const curl = lift * (.08 - .23 * grain(k, 11, salt));
            blade(root, y + .013 * abs(splay) + .008 * n, lift, drift, bow, curl,
                width * (.55 + .53 * grain(k, 3, salt)), z + .021 * k / blades,
                inks[k % inks.length], salt + k, .27 + .13 * n);
        }
    }

    function stag(x, y, width, height, z, inks, salt, forks) {
        for (let k = 0; k < forks; k++) {
            const n = grain(k, 13, salt);
            const arm = 2 * k / (forks - 1) - 1;
            const start = [x + .38 * width * arm, y + .016 * abs(arm)];
            const rise = height * (.58 + .38 * n) * (1 - .22 * abs(arm));
            const reach = width * .68 * arm + (n - .48) * .032;
            const joint = [start[0] + .49 * reach, start[1] - .63 * rise];
            const tip = [start[0] + reach, start[1] - rise];
            const level = z + .009 * k / forks;
            const ink = inks[k % inks.length];
            stem(start, joint, .0060, .0039, level, 1, ink, .59 + .14 * n, salt);
            stem(joint, tip, .0039, .0021, level, 1, ink, .78 + .16 * n, salt);
            for (let j = 0; j < 3; j++) {
                const side = (k + j) % 2 ? 1 : -1;
                const t = .38 + .17 * j;
                const bud = [start[0] + t * reach, start[1] - t * rise];
                const shift = side * width * (.17 + .17 * grain(k, 20 + j, salt));
                const lift = rise * (.20 + .12 * (1 - t));
                const fork = [bud[0] + .64 * shift, bud[1] - .59 * lift];
                stem(bud, fork, .0038, .0027, level, 1, ink, .67, salt + j);
                stem(fork, [bud[0] + shift, bud[1] - lift], .0028, .0016,
                    level, 1, ink, .91, salt + j);
                stem(fork, [fork[0] - .24 * shift, fork[1] - .66 * lift], .0023, .0013,
                    level, 1, ink, .83, salt + j + 4);
            }
        }
    }

    function fan(x, y, width, height, lean, z, ink, salt) {
        stem([x, y + .009], [x + .27 * lean, y - .27 * height], .0037, .0022,
            z, 1, ink, .42, salt);
        for (let py = above(y - height * 1.08); py < below(y); py++) {
            const v = (y - (py + .5) / H) / height;
            for (let px = leftOf(x - width + min(0, lean)); px < rightOf(x + width + max(0, lean)); px++) {
                const u = ((px + .5) / W - x - lean * v) / width;
                const angle = atan2(u, v);
                const radius = hypot(u, v);
                const rim = 1 + .064 * cos(11 * angle + salt) + .025 * sin(24 * angle);
                if (abs(angle) > 1.11 || radius < .19 || radius > rim) continue;
                const n = grain(px, py, salt);
                const pleat = cos(26 * angle);
                const edge = ease(.74, .99, radius / rim);
                const glyph = edge > .65 ? (n < .59 ? wave : dot)
                    : pleat > .48 ? direction(u * width, -v * height) : n < .36 ? colon : dot;
                const tone = .30 + .21 * pleat + .33 * edge + .13 * cos(18 * radius);
                paint(py * W + px, z, 1, glyph, ink, tone, .95);
            }
        }
    }

    function grape(x, y, size, z, ink) {
        for (let py = above(y - size); py < below(y + size); py++) {
            const dy = ((py + .5) / H - y) / size;
            for (let px = leftOf(x - size / aspect); px < rightOf(x + size / aspect); px++) {
                const dx = (((px + .5) / W - x) * aspect) / size;
                const d = hypot(dx, dy);
                if (d > 1) continue;
                const crescent = bell((dx + .33) / .42) * bell((dy + .38) / .29);
                const glyph = crescent > .38 ? tick : d > .67 ? dot : ring;
                paint(py * W + px, z, 1, glyph, ink, .36 + .52 * crescent);
            }
        }
    }

    function beads(x, y, width, height, z, ink, salt) {
        for (let k = 0; k < 6; k++) {
            const t = 2 * k / 5 - 1;
            const n = grain(k, 33, salt);
            const rise = height * (.59 + .41 * n);
            const foot = [x + .33 * width * t, y + .016 * abs(t)];
            const top = [x + width * t, y - rise];
            const level = z + .007 * k / 6;
            stem(foot, top, .0031, .0020, level, 1, ink, .48, salt);
            for (let j = 0; j < 5; j++) {
                const f = .35 + .15 * j;
                const side = (j + k) % 2 ? 1 : -1;
                const size = (.0068 + .0030 * grain(k, j, salt)) * (1 - .38 * f);
                grape(mix(foot[0], top[0], f) + side * size * .52,
                    mix(foot[1], top[1], f), size, level + .011 * j / 5, ink);
            }
        }
    }

    // The soft silhouette at the tip of the inlet is well behind the fish.
    shelf([[.285, .779, .784], [.322, .763, .796], [.374, .751, .803],
        [.439, .747, .819], [.580, .678, .847], [.711, .638, .877],
        [.804, .650, .889], [.881, .687, .919], [.944, .671, .937],
        [1.02, .651, .945]], -.66, shoal, 57);
    grass(.354, .774, .049, .114, .04, .0043, -.71, [distant, distant, pine], 17, 12);
    grass(.450, .771, .063, .150, -.10, .0046, -.65, [distant, distant, pine], 25, 12);
    grass(.573, .739, .055, .235, .17, .0048, -.64, [distant, lagoon, pine], 38, 15);
    grass(.746, .686, .088, .328, .08, .0055, -.61, [pine, distant, lagoon], 53, 15);
    grass(.887, .748, .076, .260, .12, .0061, -.60, [distant, pine, pine], 61, 16);

    shelf([[.384, .795, .801], [.439, .762, .824], [.528, .746, .847],
        [.610, .714, .866], [.684, .683, .900], [.752, .643, .921],
        [.846, .686, .945], [.919, .711, .974], [.972, .675, .978],
        [1.02, .647, .978]], -.44, ledge, 52);
    grass(.489, .791, .040, .217, .14, .0057, -.42, [pine, distant, lagoon], 42, 11);
    grass(.636, .790, .055, .315, .14, .0068, -.38, [distant, jade, lagoon, pine], 47, 12);

    // The tallest eelgrass leans over the bend instead of closing the lane.
    const canopy = [
        [.678, .805, .380, -.134, .041, -.028, .008, pine],
        [.702, .811, .456, -.054, .011, -.045, .008, lagoon],
        [.758, .809, .550, -.021, .064, -.088, .0106, jade],
        [.804, .798, .446, .053, -.038, .041, .009, lagoon],
        [.843, .813, .512, .026, .031, -.058, .010, pine],
        [.764, .817, .415, -.113, .052, -.070, .0122, jade],
        [.814, .825, .465, -.110, .016, .030, .010, jade],
        [.793, .832, .355, -.024, .054, .016, .0118, lime],
        [.829, .821, .350, .030, .033, .002, .012, lagoon],
        [.724, .836, .299, -.093, .016, -.061, .010, lagoon],
        [.752, .843, .327, -.108, .027, -.053, .009, pine],
        [.807, .844, .401, -.034, .049, -.029, .013, jade],
        [.864, .840, .357, .050, -.022, .043, .011, lime],
    ];
    for (let k = 0; k < canopy.length; k++) {
        const [x, y, height, lean, bow, curl, width, ink] = canopy[k];
        blade(x, y, height, lean, bow, curl, width, -.36 + .004 * k,
            ink, 70 + k, .32 + .12 * grain(k, 22, 80));
    }
    grass(.896, .843, .072, .346, -.18, .0077, -.29, [lagoon, pine, jade], 77, 14);

    // Smaller colonies step from the open shoal toward the near shoulder.
    stag(.571, .793, .069, .139, -.25, [mulberry, rose, rose], 81, 9);
    stag(.945, .804, .046, .143, -.22, [mulberry, rose, mulberry], 82, 8);
    fan(.503, .813, .027, .063, -.013, -.22, cups, 43);
    fan(.527, .832, .035, .072, -.013, -.21, peach, 49);
    fan(.566, .831, .026, .052, .011, -.20, cups, 54);

    shelf([[.595, .875, .877], [.652, .833, .899], [.727, .803, .948],
        [.803, .790, .973], [.890, .812, .989], [.960, .789, 1.001],
        [1.02, .810, 1.033]], -.17, marl, 77);
    rhizome([[.842, .814, .014], [.790, .842, .012], [.753, .874, .010],
        [.684, .887, .008], [.644, .919, .003], [.618, .924, .0015]], -.14, 81);
    rhizome([[.752, .874, .009], [.711, .914, .007], [.674, .926, .003],
        [.647, .954, .0017]], -.13, 88);
    rhizome([[.922, .835, .012], [.865, .863, .010], [.843, .921, .009],
        [.805, .952, .004], [.763, .964, .0015]], -.12, 89);
    rhizome([[.843, .921, .007], [.873, .947, .005], [.899, .960, .002]], -.11, 82);

    grass(.700, .895, .043, .162, .18, .0077, -.10, [pine, jade, lagoon], 91, 12);
    grass(.800, .914, .043, .216, -.14, .0088, -.07, [pine, lime, lagoon], 93, 13);
    beads(.744, .908, .037, .112, .055, cups, 29);
    stag(.895, .923, .064, .150, .026, [mulberry, rose, peach], 105, 12);
    fan(.828, .928, .032, .080, -.016, .066, cups, 78);
    fan(.854, .942, .028, .059, .012, .069, cups, 72);
    grass(.966, .948, .059, .151, -.16, .0070, .089, [jade, pine, lagoon], 106, 14);
    grass(.633, .896, .025, .076, .04, .0046, .102, [lagoon, pine, jade], 108, 9);
    grass(.693, .951, .031, .067, .10, .0054, .117, [pine, jade, lagoon], 110, 10);

    // A cropped strip of near shore brackets the open end of the shoal.
    shelf([[-.024, .895, 1.02], [.028, .912, 1.027], [.061, .921, 1.008],
        [.095, .950, 1.017], [.126, .971, 1.011], [.163, .997, 1.004]], .154, fringe, 113);
    grass(.028, .961, .046, .144, .40, .0066, .164, [fringe, pine, distant], 117, 10);
    blade(.047, .972, .184, -.055, .017, -.027, .0065, .183, pine, 118, .27);
    grass(.090, .986, .031, .099, .37, .0051, .178, [pine, fringe, distant], 119, 9);
    blade(.112, .999, .141, -.041, .013, -.011, .0062, .192, pine, 121, .29);
    stag(.068, .973, .027, .076, .182, [clay, mulberry, clay], 124, 6);
    grass(.118, .997, .028, .061, .24, .0044, .201, [pine, fringe, distant], 123, 6);

    return { base, depth, key, tag, plants };
}
