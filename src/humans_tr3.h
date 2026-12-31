#ifndef H_HUMANS_TR3
#define H_HUMANS_TR3

// the people of Tomb Raider 3 after the South Pacific: London, Nevada and Antarctica

#include "creature_tr3.h"

#define SND_TR3_BULLETHIT       50
#define SND_TR3_UZI_STOP        56
#define SND_TR3_THUD            70
#define SND_TR3_OIL_SMG         72
#define SND_TR3_SWAT_SMG        137
#define SND_TR3_FLAME_THROWER   204
#define SND_TR3_ENGLISH_HOY     299
#define SND_TR3_AMERICAN_HOY    300
#define SND_TR3_GUARD_FIRE      305

// The ones with a gun of 15 meshes that take cover behind a low wall: the oil workers of Antarctica (oilred.cpp), the
// security guards of London (londsec.cpp) and the guards with a machine gun of the High Security Compound (mpgun.cpp)
struct GunGuard : CreatureTR3 {

    enum {
        ANIM_AIM_1      = 1,
        ANIM_AIM_1_LOOP = 12,
        ANIM_DEATH      = 14,
        ANIM_WALK_STOP  = 17,
        ANIM_AIM_4_A    = 18,
        ANIM_AIM_4_B    = 19,
        ANIM_RUN_STOP_A = 27,
        ANIM_RUN_STOP_B = 28,
    };

    enum {
        STATE_WAIT = 1,
        STATE_WALK,
        STATE_RUN,
        STATE_AIM_1,
        STATE_SHOOT_1,
        STATE_AIM_2,
        STATE_SHOOT_2,
        STATE_SHOOT_3A,
        STATE_SHOOT_3B,
        STATE_SHOOT_4A,
        STATE_AIM_3,
        STATE_AIM_4,
        STATE_DEATH,
        STATE_SHOOT_4B,
        STATE_DUCK,
        STATE_DUCKED,
        STATE_DUCK_AIM,
        STATE_DUCK_SHOT,
        STATE_DUCK_WALK,
        STATE_STAND,
    };

    float damage;
    int   walkTurn;

    GunGuard(IGame *game, int entity, float health, float damage, int walkTurn) : CreatureTR3(game, entity, health, 102), damage(damage), walkTurn(walkTurn) {
        setHuman(7, 14);
    }

    virtual int  deathState() { return STATE_DEATH; }
    virtual void die()        { setAnimation(ANIM_DEATH); }
    virtual bool isViolent()  { return !isLaraFoe(); }

    virtual void lookOut(int laraAngle, float laraDist) = 0;
    virtual float farRange()  { return TR3_MID; } // it walks and shoots from farther away

    bool fire(float damage) {
        return shoot(13, vec3(0.0f, 160.0f, 40.0f), damage);
    }

    void dyingShot(float damage, int sound) {
        if (!targetable() || info.angle <= -0x2000 || info.angle >= 0x2000)
            return;
        torsoY = headY = info.angle;
        fire(damage);
        game->playSound(sound, pos, Sound::PAN);
    }

    // hit behind a low wall it may stop shooting to duck
    void maybeDuck(bool cover) {
        if (hitNow && !(rnd() & 3) && cover) {
            required = STATE_DUCK;
            goal     = STATE_WAIT;
        }
    }

    virtual void turnWaiting() {
        faceEnemy(1820);
        maxTurn = 0;
    }

    virtual void startShooting() {
        if (info.dist > TR3_MID)
            goal = STATE_WALK;
        else
            chooseShot();
    }

    void chooseShot() {
        int r = rnd();
        goal = r < 0x2000 ? STATE_SHOOT_1 : (r < 0x4000 ? STATE_SHOOT_2 : STATE_AIM_3);
    }

    virtual void shootTwice(bool cover) {
        if (onFrame(0)) {
            if (!fire(damage))
                goal = STATE_WAIT;
        } else
            maybeDuck(cover);
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);
        bool  cover  = hasCover(laraAngle, laraDist);
        bool  hide   = cover && (isAimedAt() || hitNow);
        bool  follow = (aiBits & BIT_FOLLOW) && (reachedGoal || laraDist > TR3_MID);

        lookOut(laraAngle, laraDist);

        switch (state) {
            case STATE_WAIT : {
                headY = laraAngle;
                int a = animation.index;
                bool turning = a == ANIM_WALK_STOP || a == ANIM_RUN_STOP_A || a == ANIM_RUN_STOP_B;
                turnWaiting();
                if (!turning)
                    face = 0.0f;

                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    goal  = STATE_WAIT;
                } else if (aiBits & BIT_PATROL)
                    goal  = STATE_WALK;
                else if (hide || required == STATE_DUCK)
                    goal  = STATE_DUCK;
                else if (mood == MOOD_ESCAPE)
                    goal  = STATE_RUN;
                else if (targetable())
                    startShooting();
                else if (mood == MOOD_SLEEP || follow)
                    goal  = info.ahead ? STATE_WAIT : STATE_WALK;
                else
                    goal  = STATE_RUN;
                break;
            }

