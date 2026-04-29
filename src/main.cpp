// ╔══════════════════════════════════════════════════════════╗
//  SPACE SHOOTER  v5.0  —  Production Release
// ╠══════════════════════════════════════════════════════════╣
//  LEVELS: 1–20
//  BOSS LEVELS: 5 · 10 · 15 · 20
//    Lv  5  — GRAND WARLORD
//    Lv 10  — SUPREME COMMANDER
//    Lv 15  — GALACTIC OVERLORD
//    Lv 20  — THE ULTIMATE DESTROYER  (Game Win)
//
//  POWERUPS  (drop 40% from enemies):
//    Diamond (Pink)   — +1 HP
//    Hexagon (Gold)   — fire rate UP + bullet speed UP
//    Octagon (Cyan)   — bullet spread UP + bullet speed UP
//    Pentagon (Purple)— 3-second shield
//
//  CONTROLS:  WASD/Arrows move · SPACE fire · ESC pause
// ╚══════════════════════════════════════════════════════════╝

#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <string>

#include "../include/Player.h"
#include "../include/Bullet.h"
#include "../include/Enemy.h"
#include "../include/Assets.h"
#include "../include/Explosion.h"
#include "../include/EnemyBullet.h"
#include "../include/Powerup.h"
#include "../include/Boss.h"

enum GameState {
    MENU, PLAYING, PAUSED,
    BOSS_WARNING, LEVEL_TRANSITION,
    PLAYER_DEAD, GAME_OVER, GAME_COMPLETED
};

struct Particle {
    sf::CircleShape shape;
    sf::Vector2f    velocity;
    float           life, maxLife;
};

struct Notification {
    std::string text;
    sf::Color   color;
    float       x, y, life, maxLife;
};

struct Meteor {
    sf::RectangleShape body;
    float              dx, dy, life, maxLife;
};

struct Nebula {
    sf::CircleShape shape;
    float           dx, dy;
};

// ── Helpers ──────────────────────────────────────────────────
static int  loadHS() { std::ifstream f("highscore.txt"); int h=0; if(f) f>>h; return h; }
static void saveHS(int h) { std::ofstream f("highscore.txt"); if(f) f<<h; }

static std::string fmt7(int s) {
    std::ostringstream o; o<<std::setw(7)<<std::setfill('0')<<s; return o.str();
}

static void centreX(sf::Text &t, float y, float W=800.f) {
    sf::FloatRect r=t.getLocalBounds();
    t.setPosition(std::floor((W-r.width)/2.f-r.left), y);
}

static void burst(std::vector<Particle> &ps,
                  float x, float y, sf::Color c, int n, float spd, float life) {
    for(int i=0;i<n;i++){
        Particle p;
        p.shape.setRadius(1.5f+rand()%3);
        p.shape.setFillColor(c);
        p.shape.setPosition(x,y);
        float a=(rand()%360)*3.14159f/180.f;
        float s=spd*(0.4f+(rand()%60)/100.f);
        p.velocity={cosf(a)*s, sinf(a)*s};
        p.life=p.maxLife=life*(0.7f+(rand()%30)/100.f);
        ps.push_back(p);
    }
}

static sf::Color bulletTint(int power) {
    switch(power){
    case 1:  return sf::Color(255,255,255);
    case 2:  return sf::Color(110,235,255);
    case 3:  return sf::Color(255,228,55);
    case 4:  return sf::Color(255,125,25);
    default: return sf::Color(255,75,220);
    }
}

static bool isBossLevel(int lv) { return (lv%5==0); }
static bool isUltimateLv(int lv){ return (lv==20); }

static int waveKills(int lv){
    if(isBossLevel(lv)) return std::min(8,4+lv/5);
    return std::min(40,8+lv*2);
}
static int   bossHP(int lv){ return isUltimateLv(lv)?380:65+lv*15; }
static float bossSpd(int lv){ return isUltimateLv(lv)?200.f:125.f+lv*2.5f; }

static sf::Texture& bossTex(int lv){
    if(isUltimateLv(lv)) return Assets::finalBoss;
    if(lv==5)  return Assets::boss1;
    if(lv==10) return Assets::boss2;
    if(lv==15) return Assets::boss3;
    return Assets::boss1;
}

static std::string lvDesc(int lv){
    if(lv==20) return "ULTIMATE SHOWDOWN  —  FINAL BATTLE";
    if(lv==15) return "GALACTIC OVERLORD APPROACHES";
    if(lv==10) return "SUPREME COMMANDER RISES";
    if(lv== 5) return "THE GRAND WARLORD DESCENDS";
    const char *d[]={"HOSTILE TERRITORY","ENEMY REINFORCEMENTS","DANGER INTENSIFIES",
        "ELITE SQUADRON","DEEP SPACE ASSAULT","VOID PATROL","CRITICAL THREAT",
        "SWARM PROTOCOL","LAST STAND","THE GALAXY STRIKES BACK","SHADOW FLEET",
        "ZERO HOUR","DARK HORIZON","IRON LEGION","OBLIVION APPROACHES",
        "ANNIHILATION BEGINS","FINAL PUSH","DOOMSDAY WAVE","OMEGA ASSAULT"};
    return d[(lv-1)%19];
}

static void doReset(
    Player &player, int &score, int &lv,
    int &hp, int maxHp, int &lives,
    float &fireRate, int &bulletPower, float &bulletSpeed,
    float &spawnRate, float &spawnTimer, int &kills,
    float &shield, bool &pending, float &warnT, float &pickupFlash,
    std::vector<Bullet> &B, std::vector<Enemy> &E, std::vector<EnemyBullet> &EB,
    std::vector<Powerup> &P, std::vector<Explosion> &EX,
    std::vector<Particle> &PA, std::vector<Notification> &N,
    Boss *&boss, bool &bossFight)
{
    score=0; lv=1; hp=maxHp; lives=3;
    fireRate=200.f; bulletPower=1; bulletSpeed=620.f;
    spawnRate=1.5f; spawnTimer=0; kills=0;
    shield=0; pending=false; warnT=0; pickupFlash=0;
    B.clear(); E.clear(); EB.clear(); P.clear();
    EX.clear(); PA.clear(); N.clear();
    if(boss){delete boss;boss=nullptr;} bossFight=false;
    player=Player();
}

static sf::VertexArray makeScanlines(int W,int H){
    sf::VertexArray va(sf::Lines);
    for(int y=0;y<H;y+=3){
        va.append({{0.f,(float)y},sf::Color(0,0,0,10)});
        va.append({{(float)W,(float)y},sf::Color(0,0,0,10)});
    }
    return va;
}

