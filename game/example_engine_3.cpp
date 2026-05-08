#include "engine.hpp"
#include <allegro5/allegro_primitives.h>
#include <cstddef>
#include <iostream>
#include <vector>
#include <cmath>
#include <allegro5/keyboard.h>
#include <allegro5/keycodes.h>
#include <random>

using namespace std;

const int MAXHEIGHT = 300;
const int MINHEIGHT = 800;
const int SIZEMIN = 50;
const int SIZEMAX = 125;
const int NUM_OBSTACLES = 20;

const float CENTER_X = 640;

float ticksec = 0;

float rxm = 0;
float rym = 0;
float bxm = 0;
float bym = 0;

int redwins = 0;
int bluewins = 0;

void setup_rand() {
    srand(time(NULL));
}

int get_rand(int a, int b) {
    return a+(rand()%(b-a));
}

class RGBAColor {
public:
    int r;
    int g;
    int b;
    int a;
};

class IObject {
public:
    virtual void fps_update() = 0;
    virtual void draw_update() = 0;
    virtual ~IObject() = default;
};

vector<IObject *> objects = {};

class Particle : public IObject {
public:
    float x1;
    float y1;
    float momentumx;
    float momentumy;
    int mode = 0;
    RGBAColor plcolor;
    float timeoutfade;
    float fade;
    float partsize;
    float sizeinc;
    float xaccel;
    float yaccel;


    Particle(float x, float y, float mx, float my, int mod, RGBAColor pcolor, float fad, float siz,float inc,float timfad, float yacc, float xacc)
        : x1(x), y1(y), momentumx(mx), momentumy(my), mode(mod), plcolor(pcolor),fade(fad),partsize(siz),sizeinc(inc),timeoutfade(timfad),xaccel(xacc), yaccel(yacc) {};
    void fps_update() override {
        x1 += momentumx;
        y1 += momentumy;
        momentumx += xaccel;
        momentumy += yaccel;
        timeoutfade -= fade;
        partsize += sizeinc;
        if (timeoutfade < 0 || x1 < 0 || y1 < 0 || x1 > 1280 || y1 > 800 || partsize < 0){
            mode = -1;
        }
    }

    void draw_update() override {
        if (mode == 0){
        al_draw_filled_rectangle(
            x1+int(partsize), y1+int(partsize),
            x1-int(partsize), y1-int(partsize),
            al_map_rgba(plcolor.r, plcolor.g, plcolor.b, plcolor.a));
        }
        if (mode == 1){
        al_draw_circle(
            x1, y1, partsize,
            al_map_rgba(plcolor.r, plcolor.g, plcolor.b, plcolor.a),4+timeoutfade);
        }
}

};

std::vector<Particle> particles;

class Obstacle : public IObject {
public:
    int x1;
    int y1;
    int x2;
    int y2;
    RGBAColor plcolor;
    RGBAColor plcolor2;

    Obstacle(int x, int y, int xx, int yy, RGBAColor pcolor,RGBAColor pcolor2)
        : x1(x), y1(y), x2(xx), y2(yy), plcolor(pcolor),plcolor2(pcolor2) {};

    Obstacle mirrorHorizontal(float centerX) const {
        int nx1 = 2 * centerX - x2;
        int nx2 = 2 * centerX - x1;

        return Obstacle(nx1, y1, nx2, y2, plcolor, plcolor2);
    }

    void fps_update() override {}

    void draw_update() override {
        al_draw_filled_rectangle(
            x1, y1,
            x2, y2,
            al_map_rgba(plcolor2.r*(0.5+(ticksec/120)), plcolor2.g*(0.5+(ticksec/120)), plcolor2.b*(0.5+(ticksec/120)), plcolor2.a));
        al_draw_filled_rectangle(
            x1+3, y1+3,
            x2-3, y2-3,
            al_map_rgba(plcolor.r*(0.5+(ticksec/120)), plcolor.g*(0.5+(ticksec/120)), plcolor.b*(0.5+(ticksec/120)), plcolor.a));
    }

};

std::vector<Obstacle> obstacles;

class Projectile : public IObject {
public:
    int x;
    int y;
    float radius;
    float momentumx;
    float momentumy;
    float gravity;
    float distance;
    int id;
    int activemode = 0;
    int exptimer = 15;

    RGBAColor plcolor;

