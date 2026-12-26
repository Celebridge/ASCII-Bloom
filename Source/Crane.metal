// An open paper model on a charcoal table. Coordinates are x, depth, and height.
struct CraneVertex {
    float3 position;
    float flex;
};

constant CraneVertex craneVertices[] = {
    {float3(-.37,  .00, .43),  .00},  // breast
    {float3( .39,  .00, .40),  .00},  // tail root
    {float3( .02,  .00, .60),  .00},  // ridge
    {float3(-.06, -.01, .02),  .00},  // keel
    {float3(-.25, -.21, .43),  .00},  // near shoulder and rump
    {float3( .26, -.20, .34),  .00},
    {float3(-.25,  .19, .41),  .00},  // far shoulder and rump
    {float3( .27,  .19, .36),  .00},
    {float3(-.51,-1.26,1.07), -.73},  // near wing tip, trailing edge, and fold
    {float3( .10,-1.00, .48), -.45},
    {float3(-.20,-.76, .72), -.33},
    {float3( .45, 1.09,1.18), 1.00},  // far wing tip, trailing edge, and fold
    {float3( .66,  .77, .65),  .67},
    {float3( .30,  .62, .85),  .44},
    {float3(-.58,  .01, .73),  .07},  // neck fold
    {float3(-.76,  .01,1.09),  .15},  // top of the head
    {float3(-1.075,.025,.963), .17},  // beak
    {float3(-.54, -.113,.68),  .07},  // near edge of the neck
    {float3(-.78, -.064,.99),  .15},  // jaw
    {float3(-.37, -.15, .34),  .00},  // neck heel
    {float3( .70,  .06, .57),  .08},  // tail fold
    {float3(1.19,  .13, .91),  .18},  // tail tip
    {float3( .78, -.074,.47),  .08},  // near edge of the tail
    {float3( .39, -.13, .32),  .00},  // tail heel
    {float3(-.48,  .075,.69),  .07},  // far edge of the neck
    {float3( .74,  .118,.51),  .08},  // far edge of the tail
};

struct CraneFace {
    uint3 vertices;
    float stock;
    float3 fold;
};

// The fold values mark only pressed creases and turned paper edges.
// Each entry weights the edge opposite the corresponding vertex.
constant CraneFace craneFaces[] = {
    {uint3(0,2,4),   .71, float3(.55, .00, .00)},
    {uint3(4,2,5),   .76, float3(.00, .00, .00)},
    {uint3(2,1,5),   .72, float3(.00, .00, .00)},
    {uint3(4,5,3),   .67, float3(.00, .00, .32)},
    {uint3(3,5,1),   .67, float3(.00, .00, .00)},
    {uint3(0,4,3),   .68, float3(.00, .00, .00)},
    {uint3(2,0,6),   .72, float3(.00, .00, .00)},
    {uint3(2,6,7),   .72, float3(.00, .00, .00)},
    {uint3(2,7,1),   .76, float3(.00, .00, .00)},
    {uint3(3,7,6),   .64, float3(.00, .00, .00)},
    {uint3(1,7,3),   .65, float3(.00, .00, .00)},
    {uint3(3,6,0),   .68, float3(.00, .00, .00)},
    {uint3(4,8,10),  .89, float3(.57, .00, .00)},
    {uint3(4,10,5),  .84, float3(.75, .00, .00)},
    {uint3(10,8,9),  .80, float3(.31, .00, .00)},
    {uint3(10,9,5),  .78, float3(.23, .00, .00)},
    {uint3(6,11,13), .94, float3(.75, .00, .00)},
    {uint3(6,13,7),  .88, float3(.47, .00, .00)},
    {uint3(13,11,12),.84, float3(.30, .00, .00)},
    {uint3(13,12,7), .80, float3(.25, .00, .00)},
    {uint3(0,14,17), .79, float3(.00, .00, .00)},
    {uint3(0,17,19), .72, float3(.00, .00, .00)},
    {uint3(19,0,4),  .71, float3(.42, .00, .00)},
    {uint3(19,4,3),  .69, float3(.00, .00, .00)},
    {uint3(14,15,18),.89, float3(.00, .00, .50)},
    {uint3(14,18,17),.84, float3(.00, .00, .00)},
    {uint3(15,16,18),.93, float3(.00, .00, .23)},
    {uint3(0,24,14), .78, float3(.00, .00, .00)},
    {uint3(24,15,14),.86, float3(.00, .00, .00)},
    {uint3(1,20,22), .77, float3(.00, .00, .00)},
    {uint3(1,22,23), .70, float3(.00, .00, .00)},
    {uint3(23,1,5),  .71, float3(.39, .00, .00)},
    {uint3(20,21,22),.86, float3(.00, .00, .58)},
    {uint3(1,25,20), .79, float3(.00, .00, .00)},
    {uint3(20,25,21),.82, float3(.00, .00, .00)},
};

