#ifndef H_MUTANTS_TR3
#define H_MUTANTS_TR3

// the dogs and the creatures the meteorite made: the crawling mutants of the mines with their gas, the
// brutes, the wasps and the monsters of the City of Tinnos

#include "bosses_tr3.h"

#define TR3_CLAW_RANGE  0x1C6E39    // 1.33 blocks, squared

// a creature that turns its chest to its enemy by the axes X and Z of a mesh and its head by Y
struct MutantTR3 : BossTR3 {

    MutantTR3(IGame *game, int entity, float health, int radius, int chest, int head) : BossTR3(game, entity, health, radius, 0.0f) {
        addJoint(chest, AXIS_X);
        addJoint(chest, AXIS_Z);
        addJoint(head,  AXIS_Y);
    }

    virtual void updateJoints() {
        turnJoint(0, torsoX);
        turnJoint(1, torsoY);
        turnJoint(2, headY);
    }

    // silent, for the creatures that don't call out
    void alertKind() {
        alerted = true;
        Character::alertAllGuards(getEntity().type);
    }

    void watchLara() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);
        if (laraDist < TR3_NEAR || hitNow || seesLara(laraAngle, laraDist))
            alertKind();
    }
};

// the guard dogs of London and Nevada and the huskies of Antarctica (DogControl)
#define DOG_TR3_HP            16.0f
#define DOG_TR3_RUN_RANGE     0x240000    // 1.5 blocks, squared
#define DOG_TR3_BITE_RANGE    0x2C4E4     // 426 units, squared

struct DogTR3 : CreatureTR3 {

    enum {
        ANIM_STOP    = 8,
        ANIM_DEATH_1 = 20,
        ANIM_DEATH_2 = 21,
        ANIM_DEATH_3 = 22,
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_JUMP,
        STATE_STALK,
        STATE_LEAP,
        STATE_HOWL,
        STATE_SLEEP,
        STATE_CROUCH,
        STATE_TURN,
        STATE_DEATH,
        STATE_BITE,
    };

    int asleep;

    DogTR3(IGame *game, int entity) : CreatureTR3(game, entity, DOG_TR3_HP, 341, 300.0f), asleep(0) {
        addJoint(3, AXIS_Y);
        addJoint(3, AXIS_X);
        setAnimation(ANIM_STOP);
    }

    virtual int  deathState() { return STATE_DEATH; }

    virtual void die() {
        static const int anims[4] = { ANIM_DEATH_1, ANIM_DEATH_2, ANIM_DEATH_3, ANIM_DEATH_1 };
        setAnimation(anims[rnd() & 3]);
    }

    virtual void updateJoints() {
        turnJoint(0, headY);
        turnJoint(1, torsoX);
    }

    void bite(int mask, float damage) {
        if (info.bite)
            strike(mask, 3, vec3(0.0f, 0.0f, 100.0f), damage, 0.0f);
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);

        if (info.ahead) {
            headY  = info.angle;
            torsoX = info.xAngle;
        }

        if (hurtByLara || (laraDist < TR3_FAR && !(aiBits & BIT_MODIFY))) {
            alerted = true;
            Character::alertAllGuards(getEntity().type);
            aiBits &= ~BIT_MODIFY;
        }

        bool bored = mood == MOOD_SLEEP;
        int  r     = rnd();