            case STATE_WALK :
                headY   = laraAngle;
                maxTurn = walkTurn;
                if (aiBits & BIT_PATROL) {
                    goal  = STATE_WALK;
                    headY = 0;
                } else if (hide) {
                    required = STATE_DUCK;
                    goal     = STATE_WAIT;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (targetable())
                    goal = (info.dist > farRange() && info.zone == info.enemyZone) ? STATE_AIM_4 : STATE_WAIT;
                else if (mood == MOOD_SLEEP)
                    goal = info.ahead ? STATE_WALK : STATE_WAIT;
                else
                    goal = STATE_RUN;
                break;

            case STATE_RUN :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = 1820;
                tiltY   = turned / 2;
                if (aiBits & BIT_GUARD)
                    goal = STATE_WAIT;
                else if (hide) {
                    required = STATE_DUCK;
                    goal     = STATE_WAIT;
                } else if (mood != MOOD_ESCAPE) {
                    if (targetable() || follow)
                        goal = STATE_WAIT;
                    else if (mood == MOOD_SLEEP)
                        goal = STATE_WALK;
                }
                break;

            case STATE_AIM_1 :
                aim();
                if ((animation.index == ANIM_AIM_1_LOOP && onFrame(0)) || (animation.index == ANIM_AIM_1 && onFrame(10))) {
                    if (!fire(damage))
                        required = STATE_WAIT;
                } else
                    maybeDuck(cover);
                break;

            case STATE_SHOOT_1 :
                aim();
                if (required == STATE_WAIT)
                    goal = STATE_WAIT;
                break;

            case STATE_SHOOT_2 :
                aim();
                shootTwice(cover);
                break;

            case STATE_SHOOT_3A :
            case STATE_SHOOT_3B :
                aim();
                if (onFrame(0) || onFrame(11)) {
                    if (!fire(damage))
                        goal = STATE_WAIT;
                } else
                    maybeDuck(cover);
                break;

            case STATE_AIM_4 :
                aim();
                if ((animation.index == ANIM_AIM_4_A && onFrame(17)) || (animation.index == ANIM_AIM_4_B && onFrame(6))) {
                    if (!fire(damage))
                        required = STATE_WALK;
                } else
                    maybeDuck(cover);
                if (info.dist < farRange())
                    required = STATE_WALK;
                break;

            case STATE_SHOOT_4A :
            case STATE_SHOOT_4B :
                aim();
                if (required == STATE_WALK || (onFrame(16) && !fire(damage)) || info.dist < farRange())
                    goal = STATE_WALK;
                break;

            case STATE_DUCKED :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = 0;
                if (targetable())
                    goal = STATE_DUCK_AIM;
                else if (hitNow || !cover || (info.ahead && !(rnd() & 31)))
                    goal = STATE_STAND;
                else
                    goal = STATE_DUCK_WALK;
                break;

            case STATE_DUCK_AIM :
                maxTurn = 182;
                if (info.ahead)
                    torsoY = info.angle;
                goal = targetable() ? STATE_DUCK_SHOT : STATE_DUCKED;
                break;

            case STATE_DUCK_SHOT :
                if (info.ahead)
                    torsoY = info.angle;
                if (onFrame(0) && (!fire(damage) || !(rnd() & 7)))
                    goal = STATE_DUCKED;
                break;

            case STATE_DUCK_WALK :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = walkTurn;
                if (targetable() || hitNow || !cover || (info.ahead && !(rnd() & 31)))
                    goal = STATE_DUCKED;
                break;

            case STATE_STAND :
                standUp();
                break;
        }
    }

    virtual void standUp() {}
};

struct OilWorker : GunGuard {

    OilWorker(IGame *game, int entity) : GunGuard(game, entity, 34.0f, 35.0f, 1092) {}

    virtual void lookOut(int laraAngle, float laraDist) {
        if ((laraDist < TR3_NEAR || hitNow || seesLara(laraAngle, laraDist)) && !(aiBits & BIT_FOLLOW))
            alertGuards(SND_TR3_AMERICAN_HOY);
    }

    virtual void dying() {
        if (onFrame(47))
            dyingShot(105.0f, SND_TR3_OIL_SMG);
    }

    virtual void standUp() {
        faceEnemy(1092);
    }
};

struct LondonGuard : GunGuard {

    LondonGuard(IGame *game, int entity) : GunGuard(game, entity, 28.0f, 32.0f, 910) {}

    virtual void turnWaiting() { // it goes on turning as it did before
        faceEnemy(1820);
    }

    virtual void lookOut(int laraAngle, float laraDist) {
        if (hitNow || ((laraDist < TR3_NEAR || seesLara(laraAngle, laraDist)) && fabsf(getLara()->pos.y - pos.y) < 2048.0f))
            alertGuards(SND_TR3_ENGLISH_HOY);
    }

    virtual void dying() {
        if ((onFrame(3) || onFrame(28)) && (rnd() & 1))
            dyingShot(64.0f, SND_TR3_GUARD_FIRE);
    }
};

// a prisoner nearer than Lara is one it shoots at
inline Character* nearestPrisoner(CreatureTR3 *c) {
    Character *lara = c->getLara();
    Character *best = lara;
    float      dist = distTR3(lara->pos - c->pos);
    for (Controller *n = Controller::first; n; n = n->next) {
        if (n == c || n->getEntity().type != TR::Entity::PRISONER || !((Character*)n)->isActiveTarget())
            continue;
        float d = distTR3(n->pos - c->pos);
        if (d < dist) {
            best = (Character*)n;
            dist = d;
        }
    }
    return best;
}

// a closing door or a gate shuts it in a box no one can be in
inline void hurtInBlocked(CreatureTR3 *c) {
    if (c->box == TR::NO_BOX || !c->level->boxes[c->box].overlap.block)
        return;
    c->addBloodSpikes();
    c->hit(20.0f);
}

struct MilitaryGun : GunGuard {

    MilitaryGun(IGame *game, int entity) : GunGuard(game, entity, 28.0f, 32.0f, 1092) {}

    virtual Character* chooseFoe() { return nearestPrisoner(this); }
    virtual float      farRange()  { return 0x240000; }

    virtual void turnWaiting() {
        maxTurn = 0;
        if (abs(info.angle) < 1820)
            faceEnemy(1820);
    }

    virtual void startShooting() {
        chooseShot();
    }

    virtual void shootTwice(bool cover) {
        if (onFrame(0))
            goal = STATE_WAIT;
        else
            maybeDuck(cover);
    }

    virtual void lookOut(int laraAngle, float laraDist) {
        if (laraDist < TR3_NEAR || hitNow || seesLara(laraAngle, laraDist))
            alertGuards(SND_TR3_AMERICAN_HOY);
    }

    virtual void control() {
        hurtInBlocked(this);
        GunGuard::control();
    }