    Projectile(int x, int y, int rad, float momx, float momy, float grav, int plid, RGBAColor pcolor)
        : x(x), y(y), radius(rad),momentumx(momx),momentumy(momy), gravity(grav), id(plid), plcolor(pcolor) {};

    void fps_update() override {

    x += momentumx;
    y += momentumy;
    if (int(ticksec) % 6 == 0){
        Particle r(x, y, momentumx*0.25, momentumy*0.2, 1, {67, 67, 67, 0},0.02,0,0.5,0.5,0,0);
        particles.push_back(r);
    }
    distance += sqrt(momentumx*momentumx + momentumy*momentumy);

    if (activemode == 1){
        momentumy += gravity * 0.01;
        distance += sqrt(momentumx*momentumx + momentumy*momentumy);
        if (int(ticksec) % 4 == 0){
        int xv = get_rand(-10, 10);
        int yv = get_rand(-10, 10);
        Particle r(x, y, xv, yv, 0, {255, 155, 5, 0},0,15,-1.5,1,yv*-0.1,xv*-0.1);
        particles.push_back(r);
        }
    }
    if (activemode == 4){
        momentumx = momentumx * 0.97;
        momentumy = momentumy * 0.97;
        if (exptimer < 120){
            momentumx = 0;
            momentumy = 0;
        }
        radius += 0.75;
        distance = distance * 1.01;
    }
    if (activemode != 2 && activemode != 4){
    for (Obstacle& o : obstacles)
    {
        float px1 = x - radius;
        float py1 = y - radius;
        float px2 = x + radius;
        float py2 = y + radius;

        if (px1 < o.x2 &&
            px2 > o.x1 &&
            py1 < o.y2 &&
            py2 > o.y1)
        {
            float overlapX = min(px2, (float)o.x2) - max(px1, (float)o.x1);
            float overlapY = min(py2, (float)o.y2) - max(py1, (float)o.y1);

            if (overlapX > 0 && overlapY > 0){
                id = -1;
            }
        }
    }
    if (x < 0){
        id = -1;
    }
    if (x > CENTER_X*2){
        id = -1;
    }
    if (y > 800){
        id = -1;
    }
    }
}

    void draw_update() override {
        if (id == 0){
        al_draw_filled_circle(
            x, y, radius,
            al_map_rgba(plcolor.r, plcolor.g/(ticksec/20), plcolor.b/(ticksec/20), plcolor.a));
        }
        if (id == 1){
        al_draw_filled_circle(
            x, y, radius,
            al_map_rgba(plcolor.r/(ticksec/20), plcolor.g/(ticksec/20), plcolor.b, plcolor.a));
        }
    }
};

std::vector<Projectile> projectiles;

class Player : public IObject {
public:
    float hp;
    float currenthp;
    float x;
    float y;
    float plsize;
    RGBAColor plcolor;
    float momentumx;
    float momentumy;
    float maxspeed;
    float gravity;
    int id;
    bool jumpready;
    float jumppower;
    int lastshot;
    bool canshoot;
    bool isfalling = false;
    int shootmode = 1;
    bool pressmode = false;

    Player(float posx, float posy, float size_, RGBAColor pcolor,
           int maxhp, float maxsp, int idnum, float grav, float jump)
        : x(posx), y(posy), plsize(size_), plcolor(pcolor), hp(maxhp), currenthp(maxhp),
          maxspeed(maxsp), id(idnum), gravity(grav), jumppower(jump) {};