        switch (state) {
            case STATE_NONE  :
            case STATE_SLEEP :
                headY = torsoX = 0;
                if (!bored && aiBits != BIT_MODIFY)
                    goal = STATE_STOP;
                else {
                    maxTurn = 0;
                    if (++asleep > 300 && r < 128)
                        goal = STATE_STOP;
                }
                break;

            case STATE_CROUCH :
                if (required) {
                    goal = required;
                    break;
                }
                // fall through
            case STATE_STOP :
                rest(bored, r);
                break;

            case STATE_WALK :
                maxTurn = 546;
                if (aiBits & BIT_PATROL)
                    goal = STATE_WALK;
                else
                    goal = (bored && r < 256) ? STATE_STOP : STATE_STALK;
                break;

            case STATE_RUN :
                maxTurn = 1092;
                if (mood == MOOD_ESCAPE) {
                    if (!isAimedAt() && info.ahead)
                        goal = STATE_CROUCH;
                } else if (bored)
                    goal = STATE_CROUCH;
                else if (info.bite && info.dist < TR3_NEAR)
                    goal = STATE_LEAP;
                else if (info.dist < DOG_TR3_RUN_RANGE) {
                    required = STATE_STALK;
                    goal     = STATE_CROUCH;
                }
                break;

            case STATE_STALK :
                maxTurn = 546;
                if (bored)
                    goal = STATE_CROUCH;
                else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (info.bite && info.dist < DOG_TR3_BITE_RANGE) {
                    goal     = STATE_BITE;
                    required = STATE_STALK;
                } else if (info.dist > DOG_TR3_RUN_RANGE || hitNow)
                    goal = STATE_RUN;
                break;

            case STATE_LEAP :
                if (animation.frameIndex >= 4 && animation.frameIndex <= 14)
                    bite(0x6648, 50.0f);
                goal = STATE_RUN;
                break;

            case STATE_HOWL :
                headY = torsoX = 0;
                break;

            case STATE_BITE :
                if ((animation.frameIndex >= 9 && animation.frameIndex <= 12) || (animation.frameIndex >= 22 && animation.frameIndex <= 25))
                    bite(0x48, 12.0f);
                break;
        }

        if (bored)
            maxTurn /= 2;
    }

    void rest(bool bored, int r) {
        bool stop = state == STATE_STOP;
        maxTurn = 0;
        if (aiBits & BIT_GUARD) {
            headY = lookAround();
            if (!(rnd() & 0xFF))
                goal = stop ? STATE_CROUCH : STATE_STOP;
        } else if (!stop && r < 128)
            goal = STATE_STOP;
        else if (aiBits & BIT_PATROL)
            goal = stop ? STATE_WALK : STATE_STOP;
        else if (mood == MOOD_ESCAPE) {
            if (isAimedAt() || !info.ahead || hitNow) {
                required = STATE_RUN;
                goal     = STATE_CROUCH;
            } else
                goal = STATE_STOP;
        } else if (bored) {
            asleep  = 0;
            maxTurn = 182;
            if (r < 256 && (aiBits & BIT_MODIFY) && stop)
                goal = STATE_SLEEP;
            else if (r < 4096)
                goal = stop ? STATE_WALK : STATE_STOP;
            else if (!(r & 0x1F))
                goal = STATE_HOWL;
        } else {
            required = STATE_RUN;
            if (stop)
                goal = STATE_CROUCH;
        }
    }
};

// a man of the RX-Tech mines the meteorite changed: he crawls after Lara and breathes a poisonous gas (SealmuteControl)
#define CRAWLER_HP          50.0f
#define CRAWLER_FLAMED      80      // ticks in the fire of a flamethrower he can take

inline void breatheMutantGas(const Basis &mouth, Jet &jet, int speed, Puffs &puffs) {
    jet.gas = true;
    jet.breathe(mouth * vec3(0.0f, 48.0f, 140.0f), mouth * vec3(0.0f, 96.0f, 1120.0f), float(max(1, speed)), puffs);
}

struct CrawlerMutant : MutantTR3 {

    enum { ANIM_DEATH = 5 };

    enum {
        STATE_STOP,
        STATE_WALK,
        STATE_BREATHE,
        STATE_DEATH,
    };

    Jet jet;
    int power;
    int flamed;

    CrawlerMutant(IGame *game, int entity) : MutantTR3(game, entity, CRAWLER_HP, 204, 9, 10), power(0), flamed(0) {}

    virtual int    deathState()            { return STATE_DEATH; }
    virtual uint16 saveValue()             { return uint16(flamed); }
    virtual void   loadValue(uint16 value) { flamed = value; }
    virtual void   onFlamed()              { flamed++; }
    virtual bool   isViolent()             { return info.zone == info.enemyZone; }

    virtual Mood adjustMood(Mood newMood) {
        return (isLaraFoe() && getLara()->getPoison() >= 256.0f) ? MOOD_ESCAPE : newMood;
    }