    virtual void dying() {
        if (onFrame(1) && !(rnd() & 3))
            dyingShot(32.0f, SND_TR3_OIL_SMG);
    }
};

// The ones with a machine gun: the SWAT of Area 51 and the mercenaries of London (swat.cpp), the white soldiers of the
// Meteorite Cavern (oilsmg.cpp)
struct SwatGun : CreatureTR3 {

    enum {
        ANIM_STOP      = 12,
        ANIM_WALK_STOP = 17,
        ANIM_DEATH     = 19,
    };

    enum {
        STATE_STOP = 1,
        STATE_WALK,
        STATE_RUN,
        STATE_WAIT,
        STATE_SHOOT_1,
        STATE_SHOOT_2,
        STATE_DEATH,
        STATE_AIM_1,
        STATE_AIM_2,
        STATE_AIM_3,
        STATE_SHOOT_3,
    };

    bool soldier;       // of the Meteorite Cavern
    int  count;         // ticks to the next shot; dying: it shoots
    int  hoy, shot;     // sounds
    vec3 gun;

    SwatGun(IGame *game, int entity) : CreatureTR3(game, entity, 45.0f, 102), count(0), gun(0.0f, 300.0f, 64.0f) {
        setHuman(1, 8);
        soldier = getEntity().type == TR::Entity::ENEMY_RX_TECH_GUY_2;
        if (soldier) {
            health = 30.0f;
            gun.y  = 400.0f;
        }
        hoy  = getEntity().type == TR::Entity::ENEMY_LONDON_MERCENARY ? SND_TR3_ENGLISH_HOY : SND_TR3_AMERICAN_HOY;
        shot = getEntity().type == TR::Entity::ENEMY_MILITARY_3       ? SND_TR3_SWAT_SMG    : SND_TR3_OIL_SMG;
        setAnimation(ANIM_STOP);
    }

    virtual int  deathState() { return STATE_DEATH; }
    virtual bool isViolent()  { return !isLaraFoe(); }

    virtual void die() {
        setAnimation(ANIM_DEATH);
        count = !(rnd() & (soldier ? 3 : 1)); // a last burst
    }

    virtual void dying() {
        if (!count)
            return;
        int  f    = animation.frameIndex;
        bool last = soldier ? (f > 3 && f < 31) : (f > 44 && f < 52);
        bool now  = false;
        for (int i = fromFrame; i <= f; i++)
            now |= !(i & 3);
        if (!last || !now)
            return;
        if (soldier) {
            torsoY = headY = info.angle;
            shoot(7, gun, 0.0f);
        } else {
            if (!targetable() || info.angle <= -0x2000 || info.angle >= 0x2000)
                return;
            torsoY = headY = info.angle;
            shoot(7, gun, 84.0f);
        }
        game->playSound(shot, pos, Sound::PAN);
    }

    void lookOut(int laraAngle, float laraDist) {
        bool sees = laraDist < TR3_NEAR || seesLara(laraAngle, laraDist);
        if (soldier ? ((sees || hitNow) && !(aiBits & BIT_FOLLOW)) : (hitNow || (sees && fabsf(getLara()->pos.y - pos.y) < 2048.0f)))
            alertGuards(hoy);
    }

    void guard() {
        headY = lookAround();
        if (!(rnd() & 0xFF))
            goal = state == STATE_STOP ? STATE_WAIT : STATE_STOP;
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);
        bool  follow = (aiBits & BIT_FOLLOW) && (reachedGoal || laraDist > TR3_MID);

        if (!soldier)
            hurtInBlocked(this);

        lookOut(laraAngle, laraDist);

        switch (state) {
            case STATE_STOP :
                headY   = laraAngle;
                count   = 0;
                maxTurn = 0;
                if (animation.index == ANIM_WALK_STOP)
                    faceEnemy(soldier ? 1820 : 1638);

                if (aiBits & BIT_GUARD)
                    guard();
                else if (aiBits & BIT_PATROL)
                    goal = STATE_WALK;
                else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (targetable()) {
                    if (info.dist >= TR3_FAR && info.zone == info.enemyZone)
                        goal = STATE_WALK;
                    else
                        goal = rnd() < 0x4000 ? STATE_AIM_1 : STATE_AIM_3;
                } else if (mood == MOOD_SLEEP || follow)
                    goal = STATE_STOP;
                else
                    goal = info.dist > TR3_MID ? STATE_RUN : STATE_WALK;
                break;

            case STATE_WALK :
                headY   = laraAngle;
                count   = 0;
                maxTurn = soldier ? 910 : 1092;
                if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if ((aiBits & BIT_GUARD) || follow)
                    goal = STATE_STOP;
                else if (targetable())
                    goal = (info.dist < TR3_FAR || info.zone != info.enemyZone) ? STATE_STOP : STATE_AIM_2;
                else if (mood == MOOD_SLEEP) {
                    if (info.ahead)
                        goal = STATE_STOP;
                } else if (info.dist > TR3_MID)
                    goal = STATE_RUN;
                break;

            case STATE_RUN :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = soldier ? 1820 : 1638;
                tiltY   = turned / 2;
                if ((aiBits & BIT_GUARD) || follow)
                    goal = STATE_WALK;
                else if (mood != MOOD_ESCAPE)
                    if (targetable() || mood == MOOD_SLEEP || (mood == MOOD_STALK && !(aiBits & BIT_FOLLOW) && info.dist < TR3_MID))
                        goal = STATE_WALK;
                break;

            case STATE_WAIT :
                headY   = laraAngle;
                count   = 0;
                maxTurn = 0;
                if (aiBits & BIT_GUARD)
                    guard();
                else if (targetable())
                    goal = STATE_SHOOT_1;
                else if (mood != MOOD_SLEEP || !info.ahead)
                    goal = STATE_STOP;
                break;

            case STATE_SHOOT_1 :
            case STATE_SHOOT_2 :
            case STATE_SHOOT_3 :
                if (state == STATE_SHOOT_3 && goal != STATE_STOP && (mood == MOOD_ESCAPE || info.dist > TR3_FAR || !targetable()))
                    goal = STATE_STOP;
                aim();
                if (count)
                    count--;
                else {
                    shoot(7, gun, 28.0f);
                    count = 5;
                }
                break;

            case STATE_AIM_1 :
            case STATE_AIM_3 :
                count = 0;
                aim();
                if (info.ahead)
                    goal = !targetable() ? STATE_STOP : (state == STATE_AIM_1 ? STATE_SHOOT_1 : STATE_SHOOT_3);
                break;

            case STATE_AIM_2 :
                count = 0;
                aim();
                if (info.ahead)
                    goal = targetable() ? STATE_SHOOT_2 : STATE_WALK;
                break;
        }
    }
};