constant float3 craneRight = float3(.95823, .28600, .00000);
constant float3 craneUp = float3(-.13534, .45345, .88099);
constant float3 craneView = float3(.25196, -.84419, .47304);
constant float2 craneShadowDirection = float2(1.20, .46);

static float craneCross(float2 a, float2 b) {
    return a.x * b.y - a.y * b.x;
}

static float craneNoise(uint2 i) {
    uint n = i.x * 1597334677u ^ i.y * 3812015801u;
    n = (n ^ (n >> 13)) * 2246822519u;
    return float((n ^ (n >> 16)) & 65535u) / 65535.0;
}

static float4 craneProject(CraneVertex point, float bend) {
    float3 p = point.position;
    p.z += point.flex * bend;
    p.y += point.flex * bend * .12;
    return float4(dot(p, craneRight), dot(p, craneUp), dot(p, craneView), p.z);
}

static float2 craneShadowPoint(float4 projected) {
    float2 shift = float2(dot(craneRight.xy, craneShadowDirection),
                          dot(craneUp.xy, craneShadowDirection) - craneUp.z);
    return projected.xy + projected.w * shift;
}

static bool craneTriangle(float2 p, float2 a, float2 b, float2 c, float margin,
                          thread float3 &weights, thread float3 &altitudes) {
    if (any(p < min(a, min(b, c)) - margin) || any(p > max(a, max(b, c)) + margin)) {
        return false;
    }

    float2 ab = b - a;
    float2 ac = c - a;
    float2 ap = p - a;
    float area = craneCross(ab, ac);
    if (abs(area) < .000005) {
        return false;
    }

    float u = craneCross(ap, ac) / area;
    float v = craneCross(ab, ap) / area;
    weights = float3(1.0 - u - v, u, v);
    if (margin == 0.0 && any(weights < 0.0)) {
        return false;
    }

    float2 bc = c - b;
    float3 edgeLengthsSquared = float3(dot(bc, bc), dot(ac, ac), dot(ab, ab));
    altitudes = abs(area) * rsqrt(max(edgeLengthsSquared, float3(.000001)));
    return all(weights * altitudes >= -margin);
}

static float craneEmbossOutline(float2 p) {
    float side = step(0.0, p.x);
    p.x = abs(p.x);
    float2 upper = p - float2(.43, mix(.23, .28, side));
    float2 lower = p - float2(.34, mix(-.24, -.20, side));
    upper = float2(upper.x - .52 * upper.y, upper.y + .43 * upper.x);
    lower = float2(lower.x + .38 * lower.y, lower.y - .39 * lower.x);
    float forewing = (length(upper * float2(2.35, 2.82)) - 1.0) * .34;
    float hindwing = (length(lower * float2(3.43, 3.94)) - 1.0) * .25;
    float body = (length(p * float2(15.0, 2.35)) - 1.0) * .10;
    float2 antenna = p - float2(.025, .34);
    float2 tip = float2(.17, .35);
    float reach = saturate(dot(antenna, tip) / dot(tip, tip));
    float feeler = length(antenna - reach * tip) - .017;
    return min(min(forewing, hindwing), min(body, feeler));
}

