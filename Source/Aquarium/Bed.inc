// Both mixed tanks and a single portrait share the same bottom, leaf
// geometry and fixed type grid. No fish-sized depth buffer lives here.
    static constexpr int columns=W, H=rowsFor(W), N=W*H;
    const RiverLight *optics=nullptr;
    const Plants *plants=nullptr;
    int layout=-1;
    uint8_t symbol[N],cells[4*N];
    float rgb[3*N],grain[N],waterDepth[N];
    static double fract(double x){return x-floor(x);}
    static int stdClamp(int x,int a,int b){return x<a?a:x>b?b:x;}
    static inline uint8_t channel(float v){return uint8_t(std::clamp(v,0.f,1.f)*255.f+.5f);}
    void seedBed(){
        for(int k=0;k<N;k++)grain[k]=grainAt(401+k);
    }
    const uint8_t* packRGB(){
        int k=0;
#ifdef __aarch64__
        for(;k+16<=N;k+=16)packCellBlock(symbol+k,rgb+3*k,cells+4*k);
#endif
        for(;k<N;k++){
            cells[4*k]=symbol[k];
            for(int c=0;c<3;c++)cells[4*k+1+c]=channel(rgb[3*k+c]);
        }
        return cells;
    }
    #include "PlantInk.inc"