// The ones that fight with their fists or a club: the punks of London (punk.cpp), the dam workers of the Nevada Desert
// (51civvy.cpp), the guards with a baton (51baton.cpp) and the prisoners (prisoner.cpp) of the High Security Compound
struct Brawler : CreatureTR3 {

    enum {
        ANIM_STOP    = 6,
        ANIM_DEATH   = 26,
        ANIM_CLIMB_4 = 27,
        ANIM_CLIMB_2 = 28,
        ANIM_CLIMB_3 = 29,
        ANIM_FALL_4  = 30,
    };

    enum {
        STATE_STOP = 1,
        STATE_WALK,
        STATE_PUNCH_2,
        STATE_AIM_2,
        STATE_WAIT,
        STATE_AIM_1,
        STATE_AIM_0,
        STATE_PUNCH_1,
        STATE_PUNCH_0,
        STATE_RUN,
        STATE_DEATH,
        STATE_KICK,     // of the guards with a baton, the others climb in this state
    };

    #define BRAWLER_HAND_MASK 0x2400
    #define BRAWLER_FOOT_MASK 0x0060

    struct Style {
        int   walkTurn, runTurn;
        float range0, range1, range2;                   // squared
        float damage0, damage1, damage2;                // to Lara
        float otherDamage0, otherDamage1, otherDamage2; // to another
        vec3  hand;
    } style;

    int  strikes; // the hits of an attack

    Brawler(IGame *game, int entity, float health, const Style &style) : CreatureTR3(game, entity, health, 102), style(style), strikes(0) {
        stepHeight =  1024;
        dropHeight = -1024;
        setHuman(7, 14);
        setAnimation(ANIM_STOP);
        updateZone();
    }

    virtual int  deathState() { return STATE_DEATH; }
    virtual void die()        { setAnimation(ANIM_DEATH); }

    virtual void lookOut(int laraAngle, float laraDist) = 0;
    virtual void onStrike()   {}
    virtual bool walkClose()  { return false; } // walks up to an enemy within a block
    virtual bool canKick()    { return false; }

    virtual void stopEscape() {
        goal = (!isAimedAt() && info.ahead) ? STATE_STOP : STATE_RUN;
    }

    void punch(int id, float damage, float otherDamage) {
        if (id == 2 ? strikes == 2 : strikes != 0)
            return;
        if (strike(BRAWLER_HAND_MASK, 13, style.hand, damage, otherDamage)) {
            strikes = id;
            onStrike();
        }
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);
        bool  follow = (aiBits & BIT_FOLLOW) && (reachedGoal || laraDist > TR3_MID);

        lookOut(laraAngle, laraDist);

        switch (state) {
            case STATE_WAIT :
                if (alerted || goal == STATE_RUN) {
                    goal = STATE_STOP;
                    break;
                }
                // fall through
            case STATE_STOP :
                strikes = 0;
                maxTurn = 0;
                headY   = laraAngle;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    if (!(rnd() & 0xFF))
                        goal = state == STATE_STOP ? STATE_WAIT : STATE_STOP;
                } else if (aiBits & BIT_PATROL)
                    goal = STATE_WALK;
                else if (mood == MOOD_ESCAPE)
                    stopEscape();
                else if (mood == MOOD_SLEEP || follow)
                    goal = required ? required : (info.ahead ? STATE_STOP : STATE_RUN);
                else if (info.bite && info.dist < style.range0)
                    goal = STATE_AIM_0;
                else if (info.bite && info.dist < style.range1)
                    goal = STATE_AIM_1;
                else if (info.bite && info.dist < TR3_NEAR && walkClose())
                    goal = STATE_WALK;
                else
                    goal = STATE_RUN;
                break;

