// One portrait at a time. Changing the lens or the fish preserves water phase.
// Lighting and motion share the clock used by the native wallpaper extension.
template<int W> class Portrait final : public Painter {
    static constexpr int H=rowsFor(W);
    Plan plan=emptyPlan(-1);
    const Site* sites=nullptr;
    const Plants* plants=nullptr;
    std::unique_ptr<SpringLight> spring;
    std::unique_ptr<RiverLight> window;
    std::unique_ptr<PortraitBed<W>> bed;
    std::unique_ptr<gallery::House> house;
    std::unique_ptr<fin::Screen> resident;
    std::vector<uint8_t> background,display;

    // The sun is not directly overhead. Project the actual visible fin
    // samples down the incident ray, then soften them over the sand. A
    // fish turning end-on casts a narrower, shorter shadow automatically.
    void shadeSand(){
        const auto& f=*resident;
        if(f.r<f.l)return;
        constexpr int sx=128,sz=33;
        constexpr float cellArea=float(sx*sz)/(W*H);
        std::array<float,sx*sz> mask{},tmp{};
        float z=.812f+.211f*f.swimDepth;
        float area=cellArea*(.45f+.40f*spring->strength());
        float ray=spring->slope();
        for(int row=f.top;row<=f.bottom;row++){
            float y=(row+.5f)/H;
            float slip=ray*(z-y);
            int v=row*f.my+1-f.oy;
            for(int col=f.l;col<=f.r;col++){
                const auto& s=f.fragments[v*f.fw+col*f.mx-f.ox];
                if(s.z<=-3)continue;
                const float u=((col+.5f)/W+slip)*(sx-1);
                const float d=(.48f+s.z*.56f+(y-f.sk.a.centreY)*.17f)*(sz-1);
                if(u<0||u>=sx-1||d<0||d>=sz-1)continue;
                int x=int(u),b=int(d);
                float ax=u-x,ay=d-b;
                auto dest=mask.data()+b*sx+x;
                dest[0]+=(1-ax)*(1-ay)*area;dest[1]+=ax*(1-ay)*area;
                dest[sx]+=(1-ax)*ay*area;dest[sx+1]+=ax*ay*area;
            }
        }
        for(int pass=0;pass<5;pass++){
            for(int b=1;b<sz-1;b++)for(int x=1;x<sx-1;x++){
                int k=b*sx+x;
                tmp[k]=.25f*(mask[k-1]+mask[k+1])+.5f*mask[k];
            }
            for(int b=1;b<sz-1;b++)for(int x=1;x<sx-1;x++){
                int k=b*sx+x;
                mask[k]=.25f*(tmp[k-sx]+tmp[k+sx])+.5f*tmp[k];
            }
        }
        int x0=std::max(0,f.l-int(W*.07f)),x1=std::min(W,f.r+int(W*.27f));
        float power=.24f*spring->strength();
        for(int j=std::max(f.bottom+1,int(H*(z-.108f)));j<H;j++){
            float d=(.48f+((j+.5f)/H-z)*4.7f)*(sz-1);
            if(d<0||d>=sz-1)continue;
            int b=int(d);float fy=d-b;
            for(int i=x0;i<x1;i++){
                int k=j*W+i;
                if(sites[k].tag!=3||bed->waterDepth[k]!=sites[k].depth*.01f)continue;
                float u=(i+.5f)/W*(sx-1);
                const float* m=&mask[b*sx+int(u)];
                float a=fin::mix(m[0],m[1],u-int(u)),c=fin::mix(m[sx],m[sx+1],u-int(u));
                float shadow=fin::mix(a,c,fy);
                if(shadow<.008f)continue;
                auto p=bed->cells+4*k;
                float fade=power*shadow/(.65f+shadow);
                p[1]=uint8_t(p[1]*(1-fade)+.5f);
                p[2]=uint8_t(p[2]*(1-.89f*fade)+.5f);
                p[3]=uint8_t(p[3]*(1-.69f*fade)+.5f);
            }
        }
    }
    void studioLight(){
        if(house&&house->mode==plan.illumination)return;
        house=std::make_unique<gallery::House>(W,H,plan.habitat-14,plan.illumination);
        background.resize(W*H*4);display.resize(W*H*4);
        for(int k=0;k<W*H;k++){
            auto& s=sites[k];auto p=background.data()+4*k;
            p[0]=s.glyph;p[1]=s.r;p[2]=s.g;p[3]=s.b;
            house->tag[k]=s.tag;
        }
        house->develop(background.data());
    }
public:
    void setPlan(const Plan& p) override{
        if(p.habitat!=plan.habitat){
            sites=nullptr;plants=nullptr;
            spring.reset();house.reset();bed.reset();window.reset();
        }
        if(plan.illumination!=p.illumination)window.reset();
        plan=p;
    }
    bool scenery(const Site *source,const Route *)override{
        if(!source||!bettaHabitat(plan.habitat))return false;
        sites=source;house.reset();window.reset();return true;
    }
    void setPlants(const Plants *active)override{plants=active;}
    Frame draw(double seconds,AquaOptions,AquaCue,Pointer)override{
        if(!sites)return {};
        uint8_t *pixels=nullptr;
        if(sunny(plan.habitat)){
            if(!bed)bed=std::make_unique<PortraitBed<W>>();
            bed->plants=plants;bed->layout=plan.habitat;
            if(!spring||spring->lightMode()!=plan.illumination)
                spring=std::make_unique<SpringLight>(plan.habitat==13,plan.illumination);
            spring->draw(*bed,sites,seconds);
            bed->packRGB();
            pixels=bed->cells;
        }else if(scape(plan.habitat)!=plan.habitat){
            const int h=scape(plan.habitat);
            if(!bed)bed=std::make_unique<PortraitBed<W>>();
            if(!window)window=windowLight<W>(h,sites,plan.illumination);
            window->trace(seconds*(habitat(h).current==Current::Quiet?.35:.59));
            bed->time=seconds;bed->layout=h;bed->plants=plants;
            bed->habitatID=h==0?old:garden;
            bed->optics=window.get();
            bed->print({sites},h);
            bed->packRGB();
            pixels=bed->cells;
        }else{
            studioLight();
            display=background;
            house->scatter(seconds,display.data());
            pixels=display.data();
        }
        int fish=bettaIn(plan);
        if(fish<0){resident.reset();return {pixels,W,H};}
        const auto kind=fin::Kind(fish-originalSpecies);
        if(!resident||resident->mat.kind!=kind)resident=std::make_unique<fin::Screen>(kind,W,H);
        resident->sun=spring?&spring->skyLight:window?window.get():house->light.get();
        resident->foreground=bed?bed->waterDepth:nullptr;
        constexpr float lengths[]={.095f,.20f,.245f};
        const float size=lengths[std::min<int>(plan.framing,2)];
        auto pose=fin::tour(seconds,kind,size);
        if(window){
            const int h=scape(plan.habitat);
            pose.centreX=(h==0?.439f:.50f)+(pose.centreX-.5f)*(h==2?.78f:.92f);
            pose.centreY-=h==6?.012f:.054f;
            resident->swimDepth=.248f+(pose.size/size-.913f)*1.52f;
        }else if(spring){
            pose.centreY-=plan.habitat==13?.047f:.062f;
            pose.centreX=.5f+(pose.centreX-.5f)*(plan.habitat==13?.81f:1.08f);
            resident->swimDepth=.213f+(pose.size/size-.913f)*1.68f;
        }
        resident->paint(pose,pixels);
        if(spring)shadeSand();
        return {pixels,W,H};
    }
};