    // the men with the flamethrowers hunt him, he goes for the nearest
    virtual Character* chooseFoe() {
        Character *best = getLara();
        float      dist = distTR3(best->pos - pos);
        for (Controller *c = Controller::first; c; c = c->next) {
            if (c->getEntity().type != TR::Entity::ENEMY_RX_TECH_FLAME_GUY || ((Character*)c)->health <= 0.0f)
                continue;
            float d = distTR3(c->pos - pos);
            if (d < dist) {
                best = (Character*)c;
                dist = d;
            }
        }
        return best;
    }

    void breathe(int speed) {
        breatheMutantGas(getJoint(10), jet, speed, puffs);
    }

    virtual void tick() {
        jet.step(game, this, puffs);
        if (flamed > CRAWLER_FLAMED && health > 0.0f)
            Enemy::hit(health);
    }

    virtual void control() {
        watchLara();

        bool can = targetable() && info.dist < TR3_MID;

        switch (state) {
            case STATE_STOP :
                maxTurn = 0;
                power   = 0;
                headY   = info.angle;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    goal  = STATE_STOP;
                } else if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_WALK;
                else if (can)
                    goal = STATE_BREATHE;
                else
                    goal = required ? required : STATE_WALK;
                break;

            case STATE_WALK :
                maxTurn = 546;
                if (info.ahead)
                    headY = info.angle;
                if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (can)
                    goal = STATE_STOP;
                break;

            case STATE_BREATHE :
                maxTurn = 0;
                faceEnemy(546);
                if (info.ahead) {
                    torsoX = info.xAngle;
                    torsoY = info.angle / 2;
                }
                if (animation.frameIndex >= 35 && animation.frameIndex <= 58) {
                    if (power < 24)
                        power += 3;
                    breathe(power < 24 ? power : (rnd() & 15) + 8);
                    if (foe && !isLaraFoe())
                        ((Enemy*)foe)->wound = true;
                }
                break;
        }
    }

    virtual void die() {
        setAnimation(ANIM_DEATH);
        power = 0;
    }

    virtual void dying() {
        int frame = animation.frameIndex;
        int end   = animation.framesCount - 2;
        if (flamed > CRAWLER_FLAMED) { // burnt
            if (frame >= end)
                return;
            for (int i = 9; i < 17; i++)
                if (rnd() & 1)
                    puffs.addFire(getJoint(i).pos, vec3((randf() - 0.5f) * 8.0f, -4.0f - randf() * 8.0f, (randf() - 0.5f) * 8.0f), 48.0f, 112.0f, 10 + (rand() & 7), -0.5f);
        } else if (frame >= 1 && frame <= end - 8) {
            int f = frame + 1;
            if (f > 24) {
                f = end - frame - 8;
                f = f > 24 ? (rnd() & 15) + 8 : max(1, f);
            }
            breathe(f);
        }
    }

    virtual void updateLight() {
        int left = animation.framesCount - 2 - animation.frameIndex;
        if (state == STATE_DEATH && flamed > CRAWLER_FLAMED && left > 0)
            light.set(level, entity, getRoomIndex(), pos, FIRE_LIGHT_COLOR * ((0.85f + randf() * 0.15f) * min(1.0f, min(animation.frameIndex, left) / 16.0f)), 3072.0f);
        else
            light.off(level, entity);
    }
};

// the goat like brute of the mines, he leaps, slashes and kicks (HybridControl)
#define BRUTE_HP            90.0f

struct BruteMutant : MutantTR3 {