            case STATE_WALK :
                headY   = laraAngle;
                maxTurn = style.walkTurn;
                if (canKick())
                    strikes = 0;
                if (aiBits & BIT_PATROL) {
                    goal  = STATE_WALK;
                    headY = 0;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (mood == MOOD_SLEEP) {
                    if (rnd() < 256) {
                        required = STATE_WAIT;
                        goal     = STATE_STOP;
                    }
                } else if (canKick() && info.bite && info.dist < 0x240000 && info.xAngle < 0)
                    goal = STATE_KICK;
                else if (info.bite && info.dist < style.range0)
                    goal = STATE_STOP;
                else if (info.bite && info.dist < style.range2)
                    goal = STATE_AIM_2;
                else
                    goal = STATE_RUN;
                break;

            case STATE_AIM_2 :
                aim();
                maxTurn = style.walkTurn;
                strikes = 0;
                goal    = (info.bite && info.dist < style.range2) ? STATE_PUNCH_2 : STATE_WALK;
                break;

            case STATE_AIM_1 :
                aim();
                maxTurn = style.walkTurn;
                strikes = 0;
                goal    = (info.ahead && info.dist < style.range1) ? STATE_PUNCH_1 : STATE_STOP;
                break;

            case STATE_AIM_0 :
                aim();
                maxTurn = style.walkTurn;
                strikes = 0;
                goal    = (info.bite && info.dist < style.range0) ? STATE_PUNCH_0 : STATE_STOP;
                break;

            case STATE_PUNCH_2 :
                aim();
                maxTurn = style.walkTurn;
                punch(2, style.damage2, style.otherDamage2);
                break;

            case STATE_PUNCH_1 :
                aim();
                maxTurn = style.walkTurn;
                punch(1, style.damage1, style.otherDamage1);
                if (info.ahead && info.dist > style.range1 && info.dist < style.range2)
                    goal = STATE_PUNCH_2;
                break;

            case STATE_PUNCH_0 :
                aim();
                maxTurn = style.walkTurn;
                punch(1, style.damage0, style.otherDamage0);
                break;

            case STATE_RUN :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = style.runTurn;
                tiltY   = turned / 2;
                if (aiBits & BIT_GUARD)
                    goal = STATE_WAIT;
                else if (mood == MOOD_ESCAPE) {
                    if (!isAimedAt() && info.ahead)
                        goal = STATE_STOP;
                } else if (follow)
                    goal = STATE_STOP;
                else if (mood == MOOD_SLEEP || (info.ahead && info.dist < TR3_NEAR))
                    goal = STATE_WALK;
                break;

            case STATE_KICK :
                if (canKick())
                    kick();
                break;
        }
    }

    virtual void kick() {}

    virtual void move() {
        if (state >= STATE_DEATH)
            CreatureTR3::move();
        else
            vault(ANIM_CLIMB_4, ANIM_CLIMB_2, ANIM_CLIMB_3, ANIM_FALL_4);
    }
};

// a punk that stood at a fire took it for a torch: it burns Lara with the third hit
struct Punk : Brawler {

    int torch;

    static Style punkStyle() {
        Style s = { 910, 1092, 0x40000, 0x100000, 0x190000, 80.0f, 80.0f, 100.0f, 0.0f, 0.0f, 0.0f, vec3(16.0f, 48.0f, 320.0f) };
        return s;
    }

    Punk(IGame *game, int entity) : Brawler(game, entity, 20.0f, punkStyle()), torch(0) {
        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.room != me.room)
                continue;
            if (e.type == TR::Entity::ENEMY_PUNK && i < entity) { // the fire is gone
                torch = 0;
                break;
            }
            if (e.type == TR::Entity::PARTICLE_FIRE_1)
                torch = 3;
        }
    }

    // the fires taken for torches
    static bool isTorch(TR::Level *level, const TR::Entity &fire) {
        for (int i = 0; i < level->entitiesBaseCount; i++)
            if (level->entities[i].type == TR::Entity::ENEMY_PUNK && level->entities[i].room == fire.room)
                return true;
        return false;
    }

    virtual uint16 saveValue()             { return torch; }
    virtual void   loadValue(uint16 value) { torch = value; }

    virtual void checkFoe() {
        if (!alerted && isLaraFoe())
            foe = NULL;
    }

    virtual void lookOut(int laraAngle, float laraDist) {
        if (hitNow || ((laraDist < TR3_NEAR || seesLara(laraAngle, laraDist)) && fabsf(getLara()->pos.y - pos.y) < 1280.0f &&
                       level->id != TR::LVL_TR3_TOWER && !(aiBits & BIT_FOLLOW)))
            alertGuards(SND_TR3_ENGLISH_HOY);
    }

    virtual void stopEscape() {
        if (!isAimedAt() && info.ahead && !hitNow)
            goal = STATE_STOP;
    }

    virtual void onStrike() {
        if (torch == 1)
            Flame::catchFire(game, foe);
        else if (torch)
            torch--;
    }

    void addFlame() {
        vec3 p = getJoint(13) * (style.hand + vec3(float(rand() & 15) - 8.0f, float(rand() & 15) - 8.0f, float(rand() & 15) - 8.0f));
        puffs.addFire(p, vec3(randf() - 0.5f, -0.5f, randf() - 0.5f) * 8.0f, 80.0f + (rand() & 31), 20.0f, 24 + (rand() & 7), -1.0f);
    }

    virtual void control() {
        Brawler::control();
        if (torch)
            addFlame();
    }

    virtual void dying() {
        if (torch)
            addFlame();
    }

    virtual void updateLight() {
        if (torch && flags.active)
            light.set(level, entity, getRoomIndex(), getJoint(13) * style.hand, FIRE_LIGHT_COLOR * (0.85f + randf() * 0.15f), 3328.0f);
        else
            light.off(level, entity);
    }
};

struct DamGuard : Brawler {

    static Style guardStyle() {
        Style s = { 910, 1092, 0x1C639, 0x718E4, 0x100000, 40.0f, 40.0f, 50.0f, 0.0f, 0.0f, 0.0f, vec3(0.0f) };
        return s;
    }

    DamGuard(IGame *game, int entity) : Brawler(game, entity, 15.0f, guardStyle()) {}

    virtual bool walkClose() { return true; }

    // it runs from Lara far away and looking at it
    virtual Mood adjustMood(Mood newMood) {
        return (isLaraFoe() && info.dist > TR3_FAR && info.facing < 0x3000 && info.facing > -0x3000) ? MOOD_ESCAPE : newMood;
    }

    virtual void lookOut(int laraAngle, float laraDist) {
        hurtInBlocked(this);
        if ((laraDist < TR3_NEAR || hitNow || seesLara(laraAngle, laraDist)) && !(aiBits & BIT_FOLLOW))
            alertGuards(SND_TR3_AMERICAN_HOY);
    }
};

struct MilitaryBaton : Brawler {

    static Style batonStyle() {
        Style s = { 1092, 1274, 0x40000, 0x100000, 0x190000, 80.0f, 80.0f, 100.0f, 5.0f, 5.0f, 6.0f, vec3(247.0f, 10.0f, 11.0f) };
        return s;
    }

    MilitaryBaton(IGame *game, int entity) : Brawler(game, entity, 25.0f, batonStyle()) {}

    virtual Character* chooseFoe() { return nearestPrisoner(this); }
    virtual bool       canKick()   { return true; }

