#ifndef H_GYM_TR3
#define H_GYM_TR3

// Lara's home of Tomb Raider 3: the assault course with its clock and its targets, the race track, the voice that leads her
// through the exercises and Winston in his camouflage

#include "creature_tr3.h"

#define SND_TR3_TARGET_HIT      119
#define SND_TR3_TARGET_SMASH    120
#define SND_TR3_WINSTON_BRUSH   308
#define SND_TR3_WINSTON_CUPS    309
#define SND_TR3_WINSTON_HU      310
#define SND_TR3_WINSTON_TRAY    311

// a target of the assault course (TargetControl): it stands up for ten seconds, eight points of damage knock it over
#define TARGET_HP           8
#define TARGET_TIME         300
#define TARGET_FALL_FRONT   0x2A00
#define TARGET_FALL_BACK    0x3800

struct TargetTR3 : Enemy {

    enum { STATE_RISE, STATE_HIT_1, STATE_HIT_2, STATE_HIT_3 };

    float ticks;
    int   time;
    bool  over;         // falling over, knocked or too late
    bool  knocked;
    int   fall, bounces, lean;

    TargetTR3(IGame *game, int entity) : Enemy(game, entity, float(TARGET_HP), 102, 0.0f, 1.0f) {
        clear();
    }

    void clear() {
        health  = float(TARGET_HP);
        ticks   = 0.0f;
        time    = 0;
        over    = knocked = false;
        fall    = bounces = lean = 0;
        angle.x = 0.0f;
        timer   = 0.0f;
    }

    // back down for another go
    void reset() {
        deactivate(true);
        clear();
        flags.active    = 0;
        flags.once      = false;
        flags.invisible = false;
        onceSpent       = 0;
        animation.setAnim(0);
        updateLights(false);
    }

    virtual void setSaveData(const SaveEntity &data) {
        Enemy::setSaveData(data);
        clear();
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (over)
            return;
        game->playSound(SND_TR3_TARGET_HIT, pos, Sound::PAN);
        health -= damage; // no kill to count
        if (state == STATE_RISE && health < 6.0f) {
            health = 6.0f;
            animation.setState(STATE_HIT_1);
        } else if (state == STATE_HIT_1 && health < 4.0f) {
            health = 4.0f;
            animation.setAnim(2);
        } else if (state == STATE_HIT_2 && health < 2.0f) {
            health = 2.0f;
            animation.setAnim(3);
        } else if (state == STATE_HIT_3 && health <= 0.0f)
            topple(true);
        else
            health = max(health, 1.0f); // its animation goes on first
    }

    void topple(bool byLara) {
        over    = true;
        knocked = byLara;
        health  = 0.0f;
        fall    = byLara ? 1820 : 182;
        bounces = 0;
    }

    // it falls and bounces twice, true once it lies
    bool tick() {
        if (!over) {
            if (++time > TARGET_TIME)
                topple(false);
            return false;
        }

        int limit = knocked ? TARGET_FALL_BACK : TARGET_FALL_FRONT;
        lean += fall;
        fall += (knocked ? 728 : 91) >> bounces;
        if (lean <= limit)
            return false;
        lean = limit;
        if (bounces == 2)
            return true;
        if (!knocked)
            game->playSound(SND_TR3_TARGET_HIT, pos, Sound::PAN);
        else if (bounces == 1)
            game->playSound(SND_TR3_TARGET_SMASH, pos, Sound::PAN);
        fall = -fall >> 2;
        bounces++;
        return false;
    }

    virtual void update() {
        bool lies = false;
        ticks += Core::deltaTime * 30.0f;
        while (ticks >= 1.0f && !lies) {
            ticks -= 1.0f;
            lies = tick();
        }
        angle.x = (knocked ? lean : -lean) * TR3_ANGLE;
        updateAnimation(true);
        updateLights();
        if (lies)
            deactivate(true);
    }

    bool isDown() const { return over && knocked; }
};

// Winston in his camouflage and armour (WinstonControl): he follows her with his tray and holds it before him once she aims
// at him. Shots bring him down for a while, he gets up again
#define WINSTON_CAMO_HP     20.0f
#define WINSTON_CAMO_TURN   364
#define WINSTON_CAMO_DOWN   150     // ticks on the floor

struct WinstonCamo : CreatureTR3 {