    enum { ANIM_DEATH = 18 };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_LEAP_START,
        STATE_LEAP,
        STATE_LEAP_END,
        STATE_SLASH,
        STATE_KICK,
        STATE_RUN_SLASH,
        STATE_WALK_SLASH,
        STATE_DEATH,
    };

    bool struck;

    BruteMutant(IGame *game, int entity) : MutantTR3(game, entity, BRUTE_HP, 128, 1, 8), struck(false) {}

    virtual int  deathState() { return STATE_DEATH; }
    virtual void die()        { setAnimation(ANIM_DEATH); }

    void attack(int mask, int mesh, float damage) {
        maxTurn = 546;
        aim();
        if (!struck && strike(mask, mesh, vec3(19.0f, -13.0f, 3.0f), damage, 0.0f))
            struck = true;
        if (!info.bite || info.dist >= TR3_NEAR)
            goal = STATE_STOP;
        if (animation.frameIndex >= animation.framesCount - 2)
            struck = false;
    }

    virtual void control() {
        watchLara();

        switch (state) {
            case STATE_STOP :
                maxTurn = 0;
                struck  = false;
                headY   = info.angle;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    goal  = STATE_STOP;
                } else if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (mood == MOOD_ESCAPE)
                    goal = (isAimedAt() || !info.ahead) ? STATE_RUN : STATE_STOP;
                else if (info.angle < 0x2000 && info.angle > -0x2000 && info.dist > TR3_NEAR)
                    goal = STATE_LEAP_START;
                else if (info.bite && info.dist < TR3_NEAR) {
                    torsoX = info.xAngle;
                    torsoY = info.angle;
                    goal   = info.angle < 0 ? STATE_SLASH : STATE_KICK;
                } else if (required)
                    goal = required;
                else
                    goal = info.dist < TR3_MID ? STATE_WALK : STATE_RUN;
                break;

            case STATE_WALK :
                maxTurn = 546;
                if (info.ahead)
                    headY = info.angle;
                if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (info.bite && info.dist < TR3_CLAW_RANGE)
                    goal = STATE_WALK_SLASH;
                else if (mood == MOOD_ESCAPE || mood == MOOD_ATTACK)
                    goal = STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = 1092;
                if (info.ahead)
                    headY = info.angle;
                if ((aiBits & BIT_GUARD) || mood == MOOD_SLEEP || (mood == MOOD_ESCAPE && !isAimedAt() && info.ahead) || (struck && info.ahead))
                    goal = STATE_STOP;
                else if (info.bite && info.dist < TR3_MID)
                    goal = getLara()->animation.getSpeed() != 0.0f ? STATE_RUN_SLASH : STATE_STOP;
                else if (info.dist < TR3_MID)
                    goal = STATE_WALK;
                struck = false;
                break;

            case STATE_LEAP_START :
                maxTurn = 546;
                break;

            case STATE_LEAP     :
            case STATE_LEAP_END :
                maxTurn = 0;
                aim();
                strike(0x80, 7, vec3(19.0f, -13.0f, 3.0f), 20.0f, 0.0f);
                break;

            case STATE_SLASH      :
            case STATE_RUN_SLASH  :
            case STATE_WALK_SLASH : attack(0x80, 7, 100.0f); break;
            case STATE_KICK       : attack(0x800, 14, 80.0f); break;
        }
    }
};

// a monster of the City of Tinnos, it claws and spits balls of plasma, dead it blows up (ClawmuteControl)
#define MONSTER_HP          130.0f
#define MONSTER_BALL_DAMAGE 200.0f

struct TinnosMonster : MutantTR3 {

    enum { ANIM_DEATH = 20 };

    enum {
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_RUN_CLAW,
        STATE_WALK_CLAW_1,
        STATE_WALK_CLAW_2,
        STATE_SLASH_LEFT,
        STATE_SLASH_RIGHT,
        STATE_DEATH,
        STATE_CLAW,
        STATE_SPIT,
    };

    bool struck, spat;

    TinnosMonster(IGame *game, int entity) : MutantTR3(game, entity, MONSTER_HP, 256, 1, 8), struck(false), spat(false) {}

    virtual int    deathState()            { return STATE_DEATH; }
    virtual void   die()                   { setAnimation(ANIM_DEATH); }
    virtual uint16 saveValue()             { return spat; }
    virtual void   loadValue(uint16 value) { spat = value != 0; }
    virtual bool   isViolent()             { return info.zone == info.enemyZone; }
    virtual vec3   ballColor()             { return vec3(40.0f, 144.0f, 255.0f); }

    vec3 mouth() {
        return getJoint(13) * vec3(-32.0f, -16.0f, -192.0f);
    }

    bool wantsSpit() {
        return (info.dist > TR3_FAR && !spat && targetable()) || info.zone != info.enemyZone;
    }

    virtual void onBoltHit(Character *lara) {
        lara->hit(MONSTER_BALL_DAMAGE, this);
    }