    virtual void lookOut(int laraAngle, float laraDist) {
        hurtInBlocked(this);
        if (hitNow || ((laraDist < TR3_NEAR || seesLara(laraAngle, laraDist)) && fabsf(getLara()->pos.y - pos.y) < 1024.0f))
            alertGuards(SND_TR3_AMERICAN_HOY);
    }

    virtual void kick() {
        if (info.ahead)
            torsoY = info.angle;
        maxTurn = style.walkTurn;
        if (strikes != 1 && animation.frameIndex > 8 && strike(BRAWLER_FOOT_MASK, 6, vec3(0.0f, 0.0f, 100.0f), 150.0f, 9.0f))
            strikes = 1;
    }

    virtual void move() { // the kick comes after the death in its states, it doesn't climb then
        Brawler::move();
    }
};

// a prisoner fights the guards, and Lara only when she hurt one of them
struct Prisoner : Brawler {

    static Style prisonerStyle() {
        Style s = { 1274, 2002, 0x1C639, 0x718E4, 0x90000, 40.0f, 40.0f, 50.0f, 20.0f, 20.0f, 25.0f, vec3(10.0f, 10.0f, 11.0f) };
        return s;
    }

    Prisoner(IGame *game, int entity) : Brawler(game, entity, 20.0f, prisonerStyle()) {}

    virtual bool walkClose()   { return true; }
    virtual bool usesMarkers() { return aiBits && aiBits != BIT_MODIFY; }

    virtual Character* chooseFoe() {
        if (hurtByLara)
            return getLara();
        Character *best = NULL;
        float      dist = 0.0f;
        for (Controller *c = Controller::first; c; c = c->next) {
            const TR::Entity &e = c->getEntity();
            if (c == this || !e.isEnemy() || e.type == TR::Entity::PRISONER || e.type == TR::Entity::GUN_TURRET || !((Character*)c)->isActiveTarget())
                continue;
            vec3 v = c->pos - pos;
            if (fabsf(v.x) > 32000.0f || fabsf(v.z) > 32000.0f)
                continue;
            float d = distTR3(v);
            if (!best || d < dist) {
                best = (Character*)c;
                dist = d;
            }
        }
        return best;
    }

    virtual void checkFoe() {
        if (!hurtByLara && isLaraFoe())
            foe = NULL;
    }

    virtual void lookOut(int laraAngle, float laraDist) {
        hurtInBlocked(this);
        if (aiBits == BIT_MODIFY && health > 0.0f)
            health = 200.0f;
        if (hurtByLara)
            alertGuards(SND_TR3_AMERICAN_HOY);
    }

    virtual void stopEscape() {
        goal = (!isAimedAt() && info.ahead && !hitNow) ? STATE_STOP : STATE_RUN;
    }
};

// The one with a flamethrower (flamer.cpp): in the mines he burns the mutants and leaves Lara alone until she hurts him
struct Flamethrower : CreatureTR3 {

    enum {
        ANIM_STOP  = 12,
        ANIM_DEATH = 19,
    };

    enum {
        STATE_STOP   = 1,
        STATE_WALK   = 2,
        STATE_WAIT   = 4,
        STATE_FIRE_2 = 6,
        STATE_DEATH  = 7,
        STATE_AIM_2  = 9,
        STATE_AIM_3  = 10,
        STATE_FIRE_3 = 11,
    };

    #define FLAMER_RANGE 0x1000000 // 4 blocks, squared

    Jet  jet;
    int  power;
    bool chamber;
    bool sounding; // the sample loops until it is stopped

    Flamethrower(IGame *game, int entity) : CreatureTR3(game, entity, 36.0f, 102), power(0), sounding(false) {
        chamber = level->id == TR::LVL_TR3_CHAMBER;
        setHuman(1, 8);
    }

    virtual int  deathState() { return STATE_DEATH; }
    virtual void die()        { setAnimation(ANIM_DEATH); }
    virtual bool isViolent()  { return false; }

    virtual Character* chooseFoe() {
        if (hurtByLara || chamber)
            return getLara();
        Character *best = NULL;
        float      dist = 0.0f;
        for (Controller *c = Controller::first; c; c = c->next) {
            const TR::Entity &e = c->getEntity();
            if (c == this || !e.isEnemy() || e.type == TR::Entity::ENEMY_RX_TECH_GUY_2 || e.type == TR::Entity::ENEMY_RX_TECH_FLAME_GUY || !((Character*)c)->isActiveTarget())
                continue;
            float d = distTR3(c->pos - pos);
            if (!best || d < dist) {
                best = (Character*)c;
                dist = d;
            }
        }
        return best;
    }

    virtual void checkFoe() {
        if (isLaraFoe()) {
            if (!hurtByLara && !chamber)
                foe = NULL;
        } else
            info.xAngle -= 2048;
    }

    bool canBurn(float range) {
        return info.dist < range && targetable() && (!isLaraFoe() || hurtByLara || chamber);
    }

    void burn() {
        if (power < 40)
            power += power / 4 + 1;
        Basis b = getJoint(7);
        jet.breathe(b * vec3(0.0f, 340.0f, 64.0f), b * vec3(0.0f, 680.0f, 64.0f), float(power < 40 ? power : 12 + (rand() & 31)), puffs);
        if (power >= 40 && foe && foe->getEntity().type == TR::Entity::ENEMY_CRAWLER_MUTANT_2)
            ((CreatureTR3*)foe)->onFlamed();
        game->playSound(SND_TR3_FLAME_THROWER, pos, Sound::PAN);
        sounding = true;
    }

    void pilotFlame() {
        vec3 p = getJoint(7) * vec3(0.0f, 340.0f, 64.0f);
        puffs.add(p, vec3(randf() - 0.5f, -0.3f, randf() - 0.5f), vec3(64.0f, 64.0f, 160.0f), vec3(32.0f, 128.0f, 32.0f), 20.0f, 36.0f, 8);
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);