// ════════════════════════════════════════════════════════════
int main()
{
    const int W=800, H=600;
    sf::RenderWindow window(sf::VideoMode(W,H),
        "SPACE SHOOTER  v5.0",
        sf::Style::Titlebar|sf::Style::Close);
    window.setFramerateLimit(60);
    std::srand((unsigned)std::time(nullptr));
    Assets::load();

    sf::Sprite bg;
    bg.setTexture(Assets::background);
    bg.setScale((float)W/Assets::background.getSize().x,
                (float)H/Assets::background.getSize().y);

    sf::Font font;
    font.loadFromFile("assets/arial.ttf");
    sf::VertexArray scanlines=makeScanlines(W,H);

    // State
    GameState gs=MENU;
    int highScore=loadHS();
    Player player;
    int hp=3, maxHp=3, lives=3;

    std::vector<Bullet>       bullets;
    std::vector<Enemy>        enemies;
    std::vector<Explosion>    explosions;
    std::vector<EnemyBullet>  enemyBullets;
    std::vector<Powerup>      powerups;
    std::vector<Particle>     particles;
    std::vector<Notification> notifs;

    Boss *boss=nullptr; bool bossFight=false, bossPending=false;
    float bossWarnT=0.f;
    int   score=0, lv=1, kills=0;
    float spawnRate=1.5f, spawnTimer=0;
    float fireRate=200.f, bulletSpeed=620.f;
    int   bulletPower=1;
    float shakeT=0, transT=0, shieldT=0, pickupFlashT=0, vcFireT=0;
    int   menuIdx=0, pauseIdx=0, goIdx=0;
    bool  showHow=false;

    sf::Clock frameClock, shootClock, eShootClock, bShootClock,
              deathClock, thrustClock, globalClock;

    // 3-layer starfield
    struct Star { sf::CircleShape s; float spd; };
    std::vector<Star> stars;
    for(int i=0;i<220;i++){
        Star st;
        int layer=rand()%3;
        st.spd=layer==0?(8.f+rand()%14):layer==1?(26.f+rand()%28):(58.f+rand()%55);
        float r=layer==0?0.6f:layer==1?1.1f:1.9f;
        st.s.setRadius(r);
        sf::Uint8 a=(sf::Uint8)(layer==0?55+rand()%45:layer==1?105+rand()%65:155+rand()%95);
        int c=rand()%3;
        if(c==0) st.s.setFillColor(sf::Color(255,255,255,a));
        else if(c==1) st.s.setFillColor(sf::Color(185,215,255,a));
        else st.s.setFillColor(sf::Color(255,255,185,a));
        st.s.setPosition((float)(rand()%W),(float)(rand()%H));
        stars.push_back(st);
    }

    // Nebula clouds
    std::vector<Nebula> nebulas;
    sf::Color nebCols[]={sf::Color(28,0,72,18),sf::Color(0,18,72,15),
                         sf::Color(58,0,28,13),sf::Color(0,32,58,15)};
    for(int i=0;i<8;i++){
        Nebula n;
        float r=80.f+rand()%140;
        n.shape.setRadius(r); n.shape.setPointCount(8);
        n.shape.setFillColor(nebCols[rand()%4]);
        n.shape.setOrigin(r,r);
        n.shape.setPosition((float)(rand()%W),(float)(rand()%H));
        n.dx=(rand()%6-3)*0.22f; n.dy=(rand()%5+2)*0.16f;
        nebulas.push_back(n);
    }

    // Menu meteors
    std::vector<Meteor> meteors;
    auto spawnMeteor=[&](){
        Meteor m;
        float len=45.f+rand()%80, ang=-0.42f;
        m.dx=cosf(ang)*215.f; m.dy=sinf(ang)*215.f;
        m.maxLife=0.9f+rand()%8*0.1f; m.life=m.maxLife;
        m.body.setSize({len,1.8f});
        m.body.setFillColor(sf::Color(200,225,255,185));
        m.body.setRotation(-24.f);
        m.body.setPosition((float)(rand()%900-100),(float)(rand()%300-150));
        meteors.push_back(m);
    };
    for(int i=0;i<5;i++) spawnMeteor();
    float meteorTimer=0;

    // ── Shapes ────────────────────────────────────────────────
    sf::RectangleShape hudBar({800,60});
    hudBar.setFillColor(sf::Color(2,5,24,238));

    sf::VertexArray hudGrad(sf::Quads,4);
    hudGrad[0].position={0,58};   hudGrad[0].color=sf::Color(40,90,255,55);
    hudGrad[1].position={800,58}; hudGrad[1].color=sf::Color(40,90,255,55);
    hudGrad[2].position={800,62}; hudGrad[2].color=sf::Color(0,0,0,0);
    hudGrad[3].position={0,62};   hudGrad[3].color=sf::Color(0,0,0,0);

    sf::CircleShape hpHeart(9.f,4);
    hpHeart.setOrigin(9,9);

    sf::RectangleShape wavBg({185,7}), wavFill({0,7});
    wavBg.setFillColor(sf::Color(12,16,50,210));
    wavBg.setOutlineColor(sf::Color(45,75,160,82)); wavBg.setOutlineThickness(1);
    wavBg.setPosition(308,28); wavFill.setPosition(308,28);

    sf::RectangleShape lvBadge({88,34});
    lvBadge.setFillColor(sf::Color(16,52,175,225));
    lvBadge.setOutlineColor(sf::Color(65,125,255,108)); lvBadge.setOutlineThickness(1.5f);
    lvBadge.setPosition(356,13);

    sf::RectangleShape shBg({74,6}), shFill({0,6});
    shBg.setFillColor(sf::Color(16,6,44,210));
    shBg.setOutlineColor(sf::Color(145,50,215,72)); shBg.setOutlineThickness(1);
    shBg.setPosition(505,28);
    shFill.setFillColor(sf::Color(195,72,255,215)); shFill.setPosition(505,28);

    sf::CircleShape wpnOrb(5.5f);
    wpnOrb.setOrigin(5.5f,5.5f);

    sf::RectangleShape bHpBg({576,17}), bHpFill({0,17});
    bHpBg.setFillColor(sf::Color(35,2,2,238));
    bHpBg.setOutlineColor(sf::Color(145,18,18,118)); bHpBg.setOutlineThickness(1);
    bHpBg.setPosition(112,63); bHpFill.setPosition(112,63);

    sf::RectangleShape darkOv({800,600}),flashOv({800,600});
    darkOv.setFillColor(sf::Color(0,0,0,172));

    auto mkPanel=[](float x,float y,float w,float h,sf::Color bg,sf::Color ol)->sf::RectangleShape{
        sf::RectangleShape p({w,h});
        p.setFillColor(bg); p.setOutlineColor(ol);
        p.setOutlineThickness(2); p.setPosition(x,y); return p;
    };
    sf::RectangleShape pausePanel=mkPanel(232,162,336,268,sf::Color(2,5,28,245),sf::Color(55,120,255,142));
    sf::RectangleShape goPanel   =mkPanel(165,115,470,365,sf::Color(3,1,14,245),sf::Color(185,28,28,138));
    sf::RectangleShape vcPanel   =mkPanel(145,95, 510,400,sf::Color(2,14,5,245),sf::Color(22,195,70,145));
    sf::RectangleShape howPanel  =mkPanel(158,85, 484,432,sf::Color(3,5,30,248),sf::Color(55,120,255,135));

    sf::CircleShape shRing(42.f);
    shRing.setFillColor(sf::Color::Transparent);
    shRing.setOutlineColor(sf::Color(195,72,255,178)); shRing.setOutlineThickness(3.f);
    shRing.setOrigin(42.f,42.f);

    // ── Text ──────────────────────────────────────────────────
    sf::Text titleTxt("SPACE SHOOTER",font,64);
    titleTxt.setStyle(sf::Text::Bold); titleTxt.setOutlineThickness(4);

    sf::Text tagTxt("20 LEVELS  ·  4 BOSSES  ·  DEFEND THE GALAXY",font,13);
    tagTxt.setFillColor(sf::Color(135,175,255,188));

    sf::Text menuHsTxt("",font,15);
    menuHsTxt.setFillColor(sf::Color(255,210,50));

    sf::Text mOpt[3];
    const char *mLbl[3]={"[ START GAME ]","[ HOW TO PLAY ]","[ EXIT ]"};
    for(int i=0;i<3;i++) mOpt[i]=sf::Text(mLbl[i],font,22);

    sf::Text hintTxt("WASD / Arrows   Move       SPACE   Shoot       ESC   Pause",font,11);
    hintTxt.setFillColor(sf::Color(72,95,145,145)); centreX(hintTxt,564);

    sf::Text verTxt("v5.0",font,10);
    verTxt.setFillColor(sf::Color(45,68,108)); verTxt.setPosition(768,584);

    sf::Text howTxt("",font,13);
    howTxt.setFillColor(sf::Color(178,210,255)); howTxt.setLineSpacing(1.45f);
    howTxt.setPosition(182,104);
    howTxt.setString(
        "CONTROLS\n"
        "   WASD / Arrow Keys   ——   Move ship\n"
        "   SPACE (hold)        ——   Shoot  (auto-fire)\n"
        "   ESC                 ——   Pause / Resume\n\n"
        "POWERUPS  (drop from destroyed enemies)\n"
        "   Diamond  (Pink)     ——   Restore 1 HP\n"
        "   Hexagon  (Gold)     ——   Fire rate UP + bullet speed UP\n"
        "   Octagon  (Cyan)     ——   +1 bullet spread + bullet speed UP\n"
        "   Pentagon (Purple)   ——   3-second shield (blocks all damage)\n\n"
        "LEVEL STRUCTURE\n"
        "   Levels 1-4, 6-9, 11-14, 16-19 :  Kill the wave to advance\n"
        "   Level  5   :  GRAND WARLORD\n"
        "   Level  10  :  SUPREME COMMANDER\n"
        "   Level  15  :  GALACTIC OVERLORD\n"
        "   Level  20  :  THE ULTIMATE DESTROYER  -- Victory!\n\n"
        "                      Press  ENTER  to return"
    );

    // HUD text
    sf::Text hudSLbl("SCORE",font,9),hudSVal("",font,22);
    hudSLbl.setFillColor(sf::Color(85,135,215)); hudSLbl.setPosition(10,4);
    hudSVal.setStyle(sf::Text::Bold); hudSVal.setFillColor(sf::Color::White);
    hudSVal.setPosition(10,16);

    sf::Text hudHSLbl("BEST",font,8),hudHSVal("",font,10);
    hudHSLbl.setFillColor(sf::Color(255,210,50,128)); hudHSLbl.setPosition(10,42);
    hudHSVal.setFillColor(sf::Color(255,210,50,148)); hudHSVal.setPosition(36,42);

    sf::Text hudHpLbl("HP",font,9);
    hudHpLbl.setFillColor(sf::Color(200,70,70)); hudHpLbl.setPosition(188,10);

    sf::Text hudWavLbl("",font,9);
    hudWavLbl.setFillColor(sf::Color(80,120,200)); hudWavLbl.setPosition(308,14);

    sf::Text hudShLbl("SHIELD",font,9);
    hudShLbl.setFillColor(sf::Color(175,60,235)); hudShLbl.setPosition(505,14);

    sf::Text hudLvTxt("",font,15);
    hudLvTxt.setStyle(sf::Text::Bold); hudLvTxt.setFillColor(sf::Color(148,205,255));

    sf::Text hudSpdTxt("",font,9);
    hudSpdTxt.setFillColor(sf::Color(255,215,48,182));

    sf::Text hudLivesTxt("",font,10);
    hudLivesTxt.setFillColor(sf::Color(255,188,70));

    sf::Text bNameTxt("",font,11);
    bNameTxt.setFillColor(sf::Color(255,85,85));

    sf::Text pTitleTxt("PAUSED",font,48);
    pTitleTxt.setStyle(sf::Text::Bold);
    sf::Text pOpt[3];
    const char *pLbl[3]={"[ RESUME ]","[ RESTART ]","[ MAIN MENU ]"};
    for(int i=0;i<3;i++) pOpt[i]=sf::Text(pLbl[i],font,21);

    sf::Text bwTitleTxt("!  BOSS  INCOMING  !",font,52);
    bwTitleTxt.setStyle(sf::Text::Bold); bwTitleTxt.setOutlineThickness(4);
    sf::Text bwSubTxt("",font,20);
    sf::Text bwCntTxt("",font,60);
    bwCntTxt.setStyle(sf::Text::Bold);

    sf::Text ltLvTxt("",font,72);
    ltLvTxt.setStyle(sf::Text::Bold); ltLvTxt.setOutlineThickness(5);
    sf::Text ltSubTxt("",font,21);
    sf::Text ltWarnTxt("",font,14);

    sf::Text goTitleTxt("GAME  OVER",font,56);
    goTitleTxt.setStyle(sf::Text::Bold); goTitleTxt.setOutlineThickness(3);
    sf::Text goSLbl("FINAL SCORE",font,11),goSVal("",font,34);
    goSLbl.setFillColor(sf::Color(130,165,215));
    goSVal.setStyle(sf::Text::Bold); goSVal.setFillColor(sf::Color::White);
    sf::Text goHLbl("HIGH SCORE",font,11),goHVal("",font,22);
    goHLbl.setFillColor(sf::Color(130,165,215)); goHVal.setFillColor(sf::Color(255,215,50));
    sf::Text goLvLbl("REACHED",font,11),goLvVal("",font,20);
    goLvLbl.setFillColor(sf::Color(130,165,215)); goLvVal.setFillColor(sf::Color(110,195,255));
    sf::Text goNHsTxt(" * NEW HIGH SCORE * ",font,13);
    goNHsTxt.setFillColor(sf::Color(255,232,52));
    sf::Text goOpt[2];
    const char *goLbl[2]={"[ PLAY AGAIN ]","[ EXIT ]"};
    for(int i=0;i<2;i++) goOpt[i]=sf::Text(goLbl[i],font,22);

    sf::Text vcTitleTxt("MISSION  COMPLETE !",font,46);
    vcTitleTxt.setStyle(sf::Text::Bold); vcTitleTxt.setOutlineThickness(3);
    sf::Text vcSubTxt("YOU SAVED THE GALAXY",font,16);
    sf::Text vcSLbl("FINAL SCORE",font,11),vcSVal("",font,36);
    vcSLbl.setFillColor(sf::Color(120,198,120)); vcSVal.setStyle(sf::Text::Bold);
    sf::Text vcHLbl("HIGH SCORE",font,11),vcHVal("",font,22);
    vcHLbl.setFillColor(sf::Color(120,198,120));
    sf::Text vcOpt[2];
    for(int i=0;i<2;i++) vcOpt[i]=sf::Text(goLbl[i],font,22);

    // ══════════════════════════════════════════════════════════
    //  MAIN LOOP
    // ══════════════════════════════════════════════════════════
    while(window.isOpen())
    {
        float dt=frameClock.restart().asSeconds();
        float gT=globalClock.getElapsedTime().asSeconds();
        if(dt>0.05f) dt=0.05f;

        // Events
        sf::Event ev;
        while(window.pollEvent(ev)){
            if(ev.type==sf::Event::Closed) window.close();
            if(ev.type!=sf::Event::KeyPressed) continue;
            auto key=ev.key.code;

            if(gs==MENU&&!showHow){
                if(key==sf::Keyboard::Up  ||key==sf::Keyboard::W) menuIdx=(menuIdx+2)%3;
                if(key==sf::Keyboard::Down||key==sf::Keyboard::S) menuIdx=(menuIdx+1)%3;
                if(key==sf::Keyboard::Enter||key==sf::Keyboard::Space){
                    if(menuIdx==0){
                        doReset(player,score,lv,hp,maxHp,lives,fireRate,bulletPower,bulletSpeed,
                                spawnRate,spawnTimer,kills,shieldT,bossPending,bossWarnT,pickupFlashT,
                                bullets,enemies,enemyBullets,powerups,explosions,particles,notifs,boss,bossFight);
                        gs=PLAYING;
                    } else if(menuIdx==1) showHow=true;
                    else window.close();
                }
            }
            else if(gs==MENU&&showHow){
                if(key==sf::Keyboard::Enter||key==sf::Keyboard::Escape) showHow=false;
            }
            else if(gs==PLAYING){
                if(key==sf::Keyboard::Escape){gs=PAUSED;pauseIdx=0;}
            }
            else if(gs==PAUSED){
                if(key==sf::Keyboard::Up  ||key==sf::Keyboard::W) pauseIdx=(pauseIdx+2)%3;
                if(key==sf::Keyboard::Down||key==sf::Keyboard::S) pauseIdx=(pauseIdx+1)%3;
                if(key==sf::Keyboard::Escape) gs=PLAYING;
                if(key==sf::Keyboard::Enter){
                    if(pauseIdx==0) gs=PLAYING;
                    else if(pauseIdx==1){
                        doReset(player,score,lv,hp,maxHp,lives,fireRate,bulletPower,bulletSpeed,
                                spawnRate,spawnTimer,kills,shieldT,bossPending,bossWarnT,pickupFlashT,
                                bullets,enemies,enemyBullets,powerups,explosions,particles,notifs,boss,bossFight);
                        gs=PLAYING;
                    } else {
                        doReset(player,score,lv,hp,maxHp,lives,fireRate,bulletPower,bulletSpeed,
                                spawnRate,spawnTimer,kills,shieldT,bossPending,bossWarnT,pickupFlashT,
                                bullets,enemies,enemyBullets,powerups,explosions,particles,notifs,boss,bossFight);
                        gs=MENU;
                    }
                }
            }
            else if(gs==GAME_OVER||gs==GAME_COMPLETED){
                if(key==sf::Keyboard::Up  ||key==sf::Keyboard::W) goIdx=0;
                if(key==sf::Keyboard::Down||key==sf::Keyboard::S) goIdx=1;
                if(key==sf::Keyboard::Enter){
                    doReset(player,score,lv,hp,maxHp,lives,fireRate,bulletPower,bulletSpeed,
                            spawnRate,spawnTimer,kills,shieldT,bossPending,bossWarnT,pickupFlashT,
                            bullets,enemies,enemyBullets,powerups,explosions,particles,notifs,boss,bossFight);
                    gs=(goIdx==0)?PLAYING:MENU;
                    if(gs==MENU) goIdx=0;
                }
            }
        }

        // Auto-fire
        if(gs==PLAYING&&sf::Keyboard::isKeyPressed(sf::Keyboard::Space)){
            if(shootClock.getElapsedTime().asMilliseconds()>(int)fireRate){
                auto pos=player.getPosition();
                sf::Color bc=bulletTint(bulletPower);
                for(int i=0;i<bulletPower;i++){
                    float off=(i-bulletPower/2.0f)*15.0f;
                    Bullet b(pos.x+25+off, pos.y, bulletSpeed);
                    b.setColor(bc);
                    bullets.push_back(b);
                }
                shootClock.restart();
            }
        }

        // Stars + nebula scroll
        bool doScroll=(gs==PLAYING||gs==PAUSED||gs==BOSS_WARNING||
                       gs==LEVEL_TRANSITION||gs==PLAYER_DEAD);
        if(doScroll){
            for(auto &s:stars){
                s.s.move(0,s.spd*dt);
                if(s.s.getPosition().y>H+4) s.s.setPosition((float)(rand()%W),-4.f);
            }
            for(auto &n:nebulas){
                n.shape.move(n.dx*dt,n.dy*dt);
                auto np=n.shape.getPosition(); float r=n.shape.getRadius();
                if(np.y>H+r) n.shape.setPosition((float)(rand()%W),-r);
                if(np.x<-r)  n.shape.setPosition((float)W+r,np.y);
                if(np.x>W+r) n.shape.setPosition(-r,np.y);
            }
        }

        // Meteor update
        meteorTimer+=dt;
        if(meteorTimer>1.4f){meteorTimer=0;spawnMeteor();}
        for(int i=(int)meteors.size()-1;i>=0;i--){
            meteors[i].life-=dt;
            meteors[i].body.move(meteors[i].dx*dt,meteors[i].dy*dt);
            float a=meteors[i].life/meteors[i].maxLife;
            meteors[i].body.setFillColor(sf::Color(200,225,255,(sf::Uint8)(a*188)));
            if(meteors[i].life<=0) meteors.erase(meteors.begin()+i);
        }

        if(pickupFlashT>0) pickupFlashT-=dt;

        // ── GAMEPLAY ──────────────────────────────────────────────
        if(gs==PLAYING){
            player.update(dt);
            if(shieldT>0) shieldT-=dt;

            spawnTimer+=dt;
            if(spawnTimer>spawnRate&&!bossFight&&!bossPending){
                spawnTimer=0;
                enemies.push_back(Enemy((float)(rand()%755),(EnemyType)(rand()%3)));
            }

            for(auto &b:bullets)     b.update(dt);
            for(auto &e:enemies)     e.update(dt);
            for(auto &eb:enemyBullets) eb.update(dt);
            for(auto &p:powerups)    p.update(dt);
            for(auto &ex:explosions) ex.update(dt);
            if(bossFight&&boss)      boss->update(dt);

            for(int i=(int)particles.size()-1;i>=0;i--){
                auto &p=particles[i]; p.life-=dt;
                p.shape.move(p.velocity*dt);
                float r=std::max(0.f,p.life/p.maxLife);
                auto c=p.shape.getFillColor();
                p.shape.setFillColor(sf::Color(c.r,c.g,c.b,(sf::Uint8)(r*230)));
                if(p.life<=0) particles.erase(particles.begin()+i);
            }
            for(int i=(int)notifs.size()-1;i>=0;i--){
                notifs[i].life-=dt; notifs[i].y-=40.f*dt;
                if(notifs[i].life<=0) notifs.erase(notifs.begin()+i);
            }
            for(int i=(int)explosions.size()-1;i>=0;i--)
                if(explosions[i].finished()) explosions.erase(explosions.begin()+i);

            // Bullets vs enemies/boss
            for(int i=(int)bullets.size()-1;i>=0;i--){
                if(bullets[i].getBounds().top<-30){bullets.erase(bullets.begin()+i);continue;}
                bool hit=false;
                for(int j=(int)enemies.size()-1;j>=0;j--){
                    if(bullets[i].getBounds().intersects(enemies[j].getBounds())){
                        auto ep=enemies[j].getPosition();
                        explosions.push_back(Explosion(ep.x+16,ep.y+16));
                        burst(particles,ep.x+16,ep.y+16,sf::Color(255,155,25),8,115,0.35f);
                        int pts=(enemies[j].type==FAST)?15:(enemies[j].type==SHOOTER)?20:10;
                        score+=pts;
                        if(rand()%10<4)
                            powerups.push_back(Powerup(ep.x,ep.y,(PowerupType)(rand()%4)));
                        enemies.erase(enemies.begin()+j);
                        kills++; hit=true; break;
                    }
                }
                if(hit){bullets.erase(bullets.begin()+i);continue;}
                if(bossFight&&boss&&bullets[i].getBounds().intersects(boss->getBounds())){
                    boss->damage(); score+=8; shakeT=0.05f;
                    burst(particles,boss->getPosition().x+45,boss->getPosition().y+25,
                          sf::Color(255,75,18),5,85,0.2f);
                    if(boss->dead()){
                        auto bp=boss->getPosition();
                        for(int k=0;k<8;k++)
                            explosions.push_back(Explosion(bp.x+rand()%115,bp.y+rand()%80));
                        burst(particles,bp.x+55,bp.y+40,sf::Color(255,200,50),32,185,0.8f);
                        bool wasUlt=boss->getIsUltimate(), wasFin=boss->getIsFinal();
                        score+=(wasUlt?5000:wasFin?2200:600)*lv;
                        if(score>highScore){highScore=score;saveHS(highScore);}
                        delete boss; boss=nullptr; bossFight=false;
                        if(wasUlt){vcFireT=0;gs=GAME_COMPLETED;}
                        else{
                            lv++;kills=0;bossPending=false;
                            spawnRate=std::max(0.30f,1.5f-lv*0.055f);
                            transT=3.2f; gs=LEVEL_TRANSITION;
                        }
                    }
                    bullets.erase(bullets.begin()+i); continue;
                }
            }

            // Kill threshold
            if(!bossFight&&!bossPending&&kills>=waveKills(lv)){
                bossPending=true;
                enemies.clear(); enemyBullets.clear();
                if(isBossLevel(lv)){bossWarnT=2.5f;gs=BOSS_WARNING;}
                else{lv++;kills=0;bossPending=false;spawnRate=std::max(0.30f,1.5f-lv*0.055f);transT=2.8f;gs=LEVEL_TRANSITION;}
            }

            // Enemy vs player
            for(int i=(int)enemies.size()-1;i>=0;i--){
                if(enemies[i].getPosition().y>H+20){enemies.erase(enemies.begin()+i);continue;}
                if(!player.isInvincible()&&shieldT<=0&&
                   player.getBounds().intersects(enemies[i].getBounds())){
                    auto ep=enemies[i].getPosition();
                    explosions.push_back(Explosion(ep.x+16,ep.y+16));
                    enemies.erase(enemies.begin()+i);
                    hp--; player.startInvincibility(); shakeT=0.4f;
                    burst(particles,player.getPosition().x+20,player.getPosition().y+20,sf::Color(255,50,50),14,115,0.4f);
                    if(hp<=0){lives--;
                        if(lives<=0){if(score>highScore){highScore=score;saveHS(highScore);}gs=GAME_OVER;}
                        else{hp=maxHp;deathClock.restart();gs=PLAYER_DEAD;}}
                }
            }

            // Enemy bullet vs player
            for(int i=(int)enemyBullets.size()-1;i>=0;i--){
                if(enemyBullets[i].getBounds().top>H+20){enemyBullets.erase(enemyBullets.begin()+i);continue;}
                if(!player.isInvincible()&&shieldT<=0&&
                   player.getBounds().intersects(enemyBullets[i].getBounds())){
                    enemyBullets.erase(enemyBullets.begin()+i);
                    hp--; player.startInvincibility(); shakeT=0.22f;
                    burst(particles,player.getPosition().x+20,player.getPosition().y+20,sf::Color(215,32,32),9,105,0.32f);
                    if(hp<=0){lives--;
                        if(lives<=0){if(score>highScore){highScore=score;saveHS(highScore);}gs=GAME_OVER;}
                        else{hp=maxHp;deathClock.restart();gs=PLAYER_DEAD;}}
                    continue;
                }
            }

            // Player vs powerup
            for(int i=(int)powerups.size()-1;i>=0;i--){
                if(powerups[i].getBounds().top>H+20){powerups.erase(powerups.begin()+i);continue;}
                if(player.getBounds().intersects(powerups[i].getBounds())){
                    PowerupType pt=powerups[i].getType();
                    sf::Vector2f pp=powerups[i].getPosition();
                    sf::Color    pc=powerups[i].getCoreColor();
                    Notification n; n.x=pp.x; n.y=pp.y-8; n.life=n.maxLife=1.4f; n.color=pc;
                    if(pt==HEALTH_UP){
                        if(hp<maxHp){hp++;n.text="+1 HP";}
                        else{score+=80;n.text="+80 PTS";}
                    } else if(pt==FIRE_RATE_UP){
                        fireRate   =std::max(50.f,fireRate-28.f);
                        bulletSpeed=std::min(980.f,bulletSpeed+60.f);
                        n.text="+FIRE RATE  +SPEED";
                    } else if(pt==MULTI_SHOT_UP){
                        bulletPower=std::min(5,bulletPower+1);
                        bulletSpeed=std::min(980.f,bulletSpeed+40.f);
                        n.text="+SPREAD  +SPEED";
                    } else {
                        shieldT=std::min(6.f,shieldT+3.f);
                        n.text="+SHIELD  3s";
                    }
                    pickupFlashT=0.18f;
                    burst(particles,pp.x,pp.y,pc,18,120,0.5f);
                    notifs.push_back(n);
                    powerups.erase(powerups.begin()+i);
                    continue;
                }
            }

            // Enemy shooting
            float sInt=std::max(0.45f,1.5f-lv*0.1f);
            if(eShootClock.getElapsedTime().asSeconds()>sInt){
                for(auto &e:enemies)
                    if(e.type==SHOOTER){auto ep=e.getPosition();enemyBullets.push_back(EnemyBullet(ep.x+10,ep.y+42));}
                eShootClock.restart();
            }

            // Boss fan shot
            float bInt=std::max(0.40f,1.1f-lv*0.022f);
            if(bossFight&&boss&&bShootClock.getElapsedTime().asSeconds()>bInt){
                auto bp=boss->getPosition(); float bw=boss->getBounds().width;
                int shots=std::min(2+lv/3,7);
                for(int k=0;k<shots;k++){
                    float xo=(shots>1)?k*bw/(shots-1):bw*0.5f;
                    enemyBullets.push_back(EnemyBullet(bp.x+xo,bp.y+boss->getBounds().height-4));
                }
                bShootClock.restart();
            }

            // Thruster
            if(thrustClock.getElapsedTime().asMilliseconds()>22){
                auto pp=player.getPosition();
                Particle p; p.shape.setRadius(1.5f+rand()%3);
                int tc=rand()%3;
                if(tc==0) p.shape.setFillColor(sf::Color(255,72,14,200));
                else if(tc==1) p.shape.setFillColor(sf::Color(255,158,18,190));
                else p.shape.setFillColor(sf::Color(255,228,115,165));
                p.shape.setPosition(pp.x+18+(rand()%12-6),pp.y+49);
                p.velocity={(float)(rand()%40-20),(float)(rand()%88+38)};
                p.life=p.maxLife=0.18f;
                particles.push_back(p);
                thrustClock.restart();
            }
        }

        if(gs==BOSS_WARNING){
            bossWarnT-=dt;
            if(bossWarnT<=0.f){
                bool isU=isUltimateLv(lv),isF=isBossLevel(lv);
                boss=new Boss(bossTex(lv),bossHP(lv),bossSpd(lv),isF,isU);
                bossFight=true; bossPending=false;
                gs=PLAYING; bShootClock.restart();
            }
        }

        if(gs==PLAYER_DEAD&&deathClock.getElapsedTime().asSeconds()>1.8f){
            player=Player(); player.startInvincibility(); gs=PLAYING;
        }

        if(gs==LEVEL_TRANSITION){
            transT-=dt;
            if(transT<=0){player=Player();player.startInvincibility();hp=maxHp;gs=PLAYING;}
        }

        if(gs==GAME_COMPLETED){
            vcFireT-=dt;
            if(vcFireT<=0){
                vcFireT=0.55f;
                float fx=(float)(80+rand()%640),fy=(float)(100+rand()%400);
                sf::Color fc[]={sf::Color(255,200,40),sf::Color(40,210,255),
                                sf::Color(255,80,220),sf::Color(80,255,120)};
                burst(particles,fx,fy,fc[rand()%4],20,160,0.9f);
            }
            // keep particles alive
            for(int i=(int)particles.size()-1;i>=0;i--){
                auto &p=particles[i]; p.life-=dt;
                p.shape.move(p.velocity*dt);
                float r=std::max(0.f,p.life/p.maxLife);
                auto c=p.shape.getFillColor();
                p.shape.setFillColor(sf::Color(c.r,c.g,c.b,(sf::Uint8)(r*230)));
                if(p.life<=0) particles.erase(particles.begin()+i);
            }
        }

        sf::View view=window.getDefaultView();
        if(shakeT>0){shakeT-=dt;view.move((float)(rand()%14-7),(float)(rand()%14-7));}
        window.setView(view);

        // ══════════════════════════════════════════════════════════
        //  RENDER
        // ══════════════════════════════════════════════════════════
        window.clear(sf::Color(1,1,12));
        window.draw(bg);
        for(auto &n:nebulas) window.draw(n.shape);
        for(auto &s:stars)   window.draw(s.s);
        for(auto &m:meteors) window.draw(m.body);

        // ── MENU ─────────────────────────────────────────────────
        if(gs==MENU){
            if(showHow){
                window.draw(howPanel); window.draw(howTxt);
            } else {
                float pulse=(sinf(gT*2.1f)+1.f)*0.5f;

                sf::RectangleShape mBg({800,500});
                mBg.setFillColor(sf::Color(0,0,0,(sf::Uint8)(65+18*pulse)));
                mBg.setPosition(0,50); window.draw(mBg);

                // Title glow
                sf::Text titleGlow("SPACE SHOOTER",font,68);
                titleGlow.setStyle(sf::Text::Bold);
                titleGlow.setFillColor(sf::Color(0,(sf::Uint8)(78+82*pulse),255,(sf::Uint8)(52+42*pulse)));
                titleGlow.setOutlineThickness(14);
                titleGlow.setOutlineColor(sf::Color(0,(sf::Uint8)(48+58*pulse),255,(sf::Uint8)(28+22*pulse)));
                centreX(titleGlow,84); window.draw(titleGlow);

                titleTxt.setFillColor(sf::Color((sf::Uint8)(42+152*pulse),(sf::Uint8)(162+88*pulse),255));
                titleTxt.setOutlineColor(sf::Color(0,28,78,185));
                centreX(titleTxt,88); window.draw(titleTxt);

                tagTxt.setFillColor(sf::Color(135,175,255,(sf::Uint8)(112+78*pulse)));
                centreX(tagTxt,174); window.draw(tagTxt);

                menuHsTxt.setString("HIGH SCORE   " + fmt7(highScore));
                centreX(menuHsTxt,210); window.draw(menuHsTxt);

                // Powerup legend
                sf::RectangleShape legBg({520,30});
                legBg.setFillColor(sf::Color(5,8,35,172));
                legBg.setOutlineColor(sf::Color(45,68,152,72)); legBg.setOutlineThickness(1);
                legBg.setPosition(140,250); window.draw(legBg);
                struct LegItem{const char*t;sf::Color c;float x;};
                LegItem legs[]={
                    {"+HP",sf::Color(255,75,110),152.f},
                    {"+Rate/Speed",sf::Color(255,215,32),235.f},
                    {"+Shot/Speed",sf::Color(32,215,255),372.f},
                    {"+Shield",sf::Color(188,48,255),508.f}
                };
                // Draw small icons + text
                for(auto &L:legs){
                    sf::CircleShape ico(5,6);
                    ico.setFillColor(sf::Color(L.c.r,L.c.g,L.c.b,145));
                    ico.setOrigin(5,5); ico.setPosition(L.x,264);
                    window.draw(ico);
                    sf::Text lt(L.t,font,11); lt.setFillColor(L.c);
                    lt.setPosition(L.x+10,257); window.draw(lt);
                }

                float oY[3]={292,344,393};
                for(int i=0;i<3;i++){
                    bool sel=(menuIdx==i);
                    mOpt[i].setCharacterSize(sel?30:22);
                    mOpt[i].setFillColor(sel?
                        sf::Color((sf::Uint8)(52+88*pulse),198,255):
                        sf::Color(135,152,192));
                    centreX(mOpt[i],oY[i]);
                    if(sel){
                        sf::FloatRect r=mOpt[i].getLocalBounds();
                        sf::RectangleShape sb({r.width+30,40});
                        sb.setFillColor(sf::Color(20,68,195,42));
                        sb.setOutlineColor(sf::Color(62,135,255,82));
                        sb.setOutlineThickness(1);
                        sb.setPosition(mOpt[i].getPosition().x-15,mOpt[i].getPosition().y-5);
                        window.draw(sb);
                    }
                    window.draw(mOpt[i]);
                }
                window.draw(hintTxt); window.draw(verTxt);
            }
        }

        // ── GAME OBJECTS ──────────────────────────────────────────
        bool showGame=(gs==PLAYING||gs==PLAYER_DEAD||
                       gs==LEVEL_TRANSITION||gs==PAUSED||gs==BOSS_WARNING);
        if(showGame){
            if(gs!=PLAYER_DEAD) player.draw(window);
            if(shieldT>0){
                auto pp=player.getPosition();
                shRing.setPosition(pp.x+20,pp.y+22);
                float sa=145.f+70.f*sinf(gT*11.f);
                shRing.setOutlineColor(sf::Color(195,72,255,(sf::Uint8)sa));
                window.draw(shRing);
            }
            for(auto &b:bullets)   b.draw(window);
            for(auto &e:enemies)   e.draw(window);
            for(auto &eb:enemyBullets) eb.draw(window);
            for(auto &p:powerups)  p.draw(window);
            for(auto &ex:explosions) ex.draw(window);
            for(auto &p:particles) window.draw(p.shape);
            if(bossFight&&boss)    boss->draw(window);

            // Powerup world labels
            for(auto &p:powerups){
                sf::Text lbl(p.getLabel(),font,11);
                auto pc=p.getCoreColor();
                lbl.setFillColor(sf::Color(pc.r,pc.g,pc.b,192));
                sf::Vector2f pp2=p.getPosition();
                sf::FloatRect lr=lbl.getLocalBounds();
                lbl.setPosition(pp2.x-lr.width*0.5f-lr.left-2,pp2.y-26);
                window.draw(lbl);
            }

            // Floating notifications
            for(auto &n:notifs){
                float ratio=n.life/n.maxLife;
                sf::Text nt(n.text,font,15);
                nt.setStyle(sf::Text::Bold);
                nt.setFillColor(sf::Color(n.color.r,n.color.g,n.color.b,(sf::Uint8)(ratio*235)));
                sf::FloatRect r=nt.getLocalBounds();
                nt.setPosition(n.x-r.width*0.5f-r.left,n.y);
                window.draw(nt);
            }

            // Pickup flash
            if(pickupFlashT>0){
                float a=pickupFlashT/0.18f;
                flashOv.setFillColor(sf::Color(255,255,255,(sf::Uint8)(a*42)));
                window.draw(flashOv);
            }

            // Low-HP vignette
            if(hp==1){
                float va=(float)(115+82*sinf(gT*7.f));
                sf::Color vc(255,0,0,(sf::Uint8)va);
                auto drawCorner=[&](float cx,float cy,float sx,float sy){
                    sf::VertexArray q(sf::Quads,4);
                    q[0]={{cx,cy},vc};
                    q[1]={{cx+sx*185,cy},sf::Color(255,0,0,0)};
                    q[2]={{cx+sx*185,cy+sy*155},sf::Color(255,0,0,0)};
                    q[3]={{cx,cy+sy*155},vc};
                    window.draw(q);
                };
                drawCorner(0,0,1,1); drawCorner(800,0,-1,1);
                drawCorner(0,600,1,-1); drawCorner(800,600,-1,-1);
            }

            // ── HUD ───────────────────────────────────────────────
            window.draw(hudBar); window.draw(hudGrad);

            hudSVal.setString(fmt7(score));
            window.draw(hudSLbl); window.draw(hudSVal);
            hudHSVal.setString(fmt7(highScore));
            window.draw(hudHSLbl); window.draw(hudHSVal);

            // HP hearts
            window.draw(hudHpLbl);
            for(int i=0;i<maxHp;i++){
                hpHeart.setRotation(45); hpHeart.setPosition(205.f+i*22.f,30.f);
                bool active=(i<hp);
                if(active){
                    float hpulse=(sinf(gT*4.f)+1.f)*0.5f;
                    hpHeart.setFillColor(sf::Color((sf::Uint8)(212+43*hpulse),32,32));
                    hpHeart.setOutlineColor(sf::Color(255,78,78,118));
                } else {
                    hpHeart.setFillColor(sf::Color(52,10,10,138));
                    hpHeart.setOutlineColor(sf::Color(78,18,18,75));
                }
                hpHeart.setOutlineThickness(1.5f);
                window.draw(hpHeart);
            }

            // Wave bar
            if(!bossFight&&!bossPending){
                int thresh=waveKills(lv); float pct=std::min(1.f,(float)kills/thresh);
                wavFill.setSize({185.f*pct,7});
                sf::Uint8 r2=(sf::Uint8)(42+178*pct),g2=(sf::Uint8)(118+102*pct);
                wavFill.setFillColor(sf::Color(r2,g2,(sf::Uint8)(255-r2/2)));
                window.draw(wavBg); window.draw(wavFill);
                char wb[30]; std::snprintf(wb,30,isBossLevel(lv)?"WARM-UP %d/%d":"WAVE  %d / %d",kills,thresh);
                hudWavLbl.setString(wb); window.draw(hudWavLbl);
            }

            // Level badge
            {
                bool bossLv=(isBossLevel(lv)&&bossFight);
                std::string ls=bossLv?("BOSS LV"+std::to_string(lv)):("LV "+std::to_string(lv));
                hudLvTxt.setString(ls);
                sf::FloatRect r=hudLvTxt.getLocalBounds();
                hudLvTxt.setPosition(356+(88-r.width)/2-r.left,18);
                if(bossLv){
                    float p=(sinf(gT*4.f)+1.f)*0.5f;
                    lvBadge.setFillColor(sf::Color((sf::Uint8)(72+82*p),8,8,225));
                    lvBadge.setOutlineColor(sf::Color(255,(sf::Uint8)(32*p),(sf::Uint8)(32*p),108));
                } else {
                    lvBadge.setFillColor(sf::Color(16,52,175,225));
                    lvBadge.setOutlineColor(sf::Color(65,125,255,108));
                }
                window.draw(lvBadge); window.draw(hudLvTxt);
            }

            // Shield bar
            {
                float spct=std::min(1.f,shieldT/3.f); shFill.setSize({74.f*spct,6});
                window.draw(shBg); if(shieldT>0) window.draw(shFill); window.draw(hudShLbl);
            }

            // Weapon orbs + right section
            {
                sf::RectangleShape rtBg({160,46});
                rtBg.setFillColor(sf::Color(28,20,4,218));
                rtBg.setOutlineColor(sf::Color(192,162,25,85)); rtBg.setOutlineThickness(1.5f);
                rtBg.setPosition(632,7); window.draw(rtBg);

                sf::Color oc=bulletTint(bulletPower);
                for(int i=0;i<5;i++){
                    wpnOrb.setPosition(646.f+i*17.f,20.f);
                    bool active=(i<bulletPower);
                    if(active){
                        float op=(sinf(gT*3.f+i*0.5f)+1.f)*0.5f;
                        wpnOrb.setFillColor(sf::Color(oc.r,oc.g,oc.b,(sf::Uint8)(162+72*op)));
                        wpnOrb.setOutlineColor(sf::Color(255,255,255,(sf::Uint8)(38+28*op)));
                    } else {
                        wpnOrb.setFillColor(sf::Color(38,30,6,102));
                        wpnOrb.setOutlineColor(sf::Color(75,62,12,52));
                    }
                    wpnOrb.setOutlineThickness(1.2f); window.draw(wpnOrb);
                }
                char spd[16]; std::snprintf(spd,16,"SPD %d",(int)bulletSpeed);
                hudSpdTxt.setString(spd); hudSpdTxt.setPosition(640,34); window.draw(hudSpdTxt);
                char livesBuf[16]; std::snprintf(livesBuf,16,"LIVES  %d",lives);
                hudLivesTxt.setString(livesBuf); hudLivesTxt.setPosition(724,20); window.draw(hudLivesTxt);
            }

            // Boss HP bar
            if(bossFight&&boss){
                float pct=boss->getHealthPercent();
                bHpFill.setSize({576.f*pct,17});
                bool isU=boss->getIsUltimate(),isF=boss->getIsFinal();
                if(isU){
                    float p=(sinf(gT*3.f)+1.f)*0.5f;
                    bHpFill.setFillColor(pct>0.5f?sf::Color((sf::Uint8)(132+82*p),0,255):sf::Color(255,0,(sf::Uint8)(72*p)));
                } else if(isF){
                    if(pct<0.25f){float p=(sinf(gT*8.f)+1.f)*0.5f;bHpFill.setFillColor(sf::Color(255,(sf::Uint8)(18*p),0));}
                    else bHpFill.setFillColor(pct>0.5f?sf::Color(212,52,32):sf::Color(255,24,24));
                } else {
                    bHpFill.setFillColor(pct>0.5f?sf::Color(188,45,28):sf::Color(235,152,14));
                }
                window.draw(bHpBg); window.draw(bHpFill);
                std::string bn=boss->getName(lv);
                bNameTxt.setString(bn);
                sf::FloatRect r=bNameTxt.getLocalBounds();
                bNameTxt.setPosition(400-r.width*0.5f-r.left,65);
                bNameTxt.setFillColor(isU?sf::Color(212,68,255):sf::Color(255,82,82));
                window.draw(bNameTxt);
            }
        }

        // ── BOSS WARNING ──────────────────────────────────────────
        if(gs==BOSS_WARNING){
            float pulse=(sinf(gT*9.f)+1.f)*0.5f;
            float prog=1.f-(bossWarnT/2.5f);
            sf::RectangleShape wOv({800,600});
            wOv.setFillColor(sf::Color(58,0,0,(sf::Uint8)(142*prog))); window.draw(wOv);

            bool isU=isUltimateLv(lv);
            sf::Color wCol=isU?sf::Color((sf::Uint8)(168+82*pulse),0,255):sf::Color(255,(sf::Uint8)(22*pulse),22);
            bwTitleTxt.setFillColor(wCol);
            bwTitleTxt.setOutlineColor(sf::Color(45,0,0,145));
            centreX(bwTitleTxt,192); window.draw(bwTitleTxt);

            std::string bossTitle=isU?"THE ULTIMATE DESTROYER":
                                  (lv==15)?"GALACTIC OVERLORD":(lv==10)?"SUPREME COMMANDER":"GRAND WARLORD";
            bwSubTxt.setString(bossTitle);
            bwSubTxt.setFillColor(sf::Color(255,195,195,(sf::Uint8)(165+65*pulse)));
            centreX(bwSubTxt,272); window.draw(bwSubTxt);

            bwCntTxt.setString(std::to_string((int)(bossWarnT)+1));
            bwCntTxt.setFillColor(sf::Color(255,255,255,(sf::Uint8)(178+62*pulse)));
            centreX(bwCntTxt,308); window.draw(bwCntTxt);
        }

        // ── PAUSE ─────────────────────────────────────────────────
        if(gs==PAUSED){
            window.draw(darkOv); window.draw(pausePanel);
            float pulse=(sinf(gT*3.f)+1.f)*0.5f;
            pTitleTxt.setFillColor(sf::Color((sf::Uint8)(42+55*pulse),(sf::Uint8)(142+68*pulse),255));
            centreX(pTitleTxt,182); window.draw(pTitleTxt);
            sf::RectangleShape sep({200,1});
            sep.setFillColor(sf::Color(58,122,255,75)); sep.setPosition(300,258); window.draw(sep);
            float pY[3]={272,314,356};
            for(int i=0;i<3;i++){
                bool sel=(pauseIdx==i);
                pOpt[i].setCharacterSize(sel?24:19);
                pOpt[i].setFillColor(sel?sf::Color(68,192,255):sf::Color(135,155,198));
                centreX(pOpt[i],pY[i]);
                if(sel){
                    sf::FloatRect r=pOpt[i].getLocalBounds();
                    sf::RectangleShape sb({r.width+26,32});
                    sb.setFillColor(sf::Color(20,68,175,42));
                    sb.setOutlineColor(sf::Color(65,135,255,75)); sb.setOutlineThickness(1);
                    sb.setPosition(pOpt[i].getPosition().x-13,pOpt[i].getPosition().y-4);
                    window.draw(sb);
                }
                window.draw(pOpt[i]);
            }
        }

        // ── LEVEL TRANSITION ──────────────────────────────────────
        if(gs==LEVEL_TRANSITION){
            float dur=(isBossLevel(lv-1)?3.2f:2.8f);
            float alpha=(transT>dur-1.f)?(dur-transT)/1.f:std::min(1.f,transT/1.8f);
            alpha=std::min(1.f,std::max(0.f,alpha));
            sf::RectangleShape ltOv({800,600});
            ltOv.setFillColor(sf::Color(0,0,0,(sf::Uint8)(155*alpha))); window.draw(ltOv);
            bool nIsU=isUltimateLv(lv),nIsF=isBossLevel(lv);
            sf::Color lvC=nIsU?sf::Color(192,68,255,(sf::Uint8)(255*alpha)):
                          nIsF?sf::Color(255,68,68,(sf::Uint8)(255*alpha)):
                               sf::Color(68,192,255,(sf::Uint8)(255*alpha));
            ltLvTxt.setString("LEVEL  "+std::to_string(lv));
            ltLvTxt.setFillColor(lvC);
            ltLvTxt.setOutlineColor(sf::Color(0,14,45,(sf::Uint8)(168*alpha)));
            centreX(ltLvTxt,180); window.draw(ltLvTxt);
            ltSubTxt.setString(lvDesc(lv));
            ltSubTxt.setFillColor(sf::Color(178,210,255,(sf::Uint8)(188*alpha)));
            centreX(ltSubTxt,282); window.draw(ltSubTxt);
            if(nIsF||nIsU){
                ltWarnTxt.setString(nIsU?"* ULTIMATE BOSS AHEAD *":"* FINAL BOSS AHEAD *");
                ltWarnTxt.setFillColor(sf::Color(255,90,90,(sf::Uint8)(178*alpha)));
                centreX(ltWarnTxt,328); window.draw(ltWarnTxt);
            }
        }

        // ── GAME OVER ─────────────────────────────────────────────
        if(gs==GAME_OVER){
            window.draw(darkOv); window.draw(goPanel);
            float pulse=(sinf(gT*2.5f)+1.f)*0.5f;
            goTitleTxt.setFillColor(sf::Color((sf::Uint8)(188+68*pulse),22,22));
            goTitleTxt.setOutlineColor(sf::Color(75,0,0,155));
            centreX(goTitleTxt,132); window.draw(goTitleTxt);
            sf::RectangleShape gdiv({300,1}); gdiv.setFillColor(sf::Color(182,22,22,85));
            gdiv.setPosition(250,212); window.draw(gdiv);
            centreX(goSLbl,220); window.draw(goSLbl);
            goSVal.setString(fmt7(score)); centreX(goSVal,234); window.draw(goSVal);
            centreX(goHLbl,280); window.draw(goHLbl);
            goHVal.setString(fmt7(highScore)); centreX(goHVal,295); window.draw(goHVal);
            centreX(goLvLbl,334); window.draw(goLvLbl);
            goLvVal.setString("LEVEL  "+std::to_string(lv)); centreX(goLvVal,349); window.draw(goLvVal);
            float baseY=390;
            if(score>0&&score==highScore){
                goNHsTxt.setFillColor(sf::Color(255,232,52,(sf::Uint8)(162+80*pulse)));
                centreX(goNHsTxt,380); window.draw(goNHsTxt); baseY=406;
            }
            for(int i=0;i<2;i++){
                bool sel=(goIdx==i);
                goOpt[i].setCharacterSize(sel?25:20);
                goOpt[i].setFillColor(sel?sf::Color(68,192,255):sf::Color(135,155,198));
                centreX(goOpt[i],baseY+i*44);
                if(sel){
                    sf::FloatRect r=goOpt[i].getLocalBounds();
                    sf::RectangleShape sb({r.width+26,34});
                    sb.setFillColor(sf::Color(20,68,175,42));
                    sb.setOutlineColor(sf::Color(65,135,255,75)); sb.setOutlineThickness(1);
                    sb.setPosition(goOpt[i].getPosition().x-13,goOpt[i].getPosition().y-4);
                    window.draw(sb);
                }
                window.draw(goOpt[i]);
            }
        }

        // ── GAME COMPLETED ────────────────────────────────────────
        if(gs==GAME_COMPLETED){
            for(auto &p:particles) window.draw(p.shape);
            window.draw(darkOv); window.draw(vcPanel);
            float pulse=(sinf(gT*1.8f)+1.f)*0.5f;
            vcTitleTxt.setFillColor(sf::Color((sf::Uint8)(42+85*pulse),(sf::Uint8)(188+68*pulse),(sf::Uint8)(42+85*pulse)));
            vcTitleTxt.setOutlineColor(sf::Color(0,32,0,145));
            centreX(vcTitleTxt,115); window.draw(vcTitleTxt);
            vcSubTxt.setFillColor(sf::Color(142,255,152,(sf::Uint8)(152+88*pulse)));
            centreX(vcSubTxt,172); window.draw(vcSubTxt);
            for(int i=0;i<9;i++){
                float sx=182.f+i*56.f, sy=215.f+7.f*sinf(gT*2.2f+i*0.75f);
                sf::CircleShape st(3.5f+i%2*2.f,5);
                st.setFillColor(sf::Color(255,228,70,(sf::Uint8)(142+88*pulse)));
                st.setOrigin(st.getRadius(),st.getRadius()); st.setPosition(sx,sy);
                window.draw(st);
            }
            sf::RectangleShape vdiv({320,1}); vdiv.setFillColor(sf::Color(20,192,68,85));
            vdiv.setPosition(240,240); window.draw(vdiv);
            centreX(vcSLbl,248); window.draw(vcSLbl);
            vcSVal.setString(fmt7(score)); vcSVal.setFillColor(sf::Color(68,255,112));
            centreX(vcSVal,262); window.draw(vcSVal);
            centreX(vcHLbl,310); window.draw(vcHLbl);
            vcHVal.setString(fmt7(highScore));
            vcHVal.setFillColor(sf::Color((sf::Uint8)(122+85*pulse),(sf::Uint8)(215+40*pulse),(sf::Uint8)(122+85*pulse)));
            centreX(vcHVal,326); window.draw(vcHVal);
            if(score==highScore){
                sf::Text nh("* NEW HIGH SCORE *",font,13);
                nh.setFillColor(sf::Color(255,238,52,(sf::Uint8)(152+88*pulse)));
                centreX(nh,360); window.draw(nh);
            }
            for(int i=0;i<2;i++){
                bool sel=(goIdx==i);
                vcOpt[i].setCharacterSize(sel?25:20);
                vcOpt[i].setFillColor(sel?sf::Color(68,255,112):sf::Color(125,160,125));
                centreX(vcOpt[i],386+i*48);
                if(sel){
                    sf::FloatRect r=vcOpt[i].getLocalBounds();
                    sf::RectangleShape sb({r.width+26,34});
                    sb.setFillColor(sf::Color(4,72,22,42));
                    sb.setOutlineColor(sf::Color(28,192,65,75)); sb.setOutlineThickness(1);
                    sb.setPosition(vcOpt[i].getPosition().x-13,vcOpt[i].getPosition().y-4);
                    window.draw(sb);
                }
                window.draw(vcOpt[i]);
            }
        }

        window.draw(scanlines);
        window.display();
    }

    if(boss) delete boss;
    return 0;
}