    void spit() {
        vec3  from = mouth();
        float yaw, pitch;
        aimAt(from, getLara()->pos - vec3(0.0f, 256.0f, 0.0f), yaw, pitch);
        Ball *b = addBall(BALL_BOLT, from, angle.y);
        if (b)
            b->pitch = pitch;
    }

    virtual void control() {
        watchLara();

        switch (state) {
            case STATE_STOP :
                maxTurn = 0;
                struck  = false;
                headY   = info.angle;
                if (aiBits & BIT_GUARD) {
                    headY = lookAround();
                    goal  = STATE_STOP;
                } else if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (info.bite && info.dist < TR3_CLAW_RANGE) {
                    torsoX = info.xAngle;
                    torsoY = info.angle;
                    if (info.dist < TR3_NEAR)
                        goal = info.angle < 0 ? STATE_SLASH_LEFT : STATE_SLASH_RIGHT;
                    else
                        goal = STATE_CLAW;
                } else if (wantsSpit())
                    goal = STATE_SPIT;
                else if (mood == MOOD_SLEEP)
                    goal = STATE_WALK;
                else
                    goal = required ? required : STATE_RUN;
                break;

            case STATE_WALK :
                maxTurn = 546;
                if (info.ahead)
                    headY = info.angle;
                if (aiBits & BIT_PATROL) {
                    headY = 0;
                    goal  = STATE_WALK;
                } else if (info.bite && info.dist < TR3_CLAW_RANGE)
                    goal = info.angle < 0 ? STATE_WALK_CLAW_1 : STATE_WALK_CLAW_2;
                else if (wantsSpit())
                    goal = STATE_STOP;
                else if (mood == MOOD_ESCAPE || mood == MOOD_ATTACK)
                    goal = STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = 728;
                if (info.ahead)
                    headY = info.angle;
                if ((aiBits & BIT_GUARD) || mood == MOOD_SLEEP || (struck && info.ahead))
                    goal = STATE_STOP;
                else if (info.bite && info.dist < TR3_MID)
                    goal = getLara()->animation.getSpeed() != 0.0f ? STATE_RUN_CLAW : STATE_STOP;
                else if (wantsSpit()) {
                    maxTurn = 546;
                    goal    = STATE_STOP;
                }
                struck = false;
                break;

            case STATE_RUN_CLAW    :
            case STATE_WALK_CLAW_1 :
            case STATE_WALK_CLAW_2 :
            case STATE_SLASH_LEFT  :
            case STATE_SLASH_RIGHT :
            case STATE_CLAW        :
                aim();
                if (!struck && strike(0x90, 7, vec3(19.0f, -13.0f, 3.0f), 100.0f, 0.0f)) {
                    struck = true;
                    game->addEntity(TR::Entity::BLOOD, getRoomIndex(), getJoint(4) * vec3(19.0f, -13.0f, 3.0f));
                }
                spat = false;
                break;

            case STATE_SPIT :
                faceEnemy(546);
                if (info.ahead) {
                    torsoX = info.xAngle;
                    torsoY = info.angle / 2;
                }
                if (onFrame(0) && !(rnd() & 3))
                    spat = true;
                if (onFrame(28))
                    spit();
                else if (animation.frameIndex < 28)
                    puffs.add(mouth() + vec3(randf() - 0.5f, 0.0f, randf() - 0.5f) * 16.0f, vec3((randf() - 0.5f) * 2.0f, randf() + 1.0f, (randf() - 0.5f) * 2.0f),
                              vec3(48.0f, 64.0f, 255.0f), vec3(32.0f, 160.0f, 224.0f), 80.0f, 20.0f, 12, 1.0f);
                break;
        }
    }