        if (hitNow || ((laraDist < TR3_NEAR || seesLara(laraAngle, laraDist)) && chamber))
            alertGuards(SND_TR3_AMERICAN_HOY);

        jet.step(game, this, puffs);
        if (state != STATE_FIRE_2 && state != STATE_FIRE_3)
            pilotFlame();

        switch (state) {
            case STATE_STOP :
                headY   = laraAngle;
                power   = 0;
                maxTurn = 0;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    if (!(rnd() & 0xFF))
                        goal = STATE_WAIT;
                } else if ((aiBits & BIT_PATROL) || mood == MOOD_ESCAPE)
                    goal = STATE_WALK;
                else if (canBurn(TR3_SHOT_RANGE))
                    goal = info.dist >= FLAMER_RANGE ? STATE_WALK : STATE_AIM_3;
                else if (mood == MOOD_SLEEP && info.ahead && !(rnd() & 0xFF))
                    goal = STATE_WAIT;
                else if (mood == MOOD_ATTACK || !(rnd() & 0xFF))
                    goal = STATE_WALK;
                break;

            case STATE_WALK :
                headY   = laraAngle;
                power   = 0;
                maxTurn = 910;
                if (aiBits & BIT_GUARD)
                    setAnimation(ANIM_STOP);
                else if ((aiBits & BIT_PATROL) || mood == MOOD_ESCAPE)
                    goal = STATE_WALK;
                else if (canBurn(TR3_SHOT_RANGE))
                    goal = info.dist >= FLAMER_RANGE ? STATE_AIM_2 : STATE_STOP;
                else
                    goal = (mood == MOOD_SLEEP && info.ahead) ? STATE_STOP : STATE_WALK;
                break;

            case STATE_WAIT :
                headY = laraAngle;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    if (!(rnd() & 0xFF))
                        goal = STATE_STOP;
                } else if (canBurn(FLAMER_RANGE) || mood != MOOD_SLEEP)
                    goal = STATE_STOP;
                break;

            case STATE_AIM_2 :
            case STATE_AIM_3 :
                power = 0;
                aim();
                if (info.ahead) {
                    if (state == STATE_AIM_2)
                        goal = canBurn(FLAMER_RANGE) ? STATE_FIRE_2 : STATE_WALK;
                    else
                        goal = canBurn(FLAMER_RANGE) ? STATE_FIRE_3 : STATE_STOP;
                }
                break;

            case STATE_FIRE_2 :
            case STATE_FIRE_3 :
                aim();
                if (!info.ahead || !canBurn(FLAMER_RANGE))
                    goal = state == STATE_FIRE_2 ? STATE_WALK : STATE_STOP;
                burn();
                break;
        }
    }

    virtual void dying() {
        jet.step(game, this, puffs);
        pilotFlame();
    }

    virtual void updateLight() {
        if (sounding && (health <= 0.0f || (state != STATE_FIRE_2 && state != STATE_FIRE_3))) {
            Sound::stop(SND_TR3_FLAME_THROWER, &pos);
            sounding = false;
        }
        if (!flags.active) {
            light.off(level, entity);
            return;
        }
        bool fire = state == STATE_FIRE_2 || state == STATE_FIRE_3;
        light.set(level, entity, getRoomIndex(), getJoint(7) * vec3(0.0f, 340.0f, 64.0f), FIRE_LIGHT_COLOR * ((fire ? 0.9f : 0.5f) + randf() * 0.1f), fire ? 2944.0f : 1920.0f);
    }
};

// the blowpipe warrior of the South Pacific (BlowpipeControl): keeps his distance for his poison darts, hits with the pipe
// close up and backs off from Lara once she is full of his poison
#define BLOWPIPE_HP         28.0f
#define BLOWPIPE_CLOSE      0x40000     // half a block, squared
#define BLOWPIPE_DAMAGE     100.0f
#define BLOWPIPE_SHOT_FRAME 15

struct TribesmanDart : CreatureTR3 {

    enum { ANIM_DEATH = 20, ANIM_DEATH_UP = 21 };

    enum {
        STATE_WAIT   = 1,
        STATE_WALK   = 2,
        STATE_RUN    = 3,
        STATE_SHOOT  = 4,
        STATE_HIT    = 6,
        STATE_AIM    = 8,
        STATE_DEATH  = 9,
        STATE_CROUCH = 11,
    };

    bool struck;

    TribesmanDart(IGame *game, int entity) : CreatureTR3(game, entity, BLOWPIPE_HP, 102), struck(false) {
        setHuman(7, 14);
    }

    virtual int  deathState() { return STATE_DEATH; }
    virtual void die()        { setAnimation(state == STATE_WAIT || state == STATE_SHOOT ? ANIM_DEATH_UP : ANIM_DEATH); }

    virtual bool isViolent()  { return info.zone == info.enemyZone; }

    virtual Mood adjustMood(Mood newMood) {
        return (hitNow && newMood == MOOD_SLEEP && getLara()->getPoison() >= 256.0f) ? MOOD_ESCAPE : newMood;
    }

