#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

// The catalogue describes a virtual exhibit, not live-animal care advice.
// Motion, group sizes, temperature envelopes, space and limits below are
// design parameters. Observed behaviour and measurements are cited in Docs.
namespace aquarium {
constexpr int originalHabitats=10,originalSpecies=42;
// A backdrop and the residents saved for it have separate identities.
// Keep the original slot numbers, including both sunny portrait drafts.
constexpr int habitatCount=22,bettaEnd=50,speciesCount=52;
constexpr bool blueWater(int h){return h==20||h==21;}
constexpr bool pelagic(int id){return id==50||id==51;}
constexpr bool betta(int id){return id>=originalSpecies&&id<bettaEnd;}
constexpr bool bettaHabitat(int h){return h>=12&&h<20;}
constexpr bool sunny(int h){return h>=10&&h<=13;}
constexpr int studioMaxLevel(int){return 5;}
constexpr int scape(int layout){
    switch(layout){
        case 12:return 10;
        case 13:return 11;
        case 17:return 0;
        case 18:return 2;
        case 19:return 6;
        default:return layout;
    }
}
constexpr int soloLayout(int layout){
    switch(scape(layout)){
        case 0:return 17;
        case 2:return 18;
        case 6:return 19;
        case 10:return 12;
        case 11:return 13;
        case 14:case 15:case 16:return layout;
        default:return -1;
    }
}
constexpr int habitatBand(int layout){
    switch(scape(layout)){
        case 1:case 3:case 10:return 0;  // Streams
        case 2:case 5:case 11:return 1;  // Planted waters
        case 0:case 6:return 2;          // Blackwater
        case 7:case 8:case 9:case 20:case 21:return 3;   // Coastal waters
        case 4:case 14:case 15:case 16:return 4; // Display tanks
        default:return -1;
    }
}
constexpr int maxAnimals=72;
enum class Ground { Sand, Stone, Lawn, Glass, Reef, Grass };
enum class Action { School, Cruise, Glide, Display, Bottom, Hover, Graze, Dart, Host, Dragon, Shrimp };
enum class Zone { Surface, Upper, Middle, Low, Floor, Shelter };
enum class Current { Quiet=0,Slow=1,Moving=2,Swift=3 };
enum Features : unsigned { Open=1,Roots=2,Vegetation=4,Sand=8,Rock=16,Coral=32,Anemone=64,Caves=128,Run=256 };
struct Habitat {
    const char *zh,*en,*flowZh,*flowEn;
    bool marine;
    int celsius;
    Ground ground;
    Current current;
    unsigned features;
    int room; // Visual space. Not a volume in litres.
    float x,y; // Centre of the primary swimming lane.
};
inline constexpr Habitat habitats[habitatCount]={
    {"旧缸","Amber","缓流","Slow current",false,25,Ground::Sand,Current::Slow,Open|Roots|Sand|Caves,86,.42f,.40f},
    {"浅溪","Shallow Stream","急流","Swift current",false,23,Ground::Stone,Current::Swift,Open|Rock|Sand|Run,80,.45f,.39f},
    {"青谷","Green Valley","缓流","Slow current",false,26,Ground::Lawn,Current::Slow,Vegetation|Roots|Open|Sand|Rock,74,.51f,.39f},
    {"濠梁","Haoliang","水流适中","Moderate flow",false,25,Ground::Stone,Current::Moving,Vegetation|Roots|Open|Rock|Run|Sand,152,.51f,.43f},
    {"澄镜","Still Glass","缓流","Slow current",false,26,Ground::Glass,Current::Slow,Open|Run,100,.50f,.48f},
    {"石原","Stone Meadow","水流适中","Moderate flow",false,24,Ground::Lawn,Current::Moving,Open|Vegetation|Rock|Sand|Run,86,.51f,.37f},
    {"黑水林","Flooded Forest","静水","Still water",false,27,Ground::Sand,Current::Quiet,Open|Roots|Vegetation|Sand|Caves,78,.48f,.43f},
    {"珊瑚潟湖","Coral Lagoon","缓流","Slow current",true,26,Ground::Reef,Current::Slow,Coral|Sand|Caves|Rock|Anemone|Open,80,.50f,.42f},
    {"外礁坡","Reef Slope","水流适中","Moderate flow",true,25,Ground::Reef,Current::Moving,Coral|Caves|Rock|Open|Sand|Run,92,.58f,.40f},
    {"海草湾","Seagrass Bay","缓流","Slow current",true,26,Ground::Grass,Current::Slow,Vegetation|Rock|Sand|Caves|Open,72,.52f,.43f},
    {"晴汀","Sunlit Shoal","缓流","Slow current",false,25,Ground::Sand,Current::Slow,Open|Sand|Rock|Vegetation,94,.48f,.40f},
    {"林泉","Spring Grove","缓流","Slow current",false,25,Ground::Lawn,Current::Slow,Open|Sand|Rock|Vegetation|Roots,78,.51f,.38f},
    // The same two scapes are available as single-fish studies, with
    // independent drafts and a closer, slower camera than the group tanks.
    {"晴汀","Sunlit Shoal","微流","Gentle",false,25,Ground::Sand,Current::Quiet,Open|Sand|Rock|Vegetation,1,.50f,.43f},
    {"林泉","Spring Grove","微流","Gentle",false,25,Ground::Lawn,Current::Quiet,Open|Sand|Rock|Vegetation|Roots,1,.50f,.39f},
    {"月白","Celadon Moon","微流","Gentle",false,25,Ground::Stone,Current::Quiet,Open|Vegetation,1,.50f,.44f},
    {"朱漆","Vermilion","微流","Gentle",false,25,Ground::Stone,Current::Quiet,Open|Vegetation,1,.50f,.44f},
    {"玻璃花房","Glasshouse","微流","Gentle",false,25,Ground::Stone,Current::Quiet,Open|Vegetation,1,.50f,.44f},
    {"旧缸","Amber","缓流","Slow current",false,25,Ground::Sand,Current::Slow,Open|Roots|Sand|Caves,1,.42f,.40f},
    {"青谷","Green Valley","缓流","Slow current",false,26,Ground::Lawn,Current::Slow,Vegetation|Roots|Open|Sand|Rock,1,.51f,.39f},
    {"黑水林","Flooded Forest","静水","Still water",false,27,Ground::Sand,Current::Quiet,Open|Roots|Vegetation|Sand|Caves,1,.48f,.43f},
    {"蓝水岬","Blue Cape","洋流","Ocean current",true,25,Ground::Reef,Current::Moving,Open|Run|Rock|Sand,152,.54f,.40f},
    {"珊瑚水道","Coral Channel","潮流","Tidal current",true,26,Ground::Reef,Current::Moving,Open|Run|Rock|Caves|Coral|Sand,136,.49f,.39f}
};
struct Species {
    const char *zh,*en,*latin,*moveZh,*moveEn;
    bool marine;
    int group; // First suggested addition. Single additions remain possible.
    Action action;
    Zone zone;
    float length, speed, cadence, turn;
    int cost,limit;
    int low=21,high=28,flow=2;
    unsigned needs=0; // One suitable feature suffices.
    bool exclusive=false;
};
constexpr Species unused={"","","","","",false,0,Action::School,Zone::Middle,0,0,0,0,0,0};
inline constexpr Species residents[speciesCount]={
    {"红绿灯","Neon tetra","Paracheirodon innesi","中层 · 蓝线群游","Midwater · schooling",false,8,Action::School,Zone::Middle,.092f,.139f,2.1f,3.3f,2,48,21,27,2},
    unused,unused, // Identifiers 1, 2 and 9 belong to the original compositions.
    {"皇室青魔鬼","Imperial lapis","Hyphessobrycon sp. ‘Imperial Lapis’","中层 · 红鳍巡游","Midwater · quick turns",false,5,Action::School,Zone::Middle,.115f,.127f,2.1f,3.1f,3,20,23,28,2},
    {"黄金二线刚果","Golden Congo","Phenacogrammus aurantiacus","中层 · 金带长鳍","Midwater · trailing fins",false,4,Action::Glide,Zone::Middle,.151f,.135f,1.49f,2.7f,4,16,22,28,2,Open},
    {"虹彩二线刚果","Iridescent Congo","Phenacogrammus aurantiacus","中层 · 虹彩长鳍","Midwater · iridescent",false,4,Action::Glide,Zone::Middle,.151f,.125f,1.50f,2.7f,4,16,22,28,2,Open},
    {"霓虹燕子","Forktail blue-eye","Pseudomugil furcatus","上层 · 相遇展鳍","Upper · fin displays",false,5,Action::Display,Zone::Upper,.112f,.137f,2.5f,3.6f,3,20,23,28,2},
    {"熊猫鼠","Panda cory","Hoplisoma panda","底层 · 低头拱砂","Bottom · sifts sand",false,4,Action::Bottom,Zone::Floor,.107f,.071f,1.7f,3.6f,3,12,20,26,3,Sand},
    {"紫罗兰鼠","Smudge spot cory","Hoplisoma simile","底层 · 停走觅食","Bottom · stop and forage",false,4,Action::Bottom,Zone::Floor,.106f,.065f,1.72f,3.8f,3,12,22,28,2,Sand},
    unused,
    {"黑尾大勾","Blackline tail tetra","Moenkhausia costae","中层 · 整群折返","Midwater · shoals in arcs",false,10,Action::School,Zone::Middle,.117f,.174f,2.16f,2.9f,2,72,22,28,3,Open},
    {"斑马鱼","Zebrafish","Danio rerio","上层 · 冲刺滑行","Upper · burst and glide",false,8,Action::Dart,Zone::Upper,.104f,.202f,2.9f,4.1f,2,36,19,27,3},
    {"红鼻剪刀","Rummy-nose tetra","Petitella bleheri","中层 · 同向疾游","Midwater · synchronizes",false,9,Action::School,Zone::Middle,.107f,.184f,2.41f,3.1f,2,40,24,29,2},
    {"孔雀鱼","Guppy","Poecilia reticulata","上层 · 扇尾转向","Upper · fan tail",false,4,Action::Dart,Zone::Upper,.107f,.111f,2.42f,4.3f,3,18,22,28,2},
    {"暹罗斗鱼","Siamese fighting fish","Betta splendens","上层 · 悬停展尾","Upper · hover and flare",false,1,Action::Hover,Zone::Upper,.171f,.058f,1.35f,2.45f,13,1,24,29,1,Vegetation|Roots},
    {"神仙鱼","Freshwater angelfish","Pterophyllum scalare","中层 · 侧身缓行","Midwater · slow glide",false,2,Action::Glide,Zone::Middle,.185f,.076f,1.18f,1.8f,10,6,24,29,1,Vegetation|Roots},
    {"七彩神仙","Discus","Symphysodon spp.","中层 · 缓慢列游","Midwater · drifting group",false,3,Action::Glide,Zone::Middle,.203f,.071f,1.14f,1.61f,11,6,26,30,1,Open},
    {"三角灯","Harlequin rasbora","Trigonostigma heteromorpha","中上层 · 结队穿草","Upper · darts past stems",false,7,Action::School,Zone::Upper,.105f,.136f,2.15f,3.3f,2,30,22,28,2},
    {"珍珠马甲","Pearl gourami","Trichopodus leerii","上层 · 探须慢行","Upper · trailing feelers",false,2,Action::Cruise,Zone::Upper,.182f,.074f,1.33f,2.1f,8,5,24,29,1,Vegetation|Roots},
    {"公子小丑","Ocellaris clownfish","Amphiprion ocellaris","礁间 · 短程折返","Shelter · short loops",true,2,Action::Host,Zone::Shelter,.134f,.095f,2.6f,4.3f,6,2,24,28,2,Anemone|Coral},
    {"蓝吊","Blue tang","Paracanthurus hepatus","中层 · 长弧巡游","Midwater · wide turns",true,1,Action::Cruise,Zone::Middle,.209f,.180f,1.55f,2.14f,15,2,24,28,3,Run|Coral},
    {"黄吊","Yellow tang","Zebrasoma flavescens","中下层 · 贴礁啄食","Lower · grazes the reef",true,1,Action::Graze,Zone::Low,.179f,.126f,1.77f,2.53f,12,2,23,29,3,Rock},
    {"青绿光鳃雀鲷","Blue-green chromis","Chromis viridis","中上层 · 结群回礁","Upper · reef shoal",true,7,Action::School,Zone::Upper,.109f,.149f,2.38f,3.7f,3,28,23,29,3,Coral},
    {"泗水玫瑰","Banggai cardinalfish","Pterapogon kauderni","礁间 · 定点悬停","Shelter · hovering",true,2,Action::Hover,Zone::Shelter,.138f,.048f,1.68f,3.1f,6,5,24,29,1,Caves|Vegetation},
    {"皇家格兰玛","Royal gramma","Gramma loreto","岩檐 · 藏身折返","Cave · short dashes",true,1,Action::Host,Zone::Shelter,.124f,.098f,2.18f,3.61f,6,1,24,28,2,Caves},
    {"火焰虾虎","Firefish goby","Nemateleotris magnifica","洞口 · 悬停立鳍","Shelter · erects dorsal",true,1,Action::Dart,Zone::Low,.135f,.088f,1.95f,4.4f,6,2,24,28,2,Caves},
    {"七彩麒麟","Mandarinfish","Synchiropus splendidus","底层 · 贴底点跃","Bottom · short hops",true,1,Action::Graze,Zone::Floor,.114f,.057f,1.69f,4.1f,5,2,24,28,1,Rock},
    {"黄龙","Yellow wrasse","Halichoeres chrysus","中下层 · 掠过沙地","Lower · skims the sand",true,1,Action::Cruise,Zone::Low,.159f,.165f,2.23f,3.21f,8,3,23,28,3,Sand},
    {"医生鱼","Bluestreak cleaner","Labroides dimidiatus","礁间 · 摇摆招引","Reef · cleaning dance",true,1,Action::Display,Zone::Middle,.139f,.134f,2.61f,3.8f,6,2,24,29,3,Coral|Rock},
    {"宝莲灯","Cardinal tetra","Paracheirodon axelrodi","中层 · 通体红带","Midwater · red stripe",false,8,Action::School,Zone::Middle,.098f,.135f,2.08f,3.15f,2,44,23,29,2},
    {"企鹅灯","Blackline penguinfish","Thayeria boehlkei","上层 · 仰头斜游","Upper · head-up drift",false,6,Action::School,Zone::Upper,.112f,.111f,1.93f,2.74f,3,26,22,28,2},
    {"玻璃猫","Glass catfish","Kryptopterus vitreolus","中层 · 迎流悬游","Midwater · faces current",false,5,Action::Hover,Zone::Middle,.145f,.086f,1.76f,2.69f,4,16,23,27,2,Vegetation|Roots},
    {"超级红龙","Super red arowana","Scleropages formosus","上层 · 朱红鳞缘","Upper · red scales",false,1,Action::Dragon,Zone::Upper,1.f,.12f,.42f,1.f,100,1,24,29,1,Run,true},
    {"过背金龙","Crossback gold","Scleropages formosus","上层 · 金色扇尾","Upper · golden fan tail",false,1,Action::Dragon,Zone::Upper,.97f,.12f,.42f,1.f,100,1,24,29,1,Run,true},
    {"银龙","Silver arowana","Osteoglossum bicirrhosum","上层 · 长鳍起伏","Upper · long fins",false,1,Action::Dragon,Zone::Upper,1.06f,.12f,.42f,1.f,100,1,24,29,1,Run,true},
    {"极火虾","Fire red shrimp","Neocaridina davidi","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"蓝丝绒虾","Blue velvet shrimp","Neocaridina davidi","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"黄金米虾","Yellow shrimp","Neocaridina davidi","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"雪球虾","Snowball shrimp","Neocaridina sp.","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"橙米虾","Orange shrimp","Neocaridina davidi","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"红琉璃虾","Red rili shrimp","Neocaridina davidi","底层 · 透明腰带","Bottom · clear band",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"青玉虾","Jade shrimp","Neocaridina davidi","底层 · 拂须慢爬","Bottom · grazing",false,4,Action::Shrimp,Zone::Floor,.06f,.02f,.5f,1.f,1,12,20,27,2,Rock|Vegetation|Roots},
    {"蝶翼半月","Butterfly halfmoon","Betta splendens","青蓝闪鳞 · 白边展扇","Blue scales · white-edged fan",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"绣球","Rosetail","Betta splendens","粉白叠褶 · 玫瑰尾","Layered rose folds",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"紫罗兰大耳","Lilac dumbo","Betta splendens","双扇胸鳍 · 悬停","Paired pectoral fans",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"星点锦鲤将军","Galaxy koi plakat","Betta splendens","短鳍 · 斑彩闪鳞","Short fins · dappled scales",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"叉尾国斗","Paradise fish","Macropodus opercularis","青蓝竖纹 · 燕尾","Blue bands · forked tail",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"圆尾国斗","Roundtail paradise","Macropodus ocellatus","茶色鱼身 · 青斑圆尾","Bronze and turquoise",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"青铜狮王","Bronze crowntail","Betta splendens","冠尾 · 鳍条舒展","Extended crown rays",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"朱砂半月","Cinnabar halfmoon","Betta splendens","银白鱼身 · 朱砂长鳍","Pale body · scarlet fan",false,1,Action::Hover,Zone::Middle,.20f,.05f,1.f,2.f,1,1},
    {"大眼鲹","Bigeye scad","Selar crumenophthalmus","中上层 · 银鳞密群折返","Upper · silver turns",true,12,Action::School,Zone::Upper,.115f,.183f,2.18f,2.85f,2,72,22,29,3,Run},
    {"黄蓝背梅鲷","Blue fusilier","Caesio teres","中层 · 黄尾成队掠礁","Midwater · reef sweeps",true,10,Action::School,Zone::Middle,.130f,.161f,2.09f,2.61f,3,44,23,29,3,Run}
};
inline bool available(int id){return id>=0&&id<speciesCount&&residents[id].limit>0;}
inline const Species& species(int id){return available(id)?residents[id]:unused;}
inline const Habitat& habitat(int id){return habitats[id>=0&&id<habitatCount?id:0];}
struct Plan {
    int habitat=0;
    std::array<uint8_t,speciesCount> count{};
    uint8_t framing=1,illumination=2;
    int total()const{int n=0;for(auto k:count)n+=k;return n;}
    bool operator==(const Plan& other)const{
        return habitat==other.habitat&&count==other.count&&framing==other.framing&&illumination==other.illumination;
    }
    bool operator!=(const Plan& other)const{return !(*this==other);}
};
inline Plan emptyPlan(int id){
    Plan p;p.habitat=id;
    if(id==14||id==15||id==17||id==19)p.illumination=1;
    return p;
}
inline int bettaIn(const Plan& p){
    for(int i=originalSpecies;i<bettaEnd;i++)if(p.count[i])return i;
    return -1;
}
inline int usedRoom(const Plan& p){
    int n=0;
    for(int i=0;i<speciesCount;i++)n+=p.count[i]*residents[i].cost;
    return n;
}
inline bool dragon(int id){return id>=32&&id<=34;}
inline int dragonIn(const Plan& p){
    for(int i=32;i<=34;++i)if(p.count[i])return i;
    return -1;
}
enum class Admission { Yes, Invalid, Fresh, Sea, Big, Private, Warm, Cold, Rapids, Shelter, Single, Full, Shrimp, Conflict, BettaOnly, OtherTank };
inline Admission eligibility(const Plan& p,int id){
    if(p.habitat<0||p.habitat>=habitatCount||!available(id))return Admission::Invalid;
    const auto& fish=species(id);
    const auto& env=habitat(p.habitat);
    if(env.marine!=fish.marine)return fish.marine?Admission::Sea:Admission::Fresh;
    if(bettaHabitat(p.habitat)){
        if(!betta(id))return Admission::BettaOnly;
        return p.count[id]?Admission::Single:Admission::Yes;
    }
    if(betta(id))return Admission::OtherTank;
    if(fish.exclusive && env.ground!=Ground::Glass)return Admission::Big;
    if(!fish.exclusive && env.ground==Ground::Glass)return Admission::Private;
    if(env.celsius>fish.high)return Admission::Warm;
    if(env.celsius<fish.low)return Admission::Cold;
    if(int(env.current)>fish.flow)return Admission::Rapids;
    if(fish.needs && !(env.features & fish.needs))return Admission::Shelter;
    if(p.count[id]>=fish.limit)return Admission::Single;
    if(fish.exclusive)return Admission::Yes; // Replacing a different arowana.
    if((id==14&&(p.count[13]||p.count[15]||p.count[18]))||((id==13||id==15||id==18)&&p.count[14]))return Admission::Conflict;
    if(fish.action==Action::Shrimp){
        int n=0;for(int i=35;i<originalSpecies;i++)n+=p.count[i];
        if(n>=16)return Admission::Shrimp;
    }
    if(p.total()>=maxAnimals||usedRoom(p)+fish.cost>env.room)return Admission::Full;
    return Admission::Yes;
}
inline const char *reason(const Plan& p,int id,bool zh){
    switch(eligibility(p,id)){
        case Admission::Yes:return nullptr;
        case Admission::Fresh:return zh?"需要淡水":"Freshwater only";
        case Admission::Sea:return zh?"需要海水":"Marine only";
        case Admission::Big:return zh?"龙鱼请选澄镜缸":"Choose Still Glass";
        case Admission::Private:return zh?"这座缸供龙鱼独游":"Arowana exhibit only";
        case Admission::BettaOnly:return zh?"这座缸供斗鱼独游":"Betta exhibit only";
        case Admission::OtherTank:return zh?"在居民中选择斗鱼独游":"Choose a solo betta under Residents";
        case Admission::Warm:return zh?"此缸水温偏高":"Tank too warm";
        case Admission::Cold:return zh?"此缸水温偏低":"Tank too cool";
        case Admission::Rapids:return zh?"此缸水流过快":"Current too fast";
        case Admission::Shelter:return zh?"缺少适合的栖息处":"Missing habitat";
        case Admission::Single:return zh?"已达同种上限":"Species limit";
        case Admission::Shrimp:return zh?"虾群已满":"Shrimp limit";
        case Admission::Conflict:return zh?"与缸内鱼种冲突":"Incompatible group";
        case Admission::Full:return zh?"游动空间已满":"Tank full";
        default:return zh?"不可放入":"Unavailable";
    }
}
inline bool valid(const Plan& p){
    if(p.habitat<0||p.habitat>=habitatCount||p.total()>maxAnimals)return false;
    if(p.framing>2||p.illumination>2)return false;
    if(bettaHabitat(p.habitat))return p.total()==0||(p.total()==1&&bettaIn(p)>=0);
    if(p.framing!=1||p.illumination!=2)return false;
    Plan q=emptyPlan(p.habitat);
    for(int i=0;i<speciesCount;i++){
        if(!p.count[i])continue;
        if(!available(i)||p.count[i]>species(i).limit|| (dragon(i)&&q.total()))return false;
        if(eligibility(q,i)!=Admission::Yes)return false;
        q.count[i]=p.count[i];
    }
    int shrimp=0;for(int i=35;i<originalSpecies;i++)shrimp+=p.count[i];
    return shrimp<=16&&usedRoom(p)<=habitat(p.habitat).room;
}
inline bool change(Plan& p,int id,int delta){
    if(!available(id)||!valid(p)||delta==0||delta>maxAnimals||delta< -maxAnimals)return false;
    if(delta>0&&eligibility(p,id)!=Admission::Yes)return false;
    int n=int(p.count[id])+delta;
    if(n<0||n>species(id).limit)return false;
    Plan q=p;
    if(delta>0&&dragon(id))q=emptyPlan(p.habitat);
    if(delta>0&&betta(id))q.count.fill(0);
    q.count[id]=uint8_t(n);
    if(!valid(q))return false;
    p=q;return true;
}
inline int suggestedAdd(const Plan& p,int id){
    if(!available(id)||eligibility(p,id)!=Admission::Yes)return 0;
    for(int n=p.count[id]?1:species(id).group;n>0;n--){
        Plan q=p;if(change(q,id,n))return n;
    }
    return 0;
}
inline Plan recommended(int id){
    Plan p=emptyPlan(id);
    auto add=[&](int item,int count){change(p,item,count);};
    switch(id){
        case 0:add(0,8);add(6,4);add(4,2);add(3,2);add(7,3);add(8,2);add(35,3);add(36,1);break;
        case 1:add(11,11);add(10,11);add(7,3);break;
        case 2:add(29,9);add(17,6);add(15,1);add(8,3);add(40,2);break;
        case 3:add(10,45);break;
        case 4:add(32,1);break;
        case 5:add(11,8);add(10,7);add(30,5);add(7,3);add(35,3);break;
        case 6:add(12,7);add(16,2);add(31,4);add(36,2);break;
        case 7:add(19,2);add(22,7);add(20,1);add(25,1);break;
        case 8:add(20,1);add(21,1);add(22,6);add(24,1);add(27,1);break;
        case 9:add(23,3);add(27,1);add(26,1);add(28,1);add(25,1);break;
        case 10:add(10,17);add(6,6);add(7,4);add(35,3);break;
        case 11:add(0,12);add(5,4);add(6,5);add(8,3);add(36,2);break;
        case 12:add(42,1);break;
        case 13:add(43,1);break;
        case 14:add(49,1);break;
        case 15:add(44,1);break;
        case 16:add(45,1);break;
        case 17:add(44,1);break;
        case 18:add(49,1);break;
        case 19:add(42,1);break;
        case 20:add(50,48);break;
        case 21:add(51,36);break;
        default:break;
    }
    return p;
}
// Keep older drafts and live handoffs byte-for-byte stable. Only the new
// habitats and a pre-existing reef with open-water fish need A3.
inline bool needsA3(const Plan& p){return blueWater(p.habitat)||p.count[50]||p.count[51];}
inline std::string encode(const Plan& p){
    if(!valid(p))return {};
    static constexpr char hex[]="0123456789abcdef";
    const bool wide=needsA3(p),extended=wide||p.habitat>=originalHabitats;
    std::string s=wide?"A3":extended?"A2":"A1";
    if(extended)s+=char('0'+p.habitat/10);
    s+=char('0'+p.habitat%10);
    if(extended){s+=char('0'+p.framing);s+=char('0'+p.illumination);}
    for(int i=0;i<(wide?speciesCount:extended?bettaEnd:originalSpecies);i++){
        const unsigned n=p.count[i];s+=hex[n>>4];s+=hex[n&15u];
    }
    return s;
}
inline bool decode(const std::string& s,Plan& out){
    const bool wide=s.size()==6+2*speciesCount && s.compare(0,2,"A3")==0;
    const bool extended=wide||(s.size()==6+2*bettaEnd && s.compare(0,2,"A2")==0);
    if(!extended && (s.size()!=3+2*originalSpecies||s.compare(0,2,"A1")!=0))return false;
    auto digit=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
    const int prefix=extended?6:3;
    for(int i=2;i<prefix;i++)if(s[i]<'0'||s[i]>'9')return false;
    Plan p=emptyPlan(extended?10*(s[2]-'0')+(s[3]-'0'):s[2]-'0');
    if(extended){
        if(!wide&&p.habitat<originalHabitats)return false;
        p.framing=s[4]-'0';p.illumination=s[5]-'0';
    }
    for(int i=0;i<(wide?speciesCount:extended?bettaEnd:originalSpecies);i++){
        int hi=digit(s[prefix+i*2]),lo=digit(s[prefix+1+i*2]);
        if(hi<0||lo<0)return false;
        p.count[i]=uint8_t(hi*16+lo);
    }
    if(!valid(p)||wide!=needsA3(p))return false;
    out=p;return true;
}
}