    void fps_update() override {
        ALLEGRO_KEYBOARD_STATE state;
        al_get_keyboard_state(&state);

        if (id == 0) {
            if (al_key_down(&state, ALLEGRO_KEY_D)) {
                momentumx += maxspeed * 0.01;
            }
            if (al_key_down(&state, ALLEGRO_KEY_A)) {
                momentumx -= maxspeed * 0.01;
            }
            if (al_key_down(&state, ALLEGRO_KEY_W)) {
                if (jumpready) {
                    momentumy = jumppower * -1;
                    jumpready = false;
                }
            }
            if (al_key_down(&state, ALLEGRO_KEY_S)) {
                momentumy += 1.5;
            }
            if (al_key_down(&state, ALLEGRO_KEY_F)) {
                if (canshoot){
                    Projectile r(x, y, 15,momentumx*2,momentumy*1.3, 50 ,id, {255, 255, 255, 0});
                    projectiles.push_back(r);
                    lastshot = (int)(ticksec+30) % 60;
                    canshoot = false;

            }
        }
            if (al_key_down(&state, ALLEGRO_KEY_G)) {
                    if (shootmode == 1){
                        for (size_t i = 0; i < projectiles.size(); i++) {
                            if (projectiles[i].id == 0){
                                if (projectiles[i].activemode == 0){
                                    projectiles[i].activemode = 1;
                                    projectiles[i].distance = projectiles[i].distance * 2;
                                    projectiles[i].radius = projectiles[i].radius * 1.5;
                                }
                            }
                        }
                    }
                    if (shootmode == 2){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 0){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].momentumx = 0;
                                projectiles[i].momentumy = 0;
                                projectiles[i].exptimer = 20;
                                projectiles[i].distance = projectiles[i].distance*2;
                                projectiles[i].activemode = 2;
                                projectiles[i].radius = 1;
                            }
                        }
                    }
                }
                if (shootmode == 3){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 0){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].momentumx = bxm*3;
                                projectiles[i].momentumy = bym*3;
                                projectiles[i].activemode = 3;
                                for (size_t d = 0; d < 10; d++) {
                                    int xv = get_rand(-10, 10);
                                    int yv = get_rand(-10, 10);
                                    Particle r(projectiles[i].x, projectiles[i].y, xv, yv, 0, {155, 155, 155, 0},0,15,-1.5,1,yv*-0.1,xv*-0.1);
                                    particles.push_back(r);
                                }
                                if (projectiles[i].momentumx*projectiles[i].momentumx +  projectiles[i].momentumy*projectiles[i].momentumy < 1){
                                    projectiles[i].id = -1;
                                }
                            }
                        }
                    }
                }
                if (shootmode == 4){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 0){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].exptimer = 150;
                                projectiles[i].distance = projectiles[i].distance * 0.1;
                                projectiles[i].activemode = 4;
                            }
                        }
                    }
                }
            }
            if (al_key_down(&state, ALLEGRO_KEY_H)) {
             if (!pressmode){
                shootmode++;
                if (shootmode > 4){
                    shootmode = 1;
                }
                pressmode = true;
             }

            } else {
                pressmode = false;
            }
            }

        if (id == 1) {
            if (al_key_down(&state, ALLEGRO_KEY_RIGHT)) {
                momentumx += maxspeed * 0.01;
            }
            if (al_key_down(&state, ALLEGRO_KEY_LEFT)) {
                momentumx -= maxspeed * 0.01;
            }
            if (al_key_down(&state, ALLEGRO_KEY_UP)) {
                if (jumpready) {
                    momentumy = jumppower * -1;
                    jumpready = false;
                }
            }
            if (al_key_down(&state, ALLEGRO_KEY_DOWN)) {
                momentumy += 1.5;
            }
            if (al_key_down(&state, ALLEGRO_KEY_PAD_1)) {
                if (canshoot){
                    Projectile r(x, y, 15,momentumx*2,momentumy*1.3, 50,id, {255, 255, 255, 0});
                    projectiles.push_back(r);
                    lastshot = (int)(ticksec+30) % 60;
                    canshoot = false;
                }
            }
            if (al_key_down(&state, ALLEGRO_KEY_PAD_2)) {
                    if (shootmode == 1){
                        for (size_t i = 0; i < projectiles.size(); i++) {
                            if (projectiles[i].id == 1){
                                if (projectiles[i].activemode == 0){
                                    projectiles[i].activemode = 1;
                                    projectiles[i].distance = projectiles[i].distance * 2;
                                    projectiles[i].radius = projectiles[i].radius * 1.5;
                                }
                            }
                        }
                    }
                    if (shootmode == 2){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 1){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].momentumx = 0;
                                projectiles[i].momentumy = 0;
                                projectiles[i].exptimer = 20;
                                projectiles[i].distance = projectiles[i].distance*2;
                                projectiles[i].activemode = 2;
                                projectiles[i].radius = 1;
                            }
                        }
                    }
                }
                if (shootmode == 3){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 1){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].momentumx = rxm*3;
                                projectiles[i].momentumy = rym*3;
                                projectiles[i].activemode = 3;
                                for (size_t d = 0; d < 10; d++) {
                                    int xv = get_rand(-10, 10);
                                    int yv = get_rand(-10, 10);
                                    Particle r(projectiles[i].x, projectiles[i].y, xv, yv, 0, {155, 155, 155, 0},0,15,-1.5,1,yv*-0.1,xv*-0.1);
                                    particles.push_back(r);
                                }
                                if (projectiles[i].momentumx*projectiles[i].momentumx +  projectiles[i].momentumy*projectiles[i].momentumy < 1){
                                    projectiles[i].id = -1;
                                }
                            }
                        }
                    }
                }
                if (shootmode == 4){
                    for (size_t i = 0; i < projectiles.size(); i++) {
                        if (projectiles[i].id == 1){
                            if (projectiles[i].activemode == 0){
                                projectiles[i].exptimer = 150;
                                projectiles[i].distance = projectiles[i].distance * 0.1;
                                projectiles[i].activemode = 4;
                            }
                        }
                    }
                }
            }
            if (al_key_down(&state, ALLEGRO_KEY_PAD_3)) {
             if (!pressmode){
                shootmode++;
                if (shootmode > 4){
                    shootmode = 1;
                }
                pressmode = true;
             }

            } else {
                pressmode = false;
            }
        }
        for (size_t i = 0; i < projectiles.size(); i++) {
            int  r = projectiles[i].radius;
            float cx = projectiles[i].x;
            float cy = projectiles[i].y;
            float distproj = projectiles[i].distance;
            float dx = abs(cx - x);
            float dy = abs(cy - y);
            float dist = sqrt(dx*dx + dy*dy);
            float angle = atan2(dy, dx);
            float dirX = cos(angle);
            float dirY = sin(angle);
            float tX = plsize / abs(cos(angle));
            float tY = plsize / abs(sin(angle));
            float pmx = projectiles[i].momentumx;
            float pmy = projectiles[i].momentumy;

            float t = min(tX, tY);
            float closestX = dirX * t;
            float closestY = dirY * t;
            float edgeDist = sqrt(closestX*closestX + closestY*closestY);
            (dist <= edgeDist + r);

            if (dist <= edgeDist + r) {
                if (projectiles[i].id != id){
                    if (!(currenthp <=0)){
                        float damage = (sqrt(pmx*pmx + pmy*pmy)+distproj*0.01);
                        if (isfalling) {
                            damage = damage * 1.2;
                        }
                        currenthp = currenthp - damage;
                        for (size_t d = 0; d < 30; d++) {
                            Particle r(projectiles[i].x, projectiles[i].y, get_rand(-10, 10), get_rand(-10, 10), 0, plcolor,0,15,-1,1,3,0);
                            particles.push_back(r);
                        }
                    }
                    if (pmx + pmy < 12345 && projectiles[i].activemode != 4) {
                        momentumx = pmx;
                        momentumy = pmy;
                    }
                    if (projectiles[i].activemode != 2 && projectiles[i].activemode != 4){
                        for (size_t d = 0; d < 25; d++) {
                            int xv = get_rand(-10, 10);
                            int yv = get_rand(-10, 10);
                            Particle r(projectiles[i].x, projectiles[i].y, xv, yv, 0, {255, 155, 0, 0},0,15,-1.5,1,yv*-0.1,xv*-0.1);
                            particles.push_back(r);
                        }
                        projectiles.erase(projectiles.begin() + i);
                    }
                    if (currenthp <= 0){
                        hp = hp + 25;
                        currenthp = hp;
                        y = 3;
                        x = 1280-x;
                        if (id == 0){
                            redwins++;
                        }
                        if (id == 1){
                            bluewins++;
                        }

                    }
                }

                if (projectiles[i].activemode == 2){
                    projectiles[i].distance = projectiles[i].distance*0.7;
                    float nx = ((x - cx) / dist);
                    float ny = ((y - cy) / dist);
                    if (projectiles[i].exptimer < 2 && ((momentumx + nx*15 + momentumy + ny*20) < 12345)){
                        momentumx += nx*15;
                        momentumy += ny*20;
                    }
                }
            }
        }
        x += momentumx;
        momentumx = momentumx * 0.9;
        if (id == 0){
            bxm = momentumx;
        }
        if (id == 1){
            rxm = momentumx;
        }
        y += momentumy;
        for (Obstacle o : obstacles) {
            float px1 = x - plsize;
            float py1 = y - plsize;
            float px2 = x + plsize;
            float py2 = y + plsize;

            if (px1 < o.x2 &&
                px2 > o.x1 &&
                py1 < o.y2 &&
                py2 > o.y1)
            {
                float overlapX = min(px2, (float)o.x2) - max(px1, (float)o.x1);
                float overlapY = min(py2, (float)o.y2) - max(py1, (float)o.y1);
                if (overlapX > 0 && overlapY > 0){
                if (overlapX < overlapY)
                {
                    if (x < (o.x1 + o.x2)/2){
                        x = o.x1 - plsize;
                        momentumx = 0;
                        if (momentumy>0){jumpready = true;}
                    }
                    else{
                        x = o.x2 + plsize;
                        momentumx = 0;
                        if (momentumy>0){jumpready = true;}
                    }
                }
                else
                {
                    if (y < (o.y1 + o.y2)/2){
                        y = o.y1 - plsize;
                        jumpready = true;
                        isfalling = false;
                        if (momentumy > 7){
                            for (size_t d = 0; d < 10; d++) {
                                Particle r(x, y+plsize, get_rand(-10, 10), get_rand(-10, 10), 0, o.plcolor,0,15,-1,1,2,0);
                                particles.push_back(r);
                            }
                        }
                        momentumy = 0;
                    }

                    else{
                        y = o.y2 + plsize;
                        momentumy = 0;
                    }
                }
            }
            }
        }
        if (x > 1280-plsize) {
                x = 1280-plsize;
                }
                if (x < plsize) {
                    x = plsize;
                }

                if (y < 0) {
                    isfalling = false;
                    momentumy = 0;
                    y = 0;
                }

                if (y > 800-plsize) {
                    y = 800-plsize;
                    momentumy = 0;
                    jumpready = true;
                }
            if (isfalling){
                momentumy += gravity * 0.01;
            }else{
                momentumy = 0;
                isfalling = true;
            }
            if (id == 0){
            bym = momentumy;
            }
            if (id == 1){
                rym = momentumy;
            }
    };

    void draw_update() override {
        al_draw_filled_rectangle(
            x - plsize + 2.5, (y - plsize) + (2 * plsize * (1.0f - (float)currenthp / hp)) + 2.5,
            x + plsize - 2.5, y + plsize - 2.5,
            {plcolor.r, plcolor.g, plcolor.b, plcolor.a});
        al_draw_rectangle(
            x - plsize + 2.5, y - plsize + 2.5,
            x + plsize - 2.5, y + plsize - 2.5,
            al_map_rgba(plcolor.r*0.5, plcolor.g*0.5, plcolor.b*0.5, plcolor.a*0.5),5);
        al_draw_line(x, y,x+momentumx*5,y+momentumy*5,{255, 255, 255, 0}, 5);
    }
};