    virtual void dying() {
        if (explodeMask || animation.frameIndex < animation.framesCount - 3)
            return;
        Controller::explode(0xFFFFFFFF, 0.0f);
        vec3 p = pos - vec3(0.0f, 512.0f, 0.0f);
        game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), p);
        burst(p, 24, 70.0f, 200.0f);
        game->playSound(TR::SND_EXPLOSION, pos, Sound::PAN);
    }

    virtual void deactivate(bool removeFromList = false) {
        if (!explodeMask) // the pieces fly on
            BossTR3::deactivate(removeFromList);
    }

    virtual void update() {
        bool blown = explodeMask != 0;
        BossTR3::update();
        if (blown && !explodeMask) {
            flags.invisible = true;
            deactivate(true);
        }
    }

    virtual void updateLight() {
        const Ball *ball = NULL;
        for (int i = 0; i < MAX_BOSS_BALLS; i++)
            if (balls[i].active && (!ball || balls[i].type == BALL_BOLT))
                ball = &balls[i];
        int f = min(animation.frameIndex, 44 - animation.frameIndex);
        if (state == STATE_SPIT && health > 0.0f && f > 0)
            light.set(level, entity, getRoomIndex(), mouth(), ballColor() * (min(f, 16) / (16.0f * 255.0f)), 3328.0f);
        else if (ball)
            light.set(level, entity, ball->room, ball->pos, ballColor() * (1.0f / 255.0f), ball->type == BALL_BOLT ? 3328.0f : 1792.0f);
        else
            light.off(level, entity);
    }
};

// a glowing wasp of the City of Tinnos, sits on the floor until Lara comes near (WingmuteControl)
#define WASP_HP             24.0f
#define WASP_DAMAGE         50.0f
#define WASP_STING_RANGE    0x40000     // half a block, squared
#define WASP_LIFT_SPEED     (16.0f * 30.0f)

struct TinnosWasp : CreatureTR3 {

    enum {
        ANIM_FLY  = 0,
        ANIM_WAIT = 2,
        ANIM_FALL = 5,
    };

    enum {
        STATE_FLY,
        STATE_LAND,
        STATE_WAIT,
        STATE_TAKEOFF,
        STATE_STING,
        STATE_FALL,
        STATE_DEATH,
        STATE_MOVE,
    };

    bool  stung;
    float pulse;

    TinnosWasp(IGame *game, int entity) : CreatureTR3(game, entity, WASP_HP, 204), stung(false), pulse(randf() * 64.0f) {
        fly();
        setAnimation(ANIM_WAIT);
    }

    void fly() {
        flying     = true;
        stand      = STAND_AIR;
        stepHeight =  20 * 1024;
        dropHeight = -20 * 1024;
        updateZone();
    }

    // one that a nest sends out, alive once more
    void hatch(const vec3 &from, const vec3 &dir, int room) {
        Enemy::deactivate(true);
        pos       = from;
        angle     = dir;
        roomIndex = room;
        health    = WASP_HP;
        stung     = false;
        mood      = MOOD_SLEEP;
        targetBox = TR::NO_BOX;
        fly();
        setAnimation(ANIM_FLY);
        flags.active = TR::ACTIVE;
        activate();
    }

    virtual bool usesMarkers() { return false; }
    virtual int  deathState()  { return state == STATE_FALL ? STATE_FALL : STATE_DEATH; }

    virtual void setSaveData(const SaveEntity &data) {
        CreatureTR3::setSaveData(data);
        if (health <= 0.0f) {
            flying = false;
            stand  = state == STATE_DEATH ? STAND_GROUND : STAND_AIR;
        }
    }

    virtual void die() {
        setAnimation(ANIM_FALL);
        flying   = false;
        stand    = STAND_AIR;
        velocity = vec3(0.0f);
        angle.x  = 0.0f;
        updateZone();
    }

    virtual void dying() {
        if (state == STATE_FALL && stand == STAND_GROUND)
            goal = STATE_DEATH;
    }

    virtual void deactivate(bool removeFromList = false) {
        if (health > 0.0f || stand == STAND_GROUND) // it falls first
            CreatureTR3::deactivate(removeFromList);
    }