kernel void craneCells(texture2d<half, access::write> cells [[texture(0)]],
                       constant PaperFrame &f [[buffer(0)]],
                       uint2 i [[thread_position_in_grid]],
                       uint2 lane [[thread_position_in_threadgroup]],
                       uint2 tile [[threads_per_threadgroup]]) {
    uint2 size = uint2(cells.get_width(), cells.get_height());

    float2 uv = (float2(i) + .5) / float2(size);
    float2 screen = (uv - .5) * float2(f.aspect, -1.0);
    float scale = min(.387, f.aspect * .294);
    float center = min(f.aspect * .070, .14);
    float2 paper = (screen - float2(center, -.065 - .482 * scale)) / scale;
    float cellRadius = .63 / (scale * float(size.y));
    float scene = 1.0 - .095 * f.quiet + .035 * f.wake;
    float phase = f.time * .26179939;
    float cycle = phase - 5.36636;
    float breath = .5 + .5 * cos(cycle);
    float breeze = breath * breath * breath;
    float bend = (.019 * sin(phase) + .028 * breeze) * (1.0 - .32 * f.quiet);

    // Project each vertex once per tile, then accept only triangles whose
    // bounds meet it. Include the outline feather and the penumbra. Empty
    // lanes in the last tile must participate in both barriers.
    constexpr uint vertexCount = sizeof(craneVertices) / sizeof(craneVertices[0]);
    constexpr uint faceCount = sizeof(craneFaces) / sizeof(craneFaces[0]);
    static_assert(faceCount <= 64, "two words per tile");
    threadgroup float4 vertices[vertexCount];
    threadgroup atomic_uint visible[2];
    uint slot=lane.y*tile.x+lane.x;
    if(slot<2)atomic_store_explicit(&visible[slot],0u,memory_order_relaxed);
    if(slot<vertexCount)vertices[slot]=craneProject(craneVertices[slot],bend);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    if(slot<faceCount){
        float2 stepSize=float2(f.aspect,-1.f)/(float2(size)*scale);
        float2 base=paper-float2(lane)*stepSize;
        float2 end=base+float2(tile-1)*stepSize;
        float2 lo=min(base,end)-.0001f,hi=max(base,end)+.0001f;
        uint3 ids=craneFaces[slot].vertices;
        float4 a=vertices[ids.x],b=vertices[ids.y],c=vertices[ids.z];
        float2 u=craneShadowPoint(a),v=craneShadowPoint(b),w=craneShadowPoint(c);
        bool paperHit=all(max(a.xy,max(b.xy,c.xy))>=lo-cellRadius) &&
                      all(min(a.xy,min(b.xy,c.xy))<=hi+cellRadius);
        bool shadowHit=all(max(u,max(v,w))>=lo-.047f) && all(min(u,min(v,w))<=hi+.047f);
        if(paperHit || shadowHit)
            atomic_fetch_or_explicit(&visible[slot/32],1u<<(slot%32),memory_order_relaxed);
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);
    if(any(i>=size))return;

    float noise = craneNoise(i);
    float2 pool = (screen - float2(-.21, -.16)) * float2(.80, 2.10);
    pool.x += .34 * pool.y;
    float lightOnTable = saturate(1.0 - dot(pool, pool));
    lightOnTable *= lightOnTable;
    float table = .063 + .052 * lightOnTable;
    float fibre = sin(uv.y * 143.0 + 1.8 * sin(uv.x * 9.0));
    table += (.003 * fibre + .004 * (noise - .5)) * lightOnTable;

    bool objectArea = all(paper >= float2(-1.13, -.25)) && all(paper <= float2(1.23, 1.56));
    bool shadowArea = all(paper >= float2(-.60, -.63)) && all(paper <= float2(2.56, .65));
    float hitDepth = -100.0;
    float hitCoverage = 0.0;
    float faceLight = 0.0;
    float foldLight = 0.0;
    float shadow = 0.0;

    if (objectArea || shadowArea) {
        float3 lightWorld = normalize(float3(-craneShadowDirection, 1.0));
        float3 light = float3(dot(lightWorld, craneRight), dot(lightWorld, craneUp),
                              dot(lightWorld, craneView));
        // Iterate in the same order even when two faces have equal depth.
        uint bits=atomic_load_explicit(&visible[0],memory_order_relaxed);
        uint tail=atomic_load_explicit(&visible[1],memory_order_relaxed);
        while (bits || tail) {
            uint j=bits?ctz(bits):32+ctz(tail);
            if(bits)bits&=bits-1;else tail&=tail-1;
            CraneFace face = craneFaces[j];
            float4 a = vertices[face.vertices.x];
            float4 b = vertices[face.vertices.y];
            float4 c = vertices[face.vertices.z];
            float3 weights, altitudes;
            if (objectArea && craneTriangle(paper, a.xy, b.xy, c.xy, cellRadius, weights, altitudes)) {
                float depth = dot(weights, float3(a.z, b.z, c.z));
                float3 distances = weights * altitudes;
                float edge = min(distances.x, min(distances.y, distances.z));
                float coverage = smoothstep(-cellRadius, 0.0, edge);
                if (coverage > hitCoverage || (coverage == hitCoverage && depth > hitDepth)) {
                    hitDepth = depth;
                    hitCoverage = coverage;
                    float3 n = normalize(cross(b.xyz - a.xyz, c.xyz - a.xyz));
                    float diffuse = saturate(dot(n * select(-1.0, 1.0, n.z >= 0.0), light));
                    float height = dot(weights, float3(a.w, b.w, c.w));
                    float glow = saturate(height) * (.13 - .039 * paper.x);
                    faceLight = face.stock * (.307 + .454 * diffuse + glow);
                    float3 crease = face.fold * saturate(1.0 - distances / .018);
                    foldLight = max(crease.x, max(crease.y, crease.z));
                }
            }
            if (shadowArea && shadow < .97 && craneTriangle(paper, craneShadowPoint(a),
                craneShadowPoint(b), craneShadowPoint(c), .047, weights, altitudes)) {
                float3 edges = weights * altitudes;
                float signedDistance = min(edges.x, min(edges.y, edges.z));
                float height = dot(weights, float3(a.w, b.w, c.w));
                float blur = mix(.023, .063, saturate(height));
                float strength = mix(.94, .51, saturate(height));
                shadow = max(shadow, strength * smoothstep(-blur, blur * .45, signedDistance));
            }
        }
    }

    float2 contact = (paper - float2(.02, -.012)) * float2(5.5, 21.0);
    float shadowFalloff = 1.0 - .68 * smoothstep(.94, 2.06, paper.x);
    table -= .036 * shadow * shadowFalloff + .032 * exp2(-dot(contact, contact));

    if (hitCoverage > 0.0) {
        float sweptEdge = .72 * paper.x + .50 * paper.y - .47 - 1.42 * sin(cycle);
        float sheen = .104 * breeze * exp2(-16.0 * sweptEdge * sweptEdge);
        float stockGrain = .032 * (noise - .5) + .013 * fibre;
        float value = faceLight + .135 * foldLight + sheen + stockGrain;
        float printTone = value + .085 * (noise - .5);
        char symbol = printTone > .65 ? '=' : printTone > .52 ? '+' : printTone > .41 ? ':' : '.';
        if (noise > .88) {
            symbol = printTone > .59 ? '#' : printTone > .50 ? '/' : '-';
        }
        float ground = mix(table, .049 + .684 * value, hitCoverage) * scene;
        float ink = mix(ground, min(.94, (.250 + .98 * value) * scene), hitCoverage);
        cells.write(paperCell(symbol, ground, ink, 0.0), i);
        return;
    }

    float2 stamp = (paper - float2(.98, -.29)) * float2(10.9, 12.5);
    stamp = float2(stamp.x + .22 * stamp.y, stamp.y - .22 * stamp.x);
    if (all(abs(stamp) < 1.10)) {
        float reveal = (f.time - 44.498) / 3.0;
        float2 rim = float2(.032, -.074);
        float raised = 1.0 - smoothstep(-.045, .035, craneEmbossOutline(stamp + rim));
        float sunken = 1.0 - smoothstep(-.045, .035, craneEmbossOutline(stamp - rim));
        float outline = craneEmbossOutline(stamp);
        float lip = 1.0 - smoothstep(0.0, .040, abs(outline));
        table += (.041 * (raised - sunken) + .033 * lip) * exp2(-reveal * reveal);
    }

    char symbol = noise > .82 ? '.' : noise < .062 ? '-' : ' ';
    float ground = max(.049, table) * scene;
    float ink = ground + (.018 + .031 * lightOnTable) * (1.0 - .60 * shadow);
    constexpr char foldedLine[]="Paper dreams in wings.";
    if (i.y == uint(float(size.y)*.733)) {
        uint start=uint(float(size.x)*.221);
        if (i.x >= start && i.x-start < sizeof(foldedLine)-1) {
            symbol=foldedLine[i.x-start];
            ink+=.041;
        }
    }
    cells.write(paperCell(symbol, ground, ink, 0.0), i);
}