int spawnx = get_rand(0, CENTER_X);
int spawnx2 = 2 * CENTER_X  - spawnx;

Player* redplayer = new Player(spawnx , 100, 25, {255, 0, 0, 0},200, 60, 0, 100, 20);
Player* blueplayer = new Player(spawnx2 , 100, 25, {0, 0, 255, 0},200, 60, 1, 100, 20);

class Screen {
private:
    inline static Screen *instance = nullptr;

    Screen() {};

public:
    static Screen *get_instance() {
        if (instance == nullptr) {
            instance = new Screen();
        }
        return instance;
    }

    void add_object(IObject *obj) {
        objects.push_back(obj);
    }

    void fps_update() {
        if (ticksec == redplayer->lastshot) {
            redplayer->canshoot = true;
        }
        if (ticksec == blueplayer->lastshot) {
            blueplayer->canshoot = true;
        }
        for (size_t i = 0; i < objects.size(); i++) {
            objects[i]->fps_update();
        }
        for (size_t i = 0; i < projectiles.size(); i++) {
            projectiles[i].fps_update();
            projectiles[i].exptimer--;
            if (projectiles[i].activemode == 2){
                projectiles[i].radius = projectiles[i].radius * 1.275;
            }
            if (projectiles[i].id == -1 || ((projectiles[i].activemode == 2 || projectiles[i].activemode == 4) && projectiles[i].exptimer < 0))
            {
                for (size_t d = 0; d < 25; d++) {
                    int xv = get_rand(-10, 10);
                    int yv = get_rand(-10, 10);
                    Particle r(projectiles[i].x, projectiles[i].y, xv, yv, 0, {255, 155, 0, 0},0,15,-1.5,1,yv*-0.1,xv*-0.1);
                    particles.push_back(r);
                }
                if (projectiles[i].activemode == 2){
                    Particle r(projectiles[i].x, projectiles[i].y, 0, 0, 1, {255, 155, 0, 0},2,1,5,60,0,0);
                    particles.push_back(r);
                }
                projectiles.erase(projectiles.begin() + i);

            }
        }
        for (size_t i = 0; i < particles.size(); i++) {
            particles[i].fps_update();
            if (particles[i].mode == -1 ){
                particles.erase(particles.begin() + i);
            }
        }

    }