    virtual void control() {
        bool sent  = aiBits == BIT_MODIFY;
        bool close = info.ahead && info.dist < WASP_STING_RANGE;

        switch (state) {
            case STATE_FLY :
                stung   = false;
                maxTurn = 546;
                if (required)
                    goal = required;
                else if (hitNow || rnd() < 384 || sent)
                    goal = STATE_MOVE;
                else if (mood != MOOD_SLEEP && rnd() >= 128) {
                    if (close)
                        goal = STATE_STING;
                } else
                    goal = STATE_LAND;
                break;

            case STATE_WAIT :
                maxTurn = 182;
                if (hitNow || info.dist < TR3_FAR || hurtByLara || sent)
                    goal = STATE_TAKEOFF;
                break;

            case STATE_STING :
                maxTurn = 546;
                if (close)
                    goal = STATE_STING;
                else {
                    goal = STATE_FLY;
                    if (info.dist >= WASP_STING_RANGE)
                        required = STATE_MOVE;
                }
                if (!stung && strike(0x1000, 12, vec3(0.0f), WASP_DAMAGE, 0.0f))
                    stung = true;
                break;

            case STATE_MOVE :
                stung   = false;
                maxTurn = 546;
                if (required)
                    goal = required;
                else if ((mood != MOOD_SLEEP && rnd() >= 128) || hurtByLara || sent) {
                    if (close)
                        goal = STATE_STING;
                } else
                    goal = STATE_FLY;
                break;
        }
    }

    virtual void move() {
        if (health > 0.0f) {
            float y = pos.y;
            lift(flyHeight - pos.y, WASP_LIFT_SPEED);

            TR::Level::FloorInfo floor;
            getFloorInfo(getRoomIndex(), pos, floor);
            if (state == STATE_LAND)
                pos.y = min(floor.floor, pos.y + 51.0f * 30.0f * Core::deltaTime);
            else if (state == STATE_WAIT)
                pos.y = floor.floor;

            float speed = animation.getSpeed() * 30.0f * Core::deltaTime;
            float pitch = speed > 0.0f ? clamp(atan2f(y - pos.y, speed), -PI / 9.0f, PI / 9.0f) : 0.0f;
            float step  = PI / 180.0f * 30.0f * Core::deltaTime;
            angle.x += clamp(pitch - angle.x, -step, step);
        }
        CreatureTR3::move();
    }

    virtual void updateLight() {
        float ticks = Core::deltaTime * 30.0f;
        pulse += ticks;
        if (pulse >= 64.0f)
            pulse -= 64.0f;
        light.set(level, entity, getRoomIndex(), getJoint(10).pos, vec3(0.0f, fabsf(sinf(pulse * PI / 32.0f)), 0.0f), 2560.0f);
        if (randf() < ticks)
            puffs.add(getJoint(10).pos + vec3((randf() - 0.5f) * 16.0f, (randf() - 0.5f) * 16.0f, (randf() - 0.5f) * 128.0f), vec3(randf() - 0.5f, randf() - 0.5f, randf() - 0.5f) * 0.5f,
                      vec3(24.0f, 64.0f, 32.0f), vec3(60.0f, 240.0f, 120.0f), 32.0f, 16.0f, 8);
    }
};

// a nest of the City of Tinnos: it sends out the three wasps kept for all of them again and again while Lara is within 12
// blocks, the timer of its trigger is their number (FlyEmitterControl)
#define WASP_NEST_RANGE     12288.0f

struct WaspNest : Controller {
    float cooldown;

    WaspNest(IGame *game, int entity) : Controller(game, entity), cooldown(0.0f) {}

    TinnosWasp* getWasp() {
        int count = 0;
        for (int i = 0; i < level->entitiesBaseCount && count < 3; i++) {
            TinnosWasp *wasp = (TinnosWasp*)level->entities[i].controller;
            if (level->entities[i].type != TR::Entity::ENEMY_TINNOS_WASP || !wasp || !(wasp->aiBits & CreatureTR3::BIT_MODIFY))
                continue;
            count++;
            if (wasp->flags.state != TR::Entity::asActive)
                return wasp;
        }
        return NULL;
    }

    virtual void update() {
        if (flags.active != TR::ACTIVE || timer <= 0.0f)
            return;

        TinnosWasp *wasp = getWasp();
        vec3 d = game->getLara(pos)->pos - pos;
        if (!wasp || d.x * d.x + d.z * d.z > SQR(WASP_NEST_RANGE))
            return;

        if (cooldown > 0.0f) {
            cooldown -= Core::deltaTime;
            return;
        }
        cooldown = 255.0f / 30.0f;
        timer    = max(0.0f, timer - 1.0f);
        wasp->hatch(pos, angle, getRoomIndex());
    }
};

#endif