    enum { ANIM_STOP = 2, ANIM_FALL = 16 };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_DEFEND_1,
        STATE_DEFEND_2,
        STATE_DEFEND_3,
        STATE_HIT_1,
        STATE_HIT_2,
        STATE_HIT_3,
        STATE_HIT_DOWN,
        STATE_FALL,
        STATE_GET_UP,
        STATE_BRUSH_OFF,
        STATE_LIE,
    };

    int  downTime;
    bool brush, startled;

    WinstonCamo(IGame *game, int entity) : CreatureTR3(game, entity, WINSTON_CAMO_HP, 102), downTime(0), brush(false), startled(false) {}

    virtual bool deflectsShot(Controller *attacker, TR::HitType hitType = TR::HIT_DEFAULT) {
        hit(1.0f, attacker, hitType);
        return true;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        wound  = true;
        health = max(0.0f, health - 1.0f);  // no kill to count
    }

    virtual int deathState() {
        return state == STATE_HIT_DOWN || state == STATE_FALL || state == STATE_GET_UP || state == STATE_LIE ? state : -1;
    }

    virtual void die() {
        setAnimation(ANIM_FALL);
        downTime = WINSTON_CAMO_DOWN;
    }

    virtual void dying() {
        maxTurn = 0;
        if (state == STATE_GET_UP) {
            health = 16.0f;
            brush  = brush || (rnd() & 1);
        } else if (--downTime < 0)
            goal = state == STATE_LIE ? STATE_GET_UP : STATE_LIE;
    }

    void defend(int hitState) {
        if (required)
            goal = required;
        if (hitNow)
            goal = hitState;
    }

    void meet() {
        if (info.ahead) {
            goal     = STATE_STOP;
            startled = false;
        } else if (!startled) {
            game->playSound(SND_TR3_WINSTON_HU, pos, Sound::PAN);
            game->playSound(SND_TR3_WINSTON_CUPS, pos, Sound::PAN);
            startled = true;
        }
    }

    // the one in his usual clothes is gone
    void change() {
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            Controller *c = (Controller*)level->entities[i].controller;
            if (level->entities[i].type != TR::Entity::ENEMY_WINSTON || !c || c->flags.invisible)
                continue;
            c->flags.invisible = true;
            c->deactivate(true);
        }
    }

    virtual void control() {
        change();
        bool aimed = isAimedAt();
        maxTurn = WINSTON_CAMO_TURN;

        switch (state) {
            case STATE_STOP :
                if (brush)
                    goal = STATE_BRUSH_OFF;
                else if (aimed)
                    goal = STATE_DEFEND_1;
                else if (info.dist > TR3_NEAR || !info.ahead)
                    goal = STATE_WALK;
                break;
            case STATE_WALK :
                if (aimed)
                    goal = STATE_STOP;
                else if (info.dist < TR3_NEAR)
                    meet();
                break;
            case STATE_DEFEND_1 :
                defend(STATE_HIT_1);
                if (!hitNow && !aimed)
                    goal = STATE_STOP;
                break;
            case STATE_DEFEND_2 :
                defend(STATE_HIT_2);
                break;
            case STATE_DEFEND_3 :
                defend(STATE_HIT_3);
                if (!hitNow && !aimed)
                    goal = STATE_DEFEND_1;
                break;
            case STATE_HIT_1 :
                required = (rnd() & 1) ? STATE_DEFEND_3 : STATE_DEFEND_2;
                break;
            case STATE_HIT_2 :
            case STATE_HIT_3 :
                required = STATE_DEFEND_1;
                break;
            case STATE_BRUSH_OFF :
                maxTurn = 0;
                brush   = false;
                break;
            default :
                maxTurn = 0; // on his way up
        }

        if (rnd() < 256)
            game->playSound(SND_TR3_WINSTON_CUPS, pos, Sound::PAN);
    }
};

// the clock of the assault course and of the race track, the penalties and the exercises
#define GYM_TARGETS         7
#define GYM_MAX_TIME        108009  // ticks, an hour
#define GYM_FAST_TIME       5400    // three minutes
#define TRACK_TR3_FAST      95

struct GymTR3 {

    enum {  // the effects of the floor
        EFFECT_RESET = 28,
        EFFECT_STOP,
        EFFECT_START,
        EFFECT_FINISH,
        EFFECT_PENALTY_SMALL = 33,
        EFFECT_LAP_START,
        EFFECT_LAP_STOP,
        EFFECT_LAP_FINISH,
        EFFECT_PENALTY_BIG,
        EFFECT_EXERCISE,
        EFFECT_EXERCISE_RESET = 57,
    };

    enum { DIGIT_COLON = 10, DIGIT_POINT, DIGIT_TARGET, DIGIT_SECONDS };

    int   time, penalties, targetPenalties, penaltyShow;    // ticks
    int   lap, bestLap, lapShow;
    int   exercise;
    float ticks;
    bool  active, visible, riding;
    bool  onPad, wasOnPad;

    GymTR3() : time(0), penalties(0), targetPenalties(0), penaltyShow(0), lap(0), bestLap(0), lapShow(0), exercise(0), ticks(0.0f),
        active(false), visible(false), riding(false), onPad(false), wasOnPad(false) {}

    static bool hasEffect(int effect) {
        return (effect >= EFFECT_RESET && effect <= EFFECT_FINISH) || (effect >= EFFECT_PENALTY_SMALL && effect <= EFFECT_EXERCISE_RESET);
    }