    void draw_update() {
        for (size_t i = 0; i < objects.size(); i++) {
            objects[i]->draw_update();
        }
        for (size_t i = 0; i < projectiles.size(); i++) {
            projectiles[i].draw_update();
        }
        for (size_t i = 0; i < particles.size(); i++) {
            particles[i].draw_update();
        }
    }
};

void fps_update() {
    Screen::get_instance()->fps_update();
    ticksec++;
    if (ticksec == 60){
        ticksec = 0;
    }
}

void draw_update() {
    Screen::get_instance()->draw_update();
    float coof = 0.5;
    if (redwins+bluewins > 0){
        coof = ((float)(redwins)) / ((float)(redwins+bluewins));
    }
    al_draw_filled_rectangle(
            150, 25,
            ((float)(1280-150-150))*coof+150, 50,
            al_map_rgba(0,0,255, 0));

    al_draw_filled_rectangle(
            ((float)(1280-150-150))*coof+150, 25,
            1280-150, 50,
            al_map_rgba(255,0,0, 0));

    if (redplayer->shootmode == 1){
    al_draw_filled_rectangle(
            25, 25,
            100, 100,
            al_map_rgba(0,0,255, 0));
    }
    if (redplayer->shootmode == 2){
    al_draw_filled_rectangle(
            25, 25,
            100, 100,
            al_map_rgba(255,0,0, 0));
    }
    if (redplayer->shootmode == 3){
    al_draw_filled_rectangle(
            25, 25,
            100, 100,
            al_map_rgba(0,255,0, 0));
    }
    if (redplayer->shootmode == 4){
    al_draw_filled_rectangle(
            25, 25,
            100, 100,
            al_map_rgba(255,255,0, 0));
    }
    if (blueplayer->shootmode == 1){
    al_draw_filled_rectangle(
            1280-100, 25,
            1280-25, 100,
            al_map_rgba(0,0,255, 0));
    }
    if (blueplayer->shootmode == 2){
    al_draw_filled_rectangle(
            1280-100, 25,
            1280-25, 100,
            al_map_rgba(255,0,0, 0));
    }
    if (blueplayer->shootmode == 3){
    al_draw_filled_rectangle(
            1280-100, 25,
            1280-25, 100,
            al_map_rgba(0,255,0, 0));
    }
    if (blueplayer->shootmode == 4){
    al_draw_filled_rectangle(
            1280-100, 25,
            1280-25, 100,
            al_map_rgba(255,255,0, 0));
    }
}