    void fireDart() {
        Basis hand  = getJoint(13);
        vec3 muzzle = hand * vec3(8.0f, 40.0f, -248.0f);
        vec3 dir    = hand * vec3(8.0f, 40.0f, -496.0f) - muzzle;
        Controller *dart = game->addEntity(TR::Entity::DART, getRoomIndex(), muzzle, atan2f(dir.x, dir.z));
        if (dart)
            dart->angle.x = atan2f(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z));
        for (int i = 0; i < 2; i++)
            puffs.add(hand * vec3(8.0f, 40.0f, -152.0f), vec3(randf() - 0.5f, -0.5f, randf() - 0.5f) * 8.0f, vec3(48.0f), vec3(24.0f), 32.0f, 96.0f, 16);
    }

    // the same on his feet and crouched, but for the poses they go to
    void wait(int laraAngle) {
        bool up = state == STATE_WAIT;
        if (up && info.ahead) {
            torsoX = info.xAngle / 2;
            torsoY = info.angle;
        }
        struck  = false;
        maxTurn = 364;
        if (aiBits & BIT_GUARD) {
            headY   = lookAround();
            torsoX  = torsoY = 0;
            maxTurn = 0;
            if (!(rnd() & 0xFF))
                goal = up ? STATE_CROUCH : STATE_WAIT;
        } else if (mood == MOOD_ESCAPE)
            goal = (isAimedAt() || !info.ahead || hitNow) ? STATE_RUN : STATE_WAIT;
        else if (info.bite && info.dist < BLOWPIPE_CLOSE)
            goal = up ? STATE_CROUCH : STATE_HIT;
        else if (info.bite && info.dist < TR3_MID)
            goal = STATE_WALK;
        else if (targetable())
            goal = up ? STATE_SHOOT : STATE_WAIT;
        else if (up && mood == MOOD_SLEEP) {
            if (rnd() < 512)
                goal = STATE_WALK;
        } else
            goal = (mood == MOOD_SLEEP && rnd() < 512) ? STATE_WALK : STATE_RUN;
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);

        if (info.ahead)
            headY = torsoY = info.angle / 2;

        if (hitNow || (isLaraFoe() && (info.dist < 1024.0f || seesLara(laraAngle, laraDist)) && fabsf(getLara()->pos.y - pos.y) < 2048.0f)) {
            alerted = true;
            Character::alertAllGuards(getEntity().type);
        }

        switch (state) {
            case STATE_WAIT   :
            case STATE_CROUCH :
                wait(laraAngle);
                break;

            case STATE_WALK :
                maxTurn = 1638;
                if (info.bite && info.dist < BLOWPIPE_CLOSE)
                    goal = STATE_CROUCH;
                else if (info.bite && info.dist < TR3_MID)
                    goal = STATE_WALK;
                else if (targetable())
                    goal = STATE_WAIT;
                else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (mood == MOOD_SLEEP)
                    goal = rnd() > 512 ? STATE_WALK : (rnd() > 512 ? STATE_CROUCH : STATE_WAIT);
                else if (info.dist > TR3_MID)
                    goal = STATE_RUN;
                break;

            case STATE_RUN :
                struck  = false;
                maxTurn = 1092;
                tiltY   = turned / 4;
                if (info.bite && info.dist < BLOWPIPE_CLOSE)
                    goal = STATE_CROUCH;
                else if (targetable())
                    goal = STATE_WAIT;
                if (aiBits & BIT_GUARD)
                    goal = STATE_CROUCH;
                else if (mood == MOOD_ESCAPE && !isAimedAt() && info.ahead)
                    goal = STATE_CROUCH;
                else if (mood == MOOD_SLEEP)
                    goal = STATE_WAIT;
                break;

            case STATE_SHOOT :
                aim();
                maxTurn = 0;
                faceEnemy(364);
                if (onFrame(BLOWPIPE_SHOT_FRAME))
                    fireDart();
                goal = STATE_WAIT;
                break;

            case STATE_AIM :
                goal = (!info.bite || info.dist > BLOWPIPE_CLOSE) ? STATE_CROUCH : STATE_HIT;
                break;

            case STATE_HIT :
                if (!struck)
                    struck = strike(0x2400, 13, vec3(0.0f, 0.0f, -200.0f), BLOWPIPE_DAMAGE, 5.0f);
                break;
        }

        if (mood == MOOD_SLEEP) // he takes his time then
            maxTurn = min(maxTurn, 364);
        headY -= torsoY;
    }
};

// The sentry gun of Nevada (autogun.cpp): the alarm of a laser or a shot at it wakes it up, it turns its gun to Lara and
// goes off again after a burst, but for the ones with a marker
struct GunTurret : CreatureTR3 {

    enum {
        STATE_FIRE  = 0,
        STATE_STILL = 1,
    };

    bool hasFired, left, exploded;

    GunTurret(IGame *game, int entity) : CreatureTR3(game, entity, 100.0f, 102), hasFired(false), left(false), exploded(false) {
        addJoint(1, AXIS_Y);
        addJoint(2, AXIS_X);
        setAnimation(STATE_STILL);
        flags.unused = 0; // asleep
    }

    virtual bool usesMarkers() { return false; }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        flags.unused = 1;
        CreatureTR3::hit(damage, enemy, hitType);
    }

    virtual void die() {
        if (exploded)
            return;
        exploded = true;
        game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), pos);
        game->playSound(TR::SND_EXPLOSION, pos, Sound::PAN);
        flags.invisible = true;
        light.off(level, entity);
        deactivate();
    }

    virtual void control() {
        maxTurn = 0;
        if (!flags.unused)
            return;

        if (state == STATE_FIRE) {
            if (!targetable())
                goal = STATE_STILL;
            else if (onFrame(0)) {
                hasFired = true;
                left     = !left;
                shoot(2, vec3(left ? 110.0f : -110.0f, -30.0f, -530.0f), 10.0f);
                game->playSound(SND_TR3_UZI_STOP, pos, Sound::PAN);
            }
        } else {
            if (hasFired) {
                if (aiBits == BIT_MODIFY)
                    goal = STATE_FIRE;
                else {
                    flags.unused = 0;
                    hasFired     = false;
                }
            } else if (targetable())
                goal = STATE_FIRE;
        }
    }

    virtual void updateJoints() {
        if (!flags.unused || health <= 0.0f)
            return;
        Joint &yaw = joints[0];
        yaw.value += clamp(info.angle - yaw.value, -1820, 1820);
        turnJoint(1, -info.xAngle);
        if (info.angle > 0x4000 || info.angle < -0x4000) { // the base turns around, the gun stays
            angle.y   = clampAngle(angle.y + PI);
            yaw.value = int16(yaw.value + 0x8000);
        }
    }

    virtual void updatePosition() {
        applyJoints();
    }
};

#endif