    static int countTargets(TR::Level *level, bool reset) {
        int count = 0;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type != TR::Entity::ASSAULT_TARGET || !e.controller)
                continue;
            TargetTR3 *target = (TargetTR3*)e.controller;
            if (reset)
                target->reset();
            if (!target->isDown())
                count++;
        }
        return count;
    }

    void begin() {
        time   = 0;
        ticks  = 0.0f;
        active = visible = true;
    }

    // once she steps on it, not all the time she stands there
    void penalty(int value) {
        if (active && !onPad && !wasOnPad) {
            penaltyShow = 120;
            penalties  += value;
        }
        onPad = true;
    }

    void setEffect(IGame *game, Character *lara, int effect) {
        // the tracks one after another, each has its place
        static const uint8 voices[] = { 108, 107, 115, 86, 118, 110, 82, 113, 114, 119, 98, 116, 117, 83, 109, 89, 96, 112, 90 };

        switch (effect) {
            case EFFECT_RESET :
                active = visible = false;
                penalties = targetPenalties = penaltyShow = 0;
                break;
            case EFFECT_STOP :
                active  = false;
                visible = true;
                break;
            case EFFECT_START :
                begin();
                penalties = targetPenalties = penaltyShow = 0;
                countTargets(game->getLevel(), true);
                break;
            case EFFECT_FINISH :
                if (!active)
                    break;
                penaltyShow     = 300;
                targetPenalties = 300 * countTargets(game->getLevel(), false);
                time            = min(time + targetPenalties + penalties, GYM_MAX_TIME);
                active          = false;
                if (time < GYM_FAST_TIME)
                    game->playTrack(TRACK_TR3_FAST);
                break;
            case EFFECT_PENALTY_SMALL :
                penalty(240);
                break;
            case EFFECT_PENALTY_BIG :
                penalty(900);
                break;
            case EFFECT_LAP_START :
                if (riding)
                    begin();
                break;
            case EFFECT_LAP_STOP :
                if (riding) {
                    active  = false;
                    visible = true;
                }
                break;
            case EFFECT_LAP_FINISH :
                if (riding && active) {
                    lap     = min(time, GYM_MAX_TIME);
                    lapShow = 300;
                    active  = false;
                    if (!bestLap || lap < bestLap)
                        bestLap = lap;
                }
                break;
            case EFFECT_EXERCISE_RESET :
                exercise = 0;
                break;
            default : {
                int index = effect - EFFECT_EXERCISE;
                if (index != exercise || (index == 17 && lara->stand != Character::STAND_ONWATER))
                    break;
                game->playTrack(voices[index]);
                exercise = (exercise + 1) % int(COUNT(voices));
            }
        }
    }

    void update(bool riding) {
        if (this->riding && !riding) { // off the quad bike
            time   = 0;
            active = visible = false;
        }
        this->riding = riding;
        wasOnPad = onPad;
        onPad    = false;

        ticks += Core::deltaTime * 30.0f;
        while (ticks >= 1.0f) {
            ticks -= 1.0f;
            if (active)      time = min(time + 1, GYM_MAX_TIME);
            if (penaltyShow) penaltyShow--;
            if (lapShow)     lapShow--;
        }
    }

    bool isShown() const {
        return visible || lapShow > 0;
    }

    static void draw(MeshBuilder *mesh, const TR::SpriteSequence &seq, float x, float y, const char *text, const Color32 &color) {
        for (; *text; text++) {
            int   glyph  = *text - '0';
            float before = -6.0f, after = 14.0f, shift = 0.0f;
            switch (*text) {
                case ' ' : x += 8.0f; continue;
                case ':' : glyph = DIGIT_COLON;   break;
                case '.' : glyph = DIGIT_POINT;   break;
                case 'T' : glyph = DIGIT_TARGET;  after = 16.0f; break;
                case 's' : glyph = DIGIT_SECONDS; shift = -4.0f; break;
                default  : before = 0.0f; after = 20.0f;
            }
            x += before;
            if (glyph >= 0 && glyph < seq.sCount)
                mesh->addDynSprite(seq.sStart + glyph, short3(int16(x + shift), int16(y), 0), false, false, color, color, true);
            x += after;
        }
    }

    static void formatTime(char *text, int ticks) {
        sprintf(text, "%d:%02d.%02d", ticks / 1800, ticks / 30 % 60, 334 * (ticks % 30) / 100);
    }

    static void formatPenalty(char *text, const char *prefix, int ticks) {
        sprintf(text, "%s%d:%02d s", prefix, ticks / 1800, ticks / 30 % 60);
    }

    void render(MeshBuilder *mesh, const TR::SpriteSequence &seq, float width) {
        const Color32 white(255, 255, 255, 255), red(255, 96, 64, 255), green(96, 255, 96, 255);
        float x = width * 0.5f;
        char  text[32];

        if (lapShow > 0) { // the lap and the best one
            formatTime(text, lap);
            draw(mesh, seq, x - 50.0f, 36.0f, text, white);
            formatTime(text, bestLap);
            draw(mesh, seq, x + 100.0f, 36.0f, text, green);
            return;
        }

        formatTime(text, time);
        draw(mesh, seq, x - 50.0f, 36.0f, text, white);
        if (penaltyShow <= 0)
            return;
        if (penalties) {
            formatPenalty(text, "", penalties);
            draw(mesh, seq, x - 175.0f, 36.0f, text, red);
        }
        if (targetPenalties) {
            formatPenalty(text, "T ", targetPenalties);
            draw(mesh, seq, x - 193.0f, penalties ? 64.0f : 36.0f, text, red);
        }
    }
};

#endif