int main() {
    setup_rand();
    int colr = get_rand(138, 228);
    int colg = get_rand(138, 228);
    int colb = get_rand(138, 228);
    for (int i = 0; i < NUM_OBSTACLES; i++) {
            int x1 = get_rand(0, CENTER_X);
            int y1 = get_rand(MAXHEIGHT, MINHEIGHT);
            int x2 = x1 + get_rand(SIZEMIN, SIZEMAX);
            int y2 = y1 + get_rand(SIZEMIN, SIZEMAX);

            int colrp = get_rand(-20, 20);
            int colgp = get_rand(-20, 20);
            int colbp = get_rand(-20, 20);
            Obstacle r(x1, y1, x2, y2, {colr+colrp, colg+colgp, colb+colbp, 0}, {(colr+colrp)*0.6, (colg+colgp)*0.6, (colb+colbp)*0.6, 0});
            Obstacle mirrored = r.mirrorHorizontal(CENTER_X);

            obstacles.push_back(r);
            obstacles.push_back(mirrored);
            Screen::get_instance()->add_object(new Obstacle(r));
            Screen::get_instance()->add_object(new Obstacle(mirrored));
        };

        Screen::get_instance()->add_object(redplayer);
        Screen::get_instance()->add_object(blueplayer);

    try {
        Engine::start(fps_update, draw_update);
    } catch (char const *error) {
        cout << error << endl;
    }

    return 0;
}
