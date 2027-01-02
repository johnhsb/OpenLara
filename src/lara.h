#ifndef H_LARA
#define H_LARA
/*****************************************/
/*     Desine sperare qui hic intras     */
/*****************************************/
#include "character.h"
#include "objects.h"
#include "sprite.h"
#include "enemy.h"
#include "electric_fx.h"
#include "inventory.h"

// TODO: slide to slide in WALL
// TODO: static sounds in LEVEL3A
// TODO: fix enemy head rotation glitches

#define TURN_FAST           PI
#define TURN_FAST_BACK      PI * 3.0f / 4.0f
#define TURN_NORMAL         PI / 2.0f
#define TURN_SLOW           PI / 3.0f
#define TURN_JUMP           PI / 6.0f   // 1 degree a frame: LARA_TURN_RATE up to 546 less LARA_TURN_UNDO (364) of the original
#define TURN_WATER_FAST     (DEG2RAD * 150.0f)
#define TURN_WATER_SLOW     (DEG2RAD * 60.0f)
#define TURN_WALL_Y         (DEG2RAD * 150.0f)
#define TURN_WALL_X         (DEG2RAD * 60.0f)
#define TURN_WALL_X_CLAMP   (DEG2RAD * 35.0f)

#define LARA_TILT_SPEED     (DEG2RAD * 37.5f)
#define LARA_TILT_MAX       (DEG2RAD * 10.0f)


// start position for the first level loaded (set by the platform, e.g. from the command line)
static struct LaraStartPos {
    bool  set;
    int   room;
    vec3  pos;
    float angle;
    int   activate[8];   // entities to trigger once the level starts (for testing), -1 ends the list
    int   give[32];      // items to put into the inventory once the level starts (for testing), NONE ends the list
    int   giveCount[32]; // NAME:N of --give, the item is topped up to N (0: one pickup of it)
    float wait;          // seconds since the start, the entities are triggered a moment in (heard after the loading)
    bool  load;          // load the latest save at once instead of the title menu (for testing)
    bool  giveAll;       // --give=ALL: the keys, puzzle and quest items the level needs (for testing)
} laraStartPos = { false, 0, vec3(0.0f), 0.0f, { -1 }, { TR::Entity::NONE }, { 0 }, 0.0f, false, false };

// the names of the items --give takes and the F11 info writes: keys, puzzle and quest items, weapons, ammo,
// medikits and flares (any other item goes by its type number)
static const struct LaraItemName { const char *name; TR::Entity::Type type; } laraItemNames[] = {
    { "KEY_ITEM_1", TR::Entity::KEY_ITEM_1 }, { "KEY_ITEM_2", TR::Entity::KEY_ITEM_2 },
    { "KEY_ITEM_3", TR::Entity::KEY_ITEM_3 }, { "KEY_ITEM_4", TR::Entity::KEY_ITEM_4 },
    { "PUZZLE_1",   TR::Entity::PUZZLE_1   }, { "PUZZLE_2",   TR::Entity::PUZZLE_2   },
    { "PUZZLE_3",   TR::Entity::PUZZLE_3   }, { "PUZZLE_4",   TR::Entity::PUZZLE_4   },
    { "QUEST_ITEM_1", TR::Entity::QUEST_ITEM_1 }, { "QUEST_ITEM_2", TR::Entity::QUEST_ITEM_2 },
    { "LEADBAR",    TR::Entity::LEADBAR    },
// weapons with a clip of ammo (several names of one give more), the medikits and the flares
    { "SHOTGUN",     TR::Entity::SHOTGUN     }, { "MAGNUMS", TR::Entity::MAGNUMS }, { "UZIS", TR::Entity::UZIS },
    { "AUTOPISTOLS", TR::Entity::AUTOPISTOLS }, { "DESERT_EAGLE", TR::Entity::DESERT_EAGLE },
    { "HARPOON",     TR::Entity::HARPOON     }, { "M16",          TR::Entity::M16          },
    { "MP5",         TR::Entity::MP5         }, { "GRENADE",      TR::Entity::GRENADE      },
    { "ROCKET",      TR::Entity::ROCKET      },
    { "SHOTGUN_AMMO",     TR::Entity::AMMO_SHOTGUN     }, { "MAGNUMS_AMMO", TR::Entity::AMMO_MAGNUMS },
    { "UZIS_AMMO",        TR::Entity::AMMO_UZIS        }, { "AUTOPISTOLS_AMMO", TR::Entity::AMMO_AUTOPISTOLS },
    { "DESERT_EAGLE_AMMO",TR::Entity::AMMO_DESERT_EAGLE}, { "HARPOON_AMMO", TR::Entity::AMMO_HARPOON },
    { "M16_AMMO",         TR::Entity::AMMO_M16         }, { "MP5_AMMO",     TR::Entity::AMMO_MP5     },
    { "GRENADE_AMMO",     TR::Entity::AMMO_GRENADE     }, { "ROCKET_AMMO",  TR::Entity::AMMO_ROCKET  },
    { "MEDIKIT_SMALL", TR::Entity::MEDIKIT_SMALL }, { "MEDIKIT_BIG", TR::Entity::MEDIKIT_BIG },
    { "FLARES",      TR::Entity::FLARES      },
};

// the item of a name given for testing: a name of the list above or a type number
static TR::Entity::Type laraStartItem(const char *name) {
    for (int i = 0; i < COUNT(laraItemNames); i++)
        if (!strcmp(name, laraItemNames[i].name))
            return laraItemNames[i].type;
    int type = atoi(name);
    return type > 0 ? TR::Entity::Type(type) : TR::Entity::NONE;
}

// the name of an inventory item for --give (its type number when it has none)
static const char* laraItemName(TR::Entity::Type type, char *buf) {
    type = TR::Level::convToInv(type);
    for (int i = 0; i < COUNT(laraItemNames); i++)
        if (TR::Level::convToInv(laraItemNames[i].type) == type)
            return laraItemNames[i].name;
    sprintf(buf, "%d", int(TR::Level::convFromInv(type)));
    return buf;
}

// one name of --give: ALL (the items the level needs), a name or a type number, NAME:N tops the item up to N
// (in the units of the inventory: rounds of a weapon, clips of ammo, flares)
static void laraStartGive(const char *arg) {
    if (!strcmp(arg, "ALL")) {
        laraStartPos.giveAll = true;
        return;
    }
    int count = 0;
    while (count < COUNT(laraStartPos.give) - 1 && laraStartPos.give[count] != TR::Entity::NONE)
        count++;
    if (count >= COUNT(laraStartPos.give) - 1)
        return;

    char name[64];
    strncpy(name, arg, sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    int n = 0;
    char *sep = strchr(name, ':');
    if (sep) {
        *sep = 0;
        n = max(1, atoi(sep + 1));
    }

    TR::Entity::Type type = laraStartItem(name);
    if (type == TR::Entity::NONE) {
        LOG("! --give: unknown item %s\n", arg);
        return;
    }
    laraStartPos.give[count]      = type;
    laraStartPos.giveCount[count] = n;
    laraStartPos.give[count + 1]  = TR::Entity::NONE;
}

#define LARA_MAX_HEALTH     1000.0f
#define LARA_MAX_OXYGEN     60.0f

#define LARA_HANG_OFFSET    724
#define LARA_HEIGHT_JUMP    870.0f  // how tall she counts jumping straight up, LARA_HEIGHT on a jump forward (as in the original)
#define LARA_JUMP_CEILING   192     // the most a ceiling ahead may be below the top of her head, jumping up
#define LARA_HEAD_SPACE     384.0f  // the free space over it she needs to catch a ledge
#define LARA_HEIGHT         762
#define LARA_HEIGHT_WATER   400
#define LARA_HEIGHT_DUCK    400     // ducking and on all fours (TR3)
#define LARA_CRAWL_ASCENT   127
#define LARA_CRAWL_DESCENT  255
#define LARA_DASH_TIME      4.0f    // seconds of the sprint (120 frames of the original)
#define LARA_TURN_CRAWL     (DEG2RAD * 45.0f)
// TR3 swamp (the rules of the original): she wades at half the speed and sinks to the floor, with the head under
// (775 deep) the air runs out in 10 seconds and the mud hurts
#define LARA_SWAMP_SINK     2.0f    // per frame (1/30 s)
#define LARA_SWAMP_FALL_MIN 4.0f
#define LARA_SWAMP_HEAD     775.0f
#define LARA_SWAMP_AIR      6.0f    // times as fast as the air under the water (60 s)
#define LARA_SWAMP_DAMAGE   300.0f  // per second
#define LARA_POISON_MAX     256.0f  // TR3 poison cap (tomb3 control.cpp:252-259: max 256, 7.5 HP/s)
#define LARA_MAX_EXPOSURE   600.0f  // TR3 cold water exposure meter (tomb3 laramisc.cpp:731-796: 600 frames)
#define LARA_RUN_STEP       47.0f   // a frame of the run
#define LARA_RADIUS         100.0f
#define LARA_RADIUS_WATER   300.0f

// TR2+ climbable walls (ladders)
#define CLIMB_SHIFT         70      // max vertical correction of hands and feet
#define CLIMB_HANG          900     // min distance from hands to floor to hang on a ladder
#define CLIMB_HEIGHT        512
#define CLIMB_WIDTH_L       80
#define CLIMB_WIDTH_R       120
#define CLIMB_WALL_DEPTH    2       // probe depth into the wall
#define CLIMB_NO_HEIGHT     (TR::NO_FLOOR * 256)
#define CLIMB_LADDER_JUMP   -116.0f // up jump speed to reach a high ladder

// TR2+ weapons
#define SND_TR2_AUTOPISTOLS  21
#define SND_TR3_DESERT_EAGLE 121
#define SND_TR2_M16_FIRE     78
#define SND_TR2_M16_STOP     104
#define HARPOON_RELOAD      4       // harpoon gun reloads after this count of shots

// TR2 special animations of LARA_SPEC (their states, the levels have different sets of them)
#define LARA_EXTRA_PLUNGER  1
#define LARA_EXTRA_YETI     2       // a yeti beats her to death
#define LARA_EXTRA_SHARK    3       // a shark bites her to death
#define LARA_EXTRA_AIRLOCK  4
#define LARA_EXTRA_GONG     5       // she strikes the gong of the Ice Palace
#define LARA_EXTRA_START    8       // she gets up in the cell of the rig
#define LARA_EXTRA_START_HOUSE 9    // she comes home with the dagger of Xian and puts it away
#define LARA_EXTRA_DAGGER   7       // she pulls the dagger out of the dragon
#define LARA_EXTRA_GUARD    2       // a Xian spearman lifts her on his spear (the level's own animation under the yeti's number)
#define SND_TR3_ELECTRIC_LOOP       127
#define SND_TR3_ELECTRIC_CRACKLES   128

#define LARA_EXTRA_TRAIN    11
#define LARA_EXTRA_RAPIDS   12      // the rapids of Madubu Gorge drown her (an animation of the vehicle one)
#define LARA_RAPIDS_SINK    128.0f  // how deep she is in them, 384 in the original: the opaque surface would hide all of her here
#define LARA_EXTRA_END_HOUSE 10     // she goes to the shower when the last fight in her house is over

// the shower at the end of the game (frames of its animation, as in the original)
#define END_HOUSE_FRAME_START   1   // her gear comes off, the music starts
#define END_HOUSE_FRAME_SHOTGUN 316 // she grabs the shotgun
#define END_HOUSE_CINE_FRAME    428 // the cinematic of the level shows it from this frame on
#define TRACK_TR2_BATH          26

// the start of the last level in her house (frames of its animation, as in the original)
#define START_HOUSE_FRAME_BEGIN  1  // the dagger in her hand, the music starts
#define START_HOUSE_FRAME_DAGGER 401 // she puts it away at her hip, it goes to the inventory
#define TRACK_TR2_REVEAL_2       63

// frames of the TR2+ flare arm animations (hold, throw, draw, ignite and hold again)
#define FLARE_FRAME_HOLD    0
#define FLARE_FRAME_THROW   1
#define FLARE_FRAME_RELEASE 21
#define FLARE_FRAME_DRAW    33
#define FLARE_FRAME_GOT_IT  46
#define FLARE_FRAME_IGNITE  72
#define FLARE_FRAME_HOLD2   95
#define FLARE_FRAME_END     110

#define LARA_WATER_ACCEL    2.0f
#define LARA_SURF_SPEED     15.0f
#define LARA_SWIM_SPEED     50.0f
#define LARA_SWIM_FRICTION  1.0f

#define LARA_WADE_DEPTH     384.0f
#define LARA_WADE_MAX_DEPTH 730.0f
#define LARA_SURF_HEIGHT    700.0f  // the height the original takes for Lara on the surface
#define LARA_SURF_FLOOR     316.0f  // a floor less deep under the surface stops her swimming (700 - 384 in the original)
#define LARA_SWIM_MIN_DEPTH 512.0f

#define LARA_MIN_SPECULAR   0.03f
#define LARA_WET_SPECULAR   0.5f
#define LARA_WET_TIMER      (LARA_WET_SPECULAR / 16.0f)   // 4 sec

#define LARA_DAMAGE_TIME    (40.0f / 30.0f)

#define PICKUP_FRAME_GROUND     40
#define PICKUP_FRAME_UNDERWATER 18
#define PICKUP_FRAME_CROUCH     20  // TR3: of the pickup ducked (40 frames long) and on all fours
#define PICKUP_FRAME_FLARE      58  // she takes a flare lying on the floor into the hand
#define PICKUP_FRAME_FLARE_UW   20
#define PUZZLE_FRAME            80
#define KEY_FRAME               110

#define MAX_TRIGGER_ACTIONS 64

#define DESCENT_SPEED       2048.0f
#define TARGET_MAX_DIST     (8.0f * 1024.0f)

#define UNITS_PER_METER     445.0f

#define LARA_VIBRATE_HIT_TIME   0.2f

#define COLLIDE_MAX_RANGE   (1024.0f * 4.0f)

struct Lara : Character {

    // http://www.tombraiderforums.com/showthread.php?t=148859
    enum {
        ANIM_RUN                = 0,

        ANIM_STAND_LEFT         = 2,
        ANIM_STAND_RIGHT        = 3,

        ANIM_RUN_START          = 6,

        ANIM_STAND              = 11,

        ANIM_LANDING            = 24,   // a landing from a free fall
        ANIM_LANDING_STOP       = 82,   // a jump forward landing into a stop
        ANIM_LANDING_RUN        = 92,   // a jump forward landing into a run

        ANIM_CLIMB_JUMP         = 26,

        ANIM_FALL_HANG          = 28,

        ANIM_SMASH_JUMP         = 32,

        ANIM_FALL_FORTH         = 34,

        ANIM_BACK               = 41,
        ANIM_CLIMB_3            = 42,

        ANIM_CLIMB_2            = 50,

        ANIM_SMASH_RUN_LEFT     = 53,
        ANIM_SMASH_RUN_RIGHT    = 54,
        ANIM_RUN_ASCEND_LEFT    = 55,
        ANIM_RUN_ASCEND_RIGHT   = 56,
        ANIM_WALK_ASCEND_LEFT   = 57,
        ANIM_WALK_ASCEND_RIGHT  = 58,
        ANIM_WALK_DESCEND_RIGHT = 59,
        ANIM_WALK_DESCEND_LEFT  = 60,
        ANIM_BACK_DESCEND_LEFT  = 61,
        ANIM_BACK_DESCEND_RIGHT = 62,

        ANIM_SLIDE_FORTH        = 70,

        ANIM_FALL_BACK          = 93,

        ANIM_HANG               = 96,

        ANIM_STAND_NORMAL       = 103,

        ANIM_SLIDE_BACK         = 105,

        ANIM_UNDERWATER         = 108,

        ANIM_WATER_FALL         = 112,
        ANIM_TO_ONWATER         = 114,
        ANIM_ONWATER_SWIM_F     = 116,
        ANIM_ONWATER_SWIM_B     = 141,
        ANIM_ONWATER_SWIM_L     = 143,
        ANIM_ONWATER_SWIM_R     = 144,

        ANIM_TO_UNDERWATER      = 119,
        ANIM_HIT_FRONT          = 125,
        ANIM_HIT_BACK           = 126,
        ANIM_HIT_LEFT           = 127,
        ANIM_HIT_RIGHT          = 128,

        ANIM_DEATH_BOULDER      = 139,

        ANIM_STAND_ROLL_BEGIN   = 146,
        ANIM_STAND_ROLL_END     = 147,

        ANIM_DEATH_SPIKES       = 149,
        ANIM_HANG_SWING         = 150,

        ANIM_WADE_SWIM          = 176,
        ANIM_WADE               = 177,
        ANIM_WADE_RUN_LEFT      = 178,
        ANIM_WADE_RUN_RIGHT     = 179,
        ANIM_WADE_STAND         = 186,
        ANIM_WADE_ASCEND        = 190,
        ANIM_WATER_OUT          = 191,
        ANIM_SWIM_STAND         = 192,
        ANIM_SURF_STAND         = 193,

        ANIM_SWITCH_BIG_DOWN    = 195,
        ANIM_SWITCH_BIG_UP      = 196,
        ANIM_PUSH_BUTTON        = 197,

        ANIM_ROLL_WATER         = 203,
        ANIM_FLARE_PICKUP_UW    = 206,

    // TR2+
        ANIM_LADDER_UP          = 161,
        ANIM_LADDER_IDLE        = 164,
        ANIM_LADDER_DOWN        = 168,
        ANIM_LADDER_BACKFLIP    = 182,
        ANIM_LADDER_UP_HANG     = 187,
        ANIM_LADDER_DOWN_HANG   = 188,
        ANIM_ZIPLINE_GRAB       = 215,
        ANIM_ZIPLINE_FALL       = 217,
    // TR3
        ANIM_ZIPLINE_GRAB_TR3   = 214, // the zipline set lies one lower than in TR2 (grab, ride 215, fall 216)
        ANIM_ZIPLINE_FALL_TR3   = 216,
        ANIM_SWING_IN_TR3       = 150, // a slow swing in under a thin ledge, it ends in the monkey hang state (75) of anim 234
        ANIM_MONKEY_GRAB_TR3    = 233, // TR3: jump-up grab onto monkey bars, leads into 234
        ANIM_MONKEY_HANG_TR3    = 234,
        ANIM_CROUCH_PICKUP      = 291,
        ANIM_CRAWL_PICKUP       = 292,
        ANIM_CRAWL_TO_HANG_END  = 302, // TR3: a frame that loops, the code catches the ledge from it
        ANIM_DUCK               = 222,
        ANIM_ALL4S              = 263,
        ANIM_ALL4S2             = 264,
        ANIM_ALL4_TURN_LEFT     = 269,
        ANIM_ALL4_TURN_RIGHT    = 270,
    };

    // http://www.tombraiderforums.com/showthread.php?t=211681
    enum {
        STATE_WALK,
        STATE_RUN,
        STATE_STOP,
        STATE_FORWARD_JUMP,
        STATE_UNUSED_0,
        STATE_FAST_BACK,
        STATE_TURN_RIGHT,
        STATE_TURN_LEFT,
        STATE_DEATH,
        STATE_FALL,
        STATE_HANG,
        STATE_REACH,
        STATE_SPLAT,
        STATE_TREAD,
        STATE_FAST_TURN_14,
        STATE_COMPRESS,
        STATE_BACK,
        STATE_SWIM,
        STATE_GLIDE,
        STATE_HANG_UP,
        STATE_FAST_TURN,
        STATE_STEP_RIGHT,
        STATE_STEP_LEFT,
        STATE_ROLL_END,
        STATE_SLIDE,
        STATE_BACK_JUMP,
        STATE_RIGHT_JUMP,
        STATE_LEFT_JUMP,
        STATE_UP_JUMP,
        STATE_FALL_BACK,
        STATE_HANG_LEFT,
        STATE_HANG_RIGHT,
        STATE_SLIDE_BACK,
        STATE_SURF_TREAD,
        STATE_SURF_SWIM,
        STATE_DIVE,
        STATE_PUSH_BLOCK,
        STATE_PULL_BLOCK,
        STATE_PUSH_PULL_READY,
        STATE_PICK_UP,
        STATE_SWITCH_DOWN,
        STATE_SWITCH_UP,
        STATE_USE_KEY,
        STATE_USE_PUZZLE,
        STATE_UNDERWATER_DEATH,
        STATE_ROLL_START,
        STATE_SPECIAL,
        STATE_SURF_BACK,
        STATE_SURF_LEFT,
        STATE_SURF_RIGHT,
        STATE_MIDAS_USE,
        STATE_MIDAS_DEATH,
        STATE_SWAN_DIVE,
        STATE_FAST_DIVE,
        STATE_HANDSTAND,
        STATE_WATER_OUT,
        STATE_CLIMB_START,
        STATE_CLIMB_UP,
        STATE_CLIMB_LEFT,
        STATE_CLIMB_END,
        STATE_CLIMB_RIGHT,
        STATE_CLIMB_DOWN,
        STATE_UNUSED_1,
        STATE_UNUSED_2,
        STATE_UNUSED_3,
        STATE_WADE,
        STATE_ROLL_WATER,
        STATE_PICKUP_FLARE,
        STATE_ROLL_AIR,
        STATE_UNUSED_5,
        STATE_DEATH_SLIDE,
    // TR3
        STATE_DUCK,
        STATE_DUCK_ROLL,
        STATE_DASH,
        STATE_DASH_DIVE,
        STATE_MONKEY_HANG,
        STATE_MONKEY_SWING,
        STATE_MONKEY_LEFT,
        STATE_MONKEY_RIGHT,
        STATE_MONKEY_180,
        STATE_ALL4S,
        STATE_CRAWL,
        STATE_HANG_TURN_LEFT,
        STATE_HANG_TURN_RIGHT,
        STATE_ALL4_TURN_LEFT,
        STATE_ALL4_TURN_RIGHT,
        STATE_CRAWL_BACK,
        STATE_HANG_TO_DUCK,
        STATE_CRAWL_TO_HANG,

        STATE_MAX };

    #define LARA_RGUN_JOINT 10
    #define LARA_LGUN_JOINT 13
    #define LARA_RGUN_OFFSET vec3(-10, -50, 0)
    #define LARA_LGUN_OFFSET vec3( 10, -50, 0)

    enum {
        JOINT_HIPS = 0,
        JOINT_LEG_L1,
        JOINT_LEG_L2,
        JOINT_LEG_L3,
        JOINT_LEG_R1,
        JOINT_LEG_R2,
        JOINT_LEG_R3,
        JOINT_CHEST,
        JOINT_ARM_R1,
        JOINT_ARM_R2,
        JOINT_ARM_R3,
        JOINT_ARM_L1,
        JOINT_ARM_L2,
        JOINT_ARM_L3,
        JOINT_HEAD,
        JOINT_MAX
    };

    enum {
        JOINT_MASK_HIPS       = 1 << JOINT_HIPS,
        JOINT_MASK_LEG_L1     = 1 << JOINT_LEG_L1,
        JOINT_MASK_LEG_L2     = 1 << JOINT_LEG_L2,
        JOINT_MASK_LEG_L3     = 1 << JOINT_LEG_L3,
        JOINT_MASK_LEG_R1     = 1 << JOINT_LEG_R1,
        JOINT_MASK_LEG_R2     = 1 << JOINT_LEG_R2,
        JOINT_MASK_LEG_R3     = 1 << JOINT_LEG_R3,
        JOINT_MASK_CHEST      = 1 << JOINT_CHEST,
        JOINT_MASK_ARM_R1     = 1 << JOINT_ARM_R1,
        JOINT_MASK_ARM_R2     = 1 << JOINT_ARM_R2,
        JOINT_MASK_ARM_R3     = 1 << JOINT_ARM_R3,
        JOINT_MASK_ARM_L1     = 1 << JOINT_ARM_L1,
        JOINT_MASK_ARM_L2     = 1 << JOINT_ARM_L2,
        JOINT_MASK_ARM_L3     = 1 << JOINT_ARM_L3,
        JOINT_MASK_HEAD       = 1 << JOINT_HEAD,
        JOINT_MASK_ARM_L      = JOINT_MASK_ARM_L1 | JOINT_MASK_ARM_L2 | JOINT_MASK_ARM_L3,
        JOINT_MASK_ARM_R      = JOINT_MASK_ARM_R1 | JOINT_MASK_ARM_R2 | JOINT_MASK_ARM_R3,
        JOINT_MASK_LEG_L      = JOINT_MASK_LEG_L1 | JOINT_MASK_LEG_L2 | JOINT_MASK_LEG_L3,
        JOINT_MASK_LEG_R      = JOINT_MASK_LEG_R1 | JOINT_MASK_LEG_R2 | JOINT_MASK_LEG_R3,
        JOINT_MASK_UPPER      = JOINT_MASK_CHEST  | JOINT_MASK_ARM_L  | JOINT_MASK_ARM_R,       // without head
        JOINT_MASK_LOWER      = JOINT_MASK_HIPS   | JOINT_MASK_LEG_L  | JOINT_MASK_LEG_R,
        JOINT_MASK_BRAID      = JOINT_MASK_HEAD   | JOINT_MASK_CHEST  | JOINT_MASK_ARM_L1 | JOINT_MASK_ARM_L2 | JOINT_MASK_ARM_R1 | JOINT_MASK_ARM_R2,
    };

    struct Weapon {
        enum State { IS_HIDDEN, IS_ARMED, IS_FIRING };
        // TR2+ two-handed weapon animation states ("U" - while moving or underwater)
        enum RifleState { RIFLE_AIM, RIFLE_DRAW, RIFLE_RECOIL, RIFLE_UNDRAW, RIFLE_UNAIM, RIFLE_RELOAD, RIFLE_UAIM, RIFLE_UUNAIM, RIFLE_URECOIL, RIFLE_SURF_UNDRAW };
        struct Anim {
            enum Type { NONE, PREPARE, UNHOLSTER, HOLSTER, HOLD, AIM, FIRE };
        };
    };

    TR::Entity::Type wpnCurrent;
    TR::Entity::Type wpnNext;
    TR::Entity::Type wpnBack;   // two-handed weapon on the back
    Weapon::State    wpnState;
    int              wpnShots;
    int              wpnGoal;   // goal animation state of two-handed weapons
    bool             wpnReload;
    bool             wpnAuto;   // automatic fire is in progress
    bool             wpnFired;  // the shot of the current recoil cycle is done

// TR2+ flare in the left hand
    enum FlareState { FLARE_NONE, FLARE_DRAW, FLARE_HOLD, FLARE_THROW };

    int              flareState;
    float            flareFrame;
    float            flareAge;          // seconds of burning, < 0 - not lit yet
    bool             flareControl;      // the arm is animated by the flare animations
    bool             flarePending;      // light a flare as soon as the hands are free
    bool             flareThenWeapon;   // draw the weapon after the flare is thrown
    FlareLight       flareLight;
    Animation        flareAnim;
    FlareFlame       *flareFlame;

    struct Arm {
        Controller      *tracking;       // tracking target (main target)
        Controller      *target;         // target for shooting
        quat            rot, rotAbs;

        Weapon::Anim::Type anim;
        Animation          animation;

        Arm() : tracking(NULL), target(NULL) {}
    } arms[2];

    TR::Entity::Type  itemHolster;
    TR::Entity::Type  usedItem;
    int               pickupListCount;
    Controller        *pickupList[32];
    KeyHole           *keyHole;
    Zipline           *zipline;
    SpeedBoat         *boat;
    Snowmobile        *skidoo;
    Quadbike          *quad;
    BigGun            *bigGun;
    Kayak             *kayak;
    Ride              *ride;        // the mine cart or the propeller of TR3
    int                kayakSaved;  // the kayak of the save being read, its entity + 1
    const TR::Model   *animModel; // Lara's own animation model (LARA, not LARA_SKIN on TR3/TR4)
    float             skidooGunTime;
    DetonatorBox      *detonator;
    Switch            *airlock;     // the TR2 airlock Lara turns, till its trigger goes off
    bool              startAnim;    // the level starts with the special animation
    bool              extraAnim;   // playing one of the special animations (LARA_SPEC)
    int               extraState;  // the state it goes to, -1 once there
    Controller        *keyItem;
    Lightning         *lightning;
    ElectricFX        electricFX;   // the electricity that killed her (TR3)
    EffectLight       electricLight;
    Texture           *environment;
    vec2              rotFactor;

    float       oxygen;
    float       poison;      // TR3: poison intensity (0..LARA_POISON_MAX)
    float       exposure;    // TR3: cold water exposure meter (0..LARA_MAX_EXPOSURE)
    float       dash;        // TR3: time of the sprint left
    bool        keepDucked;  // TR3: no room to stand up
    bool        onMonkey;    // TR3: hanging from overhead monkey bars (as opposed to a thin ledge)
    float       swampFall;   // TR3: the speed she falls into the mud with, it dies away
    float       damageTime;
    float       hitTime;
    int         hitDir;
    bool        hitTouch;   // a creature pushes her, the sound of it comes once till they part
    vec3        collisionOffset;
    float       landRun;        // distance left of the run a jump forward lands into on a steep slope, she slides after it
    vec3        jumpVelocity;   // the speed of a jump stopped at a wall, the original keeps it and tests ledges with it
    vec3        flowVelocity;
    bool        flowActive;     // a current of TR3 holds her this frame
    float       statsDistDelta;

    Camera      *camera;

    float       hitTimer;

    bool        dozy;
    bool        canJump;
    bool        ladderJump;
    int         climbGoal;

    int32       networkInput;

#ifdef _DEBUG
    //uint16      *dbgBoxes;
    //int         dbgBoxesCount;
#endif
    struct Braid {
        Lara *lara;
        vec3 offset;

        Basis *basis;
        struct Joint {
            vec3 posPrev, pos;
            float length;
        } *joints;
        int jointsCount;
        float time;

        Braid(Lara *lara, const vec3 &offset) : lara(lara), offset(offset), time(0.0f) {
            TR::Level *level = lara->level;
            TR::Model *model = getModel();
            jointsCount = model->mCount + 1;
            joints      = new Joint[jointsCount];
            basis       = new Basis[jointsCount - 1];

            Basis basis = getBasis();
            basis.translate(offset);

            TR::Node *node = (int)model->node < level->nodesDataSize ? (TR::Node*)&level->nodesData[model->node] : NULL;
            for (int i = 0; i < jointsCount - 1; i++) {
                TR::Node &t = node[min(i, model->mCount - 2)];
                joints[i].posPrev = joints[i].pos = basis.pos;
                joints[i].length  = float(t.z);
                basis.translate(vec3(0.0f, 0.0f, -joints[i].length));
            }
            joints[jointsCount - 1].posPrev = joints[jointsCount - 1].pos = basis.pos;
            joints[jointsCount - 1].length  = 1.0f;
        }

        ~Braid() {
            delete[] joints;
            delete[] basis;
        }

        TR::Model* getModel() {
            return &lara->level->models[lara->level->extra.braid];
        }

        Basis getBasis() {
            return lara->getJoint(lara->jointHead);
        }

        vec3 getPos() {
            return getBasis() * offset;
        }

        void integrate() {
            float TIMESTEP = Core::deltaTime;
            float ACCEL    = 16.0f * GRAVITY * 30.0f * TIMESTEP * TIMESTEP;
            float DAMPING  = 1.5f;

            if (lara->stand == STAND_UNDERWATER) {
                ACCEL *= 0.5f;
                DAMPING = 4.0f;
            }

            DAMPING = 1.0f / (1.0f + DAMPING * TIMESTEP); // Pade approximation

            // it floats up to the surface of the water, or of the mud of a TR3 swamp she wades in
            float surface = lara->inSwamp() ? lara->getSwampLevel() : lara->waterLevel;

            for (int i = 1; i < jointsCount; i++) {
                Joint &j = joints[i];
                vec3 delta = j.pos - j.posPrev;
                delta = delta.normal() * (min(delta.length(), 2048.0f * Core::deltaTime) * DAMPING); // speed limit
                j.posPrev  = j.pos;
                j.pos     += delta;
                if ((lara->stand == STAND_WADE || lara->stand == STAND_ONWATER || lara->stand == STAND_UNDERWATER) && (j.pos.y > surface))
                    j.pos.y -= ACCEL;
                else
                    j.pos.y += ACCEL;
            }
        }

        void collide() {
            TR::Level *level = lara->level;
            const TR::Model *model = lara->getModel();

            TR::Level::FloorInfo info;
            lara->getFloorInfo(lara->getRoomIndex(), lara->getViewPoint(), info);

        // her head may lean into a wall sector (hanging at a ledge over a closed door), its floor is no floor
        // to rest the braid on, the braid would be pulled up there
            if (info.floor != float(TR::NO_FLOOR * 256)) {
                for (int j = 1; j < jointsCount; j++)
                    if (joints[j].pos.y > info.floor)
                        joints[j].pos.y = info.floor;
            }

            #define BRAID_RADIUS 0.0f

            lara->updateJoints();

            for (int i = 0; i < model->mCount; i++) {
                if (!(JOINT_MASK_BRAID & (1 << i))) continue;

                int offset = level->meshOffsets[model->mStart + i];
                TR::Mesh *mesh = (TR::Mesh*)&level->meshes[offset];

                vec3 center    = lara->joints[i] * mesh->center;
                float radiusSq = mesh->radius + BRAID_RADIUS;
                radiusSq *= radiusSq;

                for (int j = 1; j < jointsCount; j++) {
                    vec3 dir = joints[j].pos - center;
                    float len = dir.length2() + EPS;
                    if (len < radiusSq) {
                        len = sqrtf(len);
                        dir *= (mesh->radius + BRAID_RADIUS- len) / len;
                        joints[j].pos += dir * 0.9f;
                    }
                }
            }

            #undef BRAID_RADIUS
        }

        void solve() {
            for (int i = 0; i < jointsCount - 1; i++) {
                Joint &a = joints[i];
                Joint &b = joints[i + 1];

                vec3 dir = b.pos - a.pos;
                float len = dir.length() + EPS;
                dir *= 1.0f / len;

                float d = a.length - len;

                if (i > 0) {
                    dir *= d * (0.5f * 1.0f);
                    a.pos -= dir;
                    b.pos += dir;
                } else
                    b.pos += dir * (d * 1.0f);
            }
        }

        void update() {
            joints[0].pos = getPos();
            integrate(); // Verlet integration step
            collide();   // check collision with Lara's mesh
            for (int i = 0; i < jointsCount; i++) // solve connections (springs)
                solve();

            vec3 headDir = getBasis().rot * vec3(0.0f, 0.0f, -1.0f);

            for (int i = 0; i < jointsCount - 1; i++) {
                vec3 d = (joints[i + 1].pos - joints[i].pos).normal();
                vec3 r = d.cross(headDir).normal();
                vec3 u = d.cross(r).normal();

                mat4 m;
                m.up()     = vec4(u, 0.0f);
                m.dir()    = vec4(d, 0.0f);
                m.right()  = vec4(r, 0.0f);
                m.offset() = vec4(0.0f, 0.0f, 0.0f, 1.0f);

                basis[i].identity();
                basis[i].translate(joints[i].pos);
                basis[i].rotate(m.getRot());
            }
        }
        
        void render(MeshBuilder *mesh) {
            Core::setBasis(basis, jointsCount - 1);
            mesh->renderModel(lara->level->extra.braid);
        }

    } *braid[2];

    Lara(IGame *game, int entity) : Character(game, entity, LARA_MAX_HEALTH), wpnCurrent(TR::Entity::NONE), wpnNext(TR::Entity::NONE), wpnBack(TR::Entity::NONE), wpnShots(0), wpnGoal(0), wpnReload(false), wpnAuto(false), wpnFired(false) {
        camera = new Camera(game, this);

        braid[0] = braid[1] = NULL;

        zipline      = NULL;
        boat         = NULL;
        skidoo       = NULL;
        quad         = NULL;
        bigGun       = NULL;
        kayak        = NULL;
        ride         = NULL;
        kayakSaved   = 0;
        skidooGunTime = 0.0f;
        itemHolster  = TR::Entity::NONE;
        hitTimer     = 0.0f;

        flareState      = FLARE_NONE;
        flareFrame      = 0.0f;
        flareAge        = -1.0f;
        flareControl    = flarePending = flareThenWeapon = false;
        flareFlame      = NULL;
        if (level->extra.laraFlare > -1)
            flareAnim = Animation(level, &level->models[level->extra.laraFlare]);
        networkInput = -1;
        collisionOffset = jumpVelocity = vec3(0.0f);
        landRun = 0.0f;

        dozy    = false;
        canJump = true;
        ladderJump = false;
        climbGoal  = -1;

        animModel = animation.model;
        if (level->extra.laraSkin > -1)
            level->entities[entity].modelIndex = level->extra.laraSkin + 1;

        jointChest = level->isCutsceneLevel() ? 0 : JOINT_CHEST;
        jointHead  = JOINT_HEAD;
        rangeChest = vec4(-0.50f, 0.50f, -0.95f, 0.95f) * PI;
        rangeHead  = vec4(-0.30f, 0.30f, -0.55f, 0.55f) * PI;

        statsDistDelta = 0.0f;

        oxygen     = LARA_MAX_OXYGEN;
        poison     = 0.0f;
        exposure   = LARA_MAX_EXPOSURE;
        dash       = LARA_DASH_TIME;
        keepDucked = false;
        onMonkey   = false;
        swampFall  = 0.0f;
        hitDir     = -1;
        hitTouch   = false;
        flowActive = false;
        flowVelocity = vec3(0.0f);
        damageTime = LARA_DAMAGE_TIME;
        hitTime    = 0.0f;

        keyHole     = NULL;
        keyItem     = NULL;
        detonator   = NULL;
        airlock     = NULL;
        extraAnim   = false;
        extraState  = -1;
        startAnim   = level->id == TR::LVL_TR2_RIG || level->id == TR::LVL_TR2_HOUSE;
        lightning   = NULL;
        environment = NULL;
        stopElectric();

        flags.active = 1;
        initMeshOverrides();

        if (level->isHome()) {
            if (level->version & TR::VER_TR1)
                meshSwap(1, TR::MODEL_LARA_SPEC, JOINT_MASK_UPPER | JOINT_MASK_LOWER);
        } else {
            int *wpnAmmo = game->invCount(TR::Entity::PISTOLS);
            if (wpnAmmo && *wpnAmmo > 0)
                wpnSet(TR::Entity::PISTOLS);
        }

        for (int i = 0; i < 2; i++) {
            arms[i].rot       = quat(0, 0, 0, 1);
            arms[i].rotAbs    = quat(0, 0, 0, 1);
        }

        if (level->extra.braid > -1) {
            vec3 offset(0.0f);
            switch (level->version & TR::VER_VERSION) {
                case TR::VER_TR1 :
                    //braid[0] = new Braid(this, vec3(-4.0f, 24.0f, -48.0f)); // it's just ugly :)
                    break;
                case TR::VER_TR2 :
                case TR::VER_TR3 :
                    braid[0] = new Braid(this, vec3(0.0f, -23.0f, -55.0f));
                    break;
                case TR::VER_TR4 :
                    if (isYoung()) {
                        braid[0] = new Braid(this, vec3(-32.0f, -48.0f, -32.0f));
                        braid[1] = new Braid(this, vec3( 32.0f, -48.0f, -32.0f));
                    } else {
                        braid[0] = new Braid(this, vec3(0.0f, -23.0f, -32.0f));
                    }
                    break;
            }
        }

    // TR1
        //reset(14, vec3(40448, 3584, 60928), PI * 0.5f, STAND_ONWATER);  // gym (pool)
        //reset(0, vec3(74858, 3072, 20795), 0);           // level 1 (dart)
        //reset(14, vec3(20215, 6656, 52942), PI);         // level 1 (bridge)
        //reset(20, vec3(8952, 3840, 68071), PI);          // level 1 (crystal)
        //reset(26, vec3(24475, 6912, 83505), 90 * DEG2RAD);     // level 1 (switch timer)
        //reset(33, vec3(48229, 4608, 78420), 270 * DEG2RAD);     // level 1 (end)
        //reset(9, vec3(63008, 0, 37787), 0);              // level 2 (switch)
        //reset(15, vec3(70067, -256, 29104), -0.68f);     // level 2 (pool)
        //reset(5, vec3(55398, 0, 29246), -PI * 0.5f);     // level 2 (key hole)
        //reset(71, vec3(12473, -768, 30208), -PI * 0.5f); // level 2 (puzzle hole)
        //reset(26, vec3(71980, 1546, 19000), 270 * DEG2RAD);     // level 2 (underwater switch)
        //reset(61, vec3(27221, -1024, 29205), -PI * 0.5f); // level 2 (blade)
        //reset(43, vec3(31400, -2560, 25200), PI);        // level 2 (reach)
        //reset(16, vec3(60907, 0, 39642), PI * 3 / 2);    // level 2 (hang & climb)
        //reset(19, vec3(60843, 1024, 30557), PI);         // level 2 (block)
        //reset(1,  vec3(62630, -1280, 19633), 0);         // level 2 (dark medikit)
        //reset(7,  vec3(64108, -512, 16514), -PI * 0.5f); // level 2 (bat trigger)
        //reset(15, vec3(70082, -512, 26935), PI * 0.5f);  // level 2 (bear)
        //reset(63, vec3(31390, -2048, 33472), 0.0f);      // level 2 (trap floor)
        //reset(61, vec3(21987, -1024, 29144), PI * 3.0f * 0.5f); // level 2 (trap door)
        //reset(51, vec3(41015, 3584, 34494), -PI);        // level 3a (t-rex)
        //reset(5,  vec3(38643, -3072, 92370), PI * 0.5f); // level 3a (gears)
        //reset(43, vec3(64037, 6656, 48229), PI);         // level 3b (movingblock)
        //reset(27, vec3(72372, 8704, 46547), PI * 0.5f);  // level 3b (spikes)
        //reset(5, vec3(73394, 3840, 60758), 0);           // level 3b (scion)
        //reset(20, vec3(57724, 6656, 61941), 90 * DEG2RAD); // level 3b (boulder)
        //reset(18, vec3(34914, 11008, 41315), 90 * DEG2RAD); // level 4 (main hall)
        //reset(19, vec3(33368, 19968, 45643), 270 * DEG2RAD); // level 4 (damocles)
        //reset(24, vec3(45609, 18176, 41500), 90 * DEG2RAD); // level 4 (thor)
        //reset(19, vec3(41418, -3707, 58863), 270 * DEG2RAD);  // level 5 (triangle)
        //reset(21, vec3(24106, -4352, 52089), 0);              // level 6 (flame traps)
        //reset(73, vec3(73372, 122, 51687), PI * 0.5f);       // level 6 (midas hand)
        //reset(20, vec3(25088, -5120, 17593), PI);            // level 6 (puzzle slots)
        //reset(64, vec3(36839, -2560, 48769), 270 * DEG2RAD);  // level 6 (flipmap effect)
        //reset(99,  vec3(45562, -3328, 63366), 225 * DEG2RAD); // level 7a (flipmap)
        //reset(77,  vec3(36943, -4096, 62821), 270 * DEG2RAD); // level 7b (heavy trigger)
        //reset(90,  vec3(19438, 3840, 78341), 90 * DEG2RAD); // level 7b (statues)
        //reset(90,  vec3(29000, 3840 - 512, 78341), 90 * DEG2RAD); // level 7b (statues)
        //reset(57,  vec3(54844, -3328, 53145), 0);        // level 8b (bridge switch)
        //reset(12,  vec3(34236, -2415, 14974), 0);        // level 8b (sphinx)
        //reset(0,  vec3(40913, -1012, 42252), PI);        // level 8c
        //reset(56,  vec3(18541, 512, 52869), PI * 0.5f);        // level 8c
        //reset(30, vec3(69689, -8448, 34922), 330 * DEG2RAD);      // Level 10a (cabin)
        //reset(27, vec3(52631, -4352, 57893), 270 * DEG2RAD);      // Level 10a (TNT / Cowboy)
        //reset(57, vec3(71081, 5632, 73042), 0);                   // Level 10a (Skaterboy)
        //reset(68, vec3(52458, -9984, 93724), 270 * DEG2RAD);      // Level 10a (MrT)
        //reset(44, vec3(75803, -11008, 21097), 90 * DEG2RAD);      // Level 10a (boat)
        //reset(47, vec3(50546, -13056, 53783), 270 * DEG2RAD);     // Level 10b (trap door slope)
        //reset(59, vec3(42907, -13056, 63012), 270 * DEG2RAD);     // Level 10b (doppelganger)
        //reset(53, vec3(39617, -18385, 48950), 180 * DEG2RAD);     // Level 10b (centaur)
        //reset(50, vec3(52122, -18688, 47313), 150 * DEG2RAD);     // Level 10b (scion holder pickup)
        //reset(50, vec3(53703, -18688, 13769), PI);                // Level 10c (scion holder)
        //reset(19, vec3(35364, -512, 40199), PI * 0.5f);           // Level 10c (lava flow)
        //reset(9, vec3(69074, -14592, 25192), 0);                  // Level 10c (trap slam)
        //reset(21, vec3(47668, -10752, 32163), 0);                 // Level 10c (lava emitter)
        //reset(29, vec3(61586, -439, 51734), PI * 0.5f);           // Level 10c (precise falling)
        //reset(33, vec3(64641, 9578, 61861), 0);                   // Level 10c (Natla)
        //reset(10, vec3(90443, 11264 - 256, 114614), PI, STAND_ONWATER);   // villa mortal 2
    // TR2
        //reset(36, vec3(64190, 5632, 35743), 75 * DEG2RAD);   // WALL (wade)
        //reset(19, vec3(28353, 2560, 58587), 150 * DEG2RAD);  // ASSAULT (wade)

        //dbgBoxes = NULL;

        if (!level->isCutsceneLevel()) {
            if (getRoom().flags.water) {
                stand = STAND_UNDERWATER;
                animation.setAnim(ANIM_UNDERWATER);
            } else
                animation.setAnim(ANIM_STAND);
        }
    }

    virtual ~Lara() {
        delete camera;
        delete braid[0];
        delete braid[1];
        delete environment;
    }

    virtual void addPoison(float amount) {
        if ((level->version & TR::VER_TR3) && health > 0.0f && !dozy && amount > 0.0f) {
            poison = min(LARA_POISON_MAX, poison + amount);
            damageTime = LARA_DAMAGE_TIME;
        }
    }

    virtual void curePoison() {
        poison = 0.0f;
    }

    virtual bool hasWeaponDrawn() {
        return !emptyHands();
    }

    bool isYoung() {
        return level->id == TR::LVL_TR4_ANGKOR1 || level->id == TR::LVL_TR4_ANG_RACE;
    }

    // the zipline animations of the game: in TR3 she plays its grab (as long as the grab of the handle) and lets go
    // with its fall, the TR2 numbers there are its ride and the duck, she hung in the air till the handle moved
    int animZiplineGrab() const { return (level->version & TR::VER_TR3) ? ANIM_ZIPLINE_GRAB_TR3 : ANIM_ZIPLINE_GRAB; }
    int animZiplineFall() const { return (level->version & TR::VER_TR3) ? ANIM_ZIPLINE_FALL_TR3 : ANIM_ZIPLINE_FALL; }

    // TR3 monkey swing states (overhead climbable ceiling)
    bool isMonkeyState() const {
        return (level->version & TR::VER_TR3) &&
               (state == STATE_MONKEY_SWING || state == STATE_MONKEY_LEFT || state == STATE_MONKEY_RIGHT ||
                state == STATE_MONKEY_180 || state == STATE_HANG_TURN_LEFT || state == STATE_HANG_TURN_RIGHT);
    }

    bool inMonkey() const {
        return isMonkeyState() || (state == STATE_MONKEY_HANG && onMonkey && (level->version & TR::VER_TR3));
    }

    virtual bool isUnderCeiling() const { return inMonkey(); }

    // distance from Lara's feet to her hands in the monkey hang pose (from level frame data)
    float getMonkeyHangOffset() {
        if (animation.anims && animation.model && int(animation.model->animation) + ANIM_MONKEY_HANG_TR3 < level->animsCount) {
            TR::AnimFrame *f = animation.getFrame(animation.anims + ANIM_MONKEY_HANG_TR3, 0);
            if (f && f->box.min().y < -100.0f)
                return -f->box.min().y;
        }
        return 819.0f;
    }

    // TR3 swings in under a thin ledge into the monkey hang state, which hangs on the ledge like STATE_HANG
    // (the original's monkey idle runs the hang test while no monkey bars are above)
    bool isHangState() const {
        return state == STATE_HANG || state == STATE_HANG_LEFT || state == STATE_HANG_RIGHT
            || (state == STATE_MONKEY_HANG && !onMonkey && (level->version & TR::VER_TR3));
    }

    // TR3 Lara_TestHangSwingIn: a step ahead of where she caught the ledge the floor is below her feet (the ledge is
    // thin) and the ceiling leaves room for her legs to swing in under it
    bool testHangSwingIn(const vec3 &from) {
        vec3 p = from + getDir() * 256.0f;
        int16 room = getRoomIndex();
        level->getSector(room, p); // the room there at her feet (GetFloor of the original goes through portals)
        TR::Level::FloorInfo info;
        getFloorInfo(room, p, info);
        int y = int(from.y);
        int h = int(info.floor);
        int c = int(info.ceiling);
        return h - y > 0 && c - y < -400 && y - c - 819 > -72;
    }

    bool canSaveGame() {
        return health > 0.0f && !burn 
               && state != STATE_USE_KEY
               && state != STATE_USE_PUZZLE; // && (state == STATE_STOP || state == STATE_TREAD || state == STATE_SURF_TREAD);
    }

    TR::Entity::Type getItemHands() {
        return (wpnState == Weapon::IS_HIDDEN) ? TR::Entity::NONE : wpnCurrent;
    }

    TR::Entity::Type getItemBack() {
        TR::Entity::Type back = wpnBack;
        if (back == TR::Entity::NONE) {
            if      (game->invCount(TR::Entity::INV_SHOTGUN)) back = TR::Entity::SHOTGUN;
            else if (game->invCount(TR::Entity::INV_MP5))     back = TR::Entity::MP5;
            else if (game->invCount(TR::Entity::INV_ROCKET))  back = TR::Entity::ROCKET;
            else if (game->invCount(TR::Entity::INV_GRENADE)) back = TR::Entity::GRENADE;
            else if (game->invCount(TR::Entity::INV_HARPOON)) back = TR::Entity::HARPOON;
        }
        if (back != TR::Entity::NONE && (wpnCurrent != back || wpnState == Weapon::IS_HIDDEN))
            return back;
        return TR::Entity::NONE;
    }

    static bool isRifle(TR::Entity::Type wType) {
        return wType == TR::Entity::SHOTGUN || wType == TR::Entity::M16 || wType == TR::Entity::MP5 ||
               wType == TR::Entity::GRENADE || wType == TR::Entity::ROCKET || wType == TR::Entity::HARPOON;
    }

    bool wpnIsRifle() const {
        return isRifle(wpnCurrent);
    }

    // TR2+ two-handed weapons are driven by the state changes of their animations as in the original
    bool wpnUseStates() const {
        return wpnIsRifle() && !(level->version & TR::VER_TR1);
    }

    virtual bool inVehicle() const {
        return boat || skidoo || quad || bigGun || kayak || ride;
    }

    virtual bool inKayak() const {
        return kayak || ride;
    }

    virtual float getPoison() const {
        return poison;
    }

    virtual bool getSaveData(SaveEntity &data) {
        if (camera->cameraIndex != 0) // only player1 can be saved
            return false;

        Character::getSaveData(data);
        if (boat || skidoo || quad || bigGun || kayak || ride || extraAnim) { // the vehicle rides and the special animations aren't saved
            data.animIndex = ANIM_STAND;
            data.animFrame = 0;
        }
        data.extraSize = sizeof(data.extra.lara);
        data.extra.lara.velX        = velocity.x;
        data.extra.lara.velY        = velocity.y;
        data.extra.lara.velZ        = velocity.z;
        data.extra.lara.angleX      = angle.x;
        data.extra.lara.health      = health;
        data.extra.lara.oxygen      = oxygen;
        data.extra.lara.stamina     = 0.0f;
        data.extra.lara.poison      = poison;
        data.extra.lara.freeze      = exposure;
        data.extra.lara.stand       = uint16(stand + 1);
        data.extra.lara.itemWeapon  = wpnCurrent;
        data.extra.lara.itemHands   = getItemHands();
        data.extra.lara.itemBack    = getItemBack();
        data.extra.lara.itemHolster = itemHolster;
        data.extra.lara.spec.value  = 0;
        data.extra.lara.spec.burn   = burn;
        data.extra.lara.spec.wet    = specular > LARA_MIN_SPECULAR;
        if (kayak) { // the original keeps her in it, on foot she would drown in the rapids
            vec3 motion = kayak->getMotion();
            data.extra.lara.velX = motion.x;
            data.extra.lara.velY = motion.y;
            data.extra.lara.velZ = motion.z;
            data.extra.lara.spec.kayak = kayak->entity + 1;
        }
        if (ride)
            data.extra.lara.spec.kayak = ride->entity + 1;
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        // restore Lara's own model before Character::setSaveData applies data.animIndex,
        // otherwise a saved Model-0 anim index would index past the vehicle/extra model's anims
        bool restoreModel = extraAnim || boat || skidoo || quad || bigGun || kayak || ride;
        if (extraAnim) {
            extraAnim = false;
            detonator = NULL;
            airlock   = NULL;
        }
        if (boat) {
            boat->dismount();
            boat = NULL;
        }
        if (skidoo) {
            skidoo->dismount();
            skidoo = NULL;
        }
        if (quad) {
            quad->dismount();
            quad = NULL;
        }
        if (bigGun) {
            bigGun->dismount();
            bigGun = NULL;
        }
        if (kayak) {
            kayak->dismount();
            kayak = NULL;
        }
        if (ride) {
            ride->dismount();
            ride = NULL;
        }
        if (restoreModel)
            animation.setModel(animModel);

        Character::setSaveData(data);
        statsDistDelta = 0.0f;
        startAnim      = false;

        velocity = vec3(data.extra.lara.velX, data.extra.lara.velY, data.extra.lara.velZ);
        kayakSaved = (level->version & TR::VER_TR3) ? data.extra.lara.spec.kayak : 0;
        angle.x  = TR::angle(data.extra.lara.angleX);
        health   = data.extra.lara.health;
        oxygen   = data.extra.lara.oxygen;
        poison   = (level->version & TR::VER_TR3) ? clamp(data.extra.lara.poison, 0.0f, LARA_POISON_MAX) : 0.0f;
        exposure = (data.extra.lara.freeze > 0.0f) ? clamp(data.extra.lara.freeze, 0.0f, LARA_MAX_EXPOSURE) : LARA_MAX_EXPOSURE;
        updateZone(); // her box where she is, the creatures head there even before she moves

        // the zipline ride isn't saved, drop off it
        zipline  = NULL;
        onMonkey = false;
        if (state == STATE_DEATH_SLIDE || animation.index == animZiplineGrab()) {
            animation.setAnim(animZiplineFall());
            stand = STAND_AIR;
        }

        if (level->isHome()) return;

        layers[1].mask = layers[2].mask = layers[3].mask = 0;

        if (data.extra.lara.itemWeapon)
            wpnSet(TR::Entity::Type(data.extra.lara.itemWeapon));

        wpnCurrent  = TR::Entity::Type(data.extra.lara.itemWeapon);
        wpnBack     = TR::Entity::Type(data.extra.lara.itemBack);
        itemHolster = TR::Entity::Type(data.extra.lara.itemHolster);
        wpnState    = Weapon::IS_HIDDEN;

        if (data.extra.lara.itemHands && data.extra.lara.itemHands == data.extra.lara.itemWeapon)
            wpnDraw(true);

        if (itemHolster != TR::Entity::NONE)
            meshSwap(1, level->extra.weapons[itemHolster], JOINT_MASK_LEG_L1 | JOINT_MASK_LEG_R1);

        // in the water she takes back the way she was in it (the original keeps water_status): a wading Lara taken for a
        // swimming one stays in her standing animation, which leads to no swimming state, and cannot move any more
        if (getRoom().flags.water) {
            Stand saved = Stand(data.extra.lara.stand - 1);
            if (data.extra.lara.stand && (saved == STAND_WADE || saved == STAND_ONWATER || saved == STAND_UNDERWATER))
                stand = saved;
            else if (state == STATE_SURF_TREAD || state == STATE_SURF_SWIM || state == STATE_SURF_BACK || state == STATE_SURF_LEFT || state == STATE_SURF_RIGHT)
                stand = STAND_ONWATER;
            else if (isWadingOnFloor())
                stand = STAND_WADE; // a save made before the stand was kept: on her feet on the floor, not swimming
            else
                stand = STAND_UNDERWATER;
        } else
            stand = STAND_AIR;

        // restore TR3 overhead monkey swing hang if saved while on monkey bars
        if ((level->version & TR::VER_TR3) && (isMonkeyState() || state == STATE_MONKEY_HANG)) {
            TR::Level::FloorInfo info;
            int16 room = getRoomIndex();
            level->getSector(room, pos - vec3(0.0f, LARA_HEIGHT * 0.5f, 0.0f));
            getFloorInfo(room, pos, info);
            if (info.monkey && fabsf(pos.y - (info.ceiling + getMonkeyHangOffset())) < 128.0f) {
                onMonkey = true;
                stand    = STAND_HANG;
            }
        }
    }

    // the floor under her is a slope too steep to stand on (a big slope of the original)
    bool isFloorSteep() {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);
        return abs(info.slantX) > 2 || abs(info.slantZ) > 2;
    }

    // swimming she may be pushed aside to a place with a higher floor, over her. Collision lifts her onto one just over
    // her only, deeper under it she swam on down out of the level. As in the original (LaraSwimCollision) she is lifted
    // up to half the height she takes at her pitch, under a higher floor she goes back to where she was
    void keepOverFloor(const vec3 &opos) {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);
        float under = pos.y - info.floor;
        if (under <= 0.0f)
            return;

        float height = max(200.0f, 762.0f * fabsf(sinf(angle.x)));
        if (under <= height * 0.5f && info.floor - info.ceiling >= LARA_HEIGHT_WATER) {
            pos.y = info.floor - LARA_HEIGHT_WATER * 0.5f;
            collision.side = Collision::BOTTOM;
            return;
        }

        getFloorInfo(getRoomIndex(), opos, info);
        if (info.floor < opos.y)
            return; // under the floor already
        pos = opos;
        collision.side = Collision::FRONT;
    }

    // wading she slides down a steep slope as on dry land, once she is up on her feet. She may wade down one, the
    // original tests the slope in the collision of standing, turning and stepping but not of wading (TestLaraSlide)
    bool isWadeSlide() {
        if ((stand != STAND_WADE && stand != STAND_SLIDE) || health <= 0.0f)
            return false;
        switch (state) {
            case STATE_STOP       :
            case STATE_WALK       :
            case STATE_RUN        :
            case STATE_BACK       :
            case STATE_FAST_BACK  :
            case STATE_TURN_LEFT  :
            case STATE_TURN_RIGHT :
            case STATE_FAST_TURN  :
            case STATE_STEP_LEFT  :
            case STATE_STEP_RIGHT :
            case STATE_SLIDE      :
            case STATE_SLIDE_BACK :
                return isFloorSteep();
            default : ;
        }
        return false;
    }

    // on her feet on the floor of a water room in a state of no swimming
    bool isWadingOnFloor() {
        switch (state) {
            case STATE_TREAD :
            case STATE_SWIM  :
            case STATE_GLIDE :
            case STATE_DIVE  :
            case STATE_UNDERWATER_DEATH :
                return false;
            default : ;
        }
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);
        return fabsf(info.floor - pos.y) < 16.0f; // the save keeps whole units
    }

    int getRoomByPos(const vec3 &pos) {
        int x = int(pos.x),
            y = int(pos.y),
            z = int(pos.z);

        for (int i = 0; i < level->roomsCount; i++) {
            TR::Room &r = level->rooms[i];
            int mx = r.info.x + r.xSectors * 1024;
            int mz = r.info.z + r.zSectors * 1024;
            if (x >= r.info.x && x < mx && z >= r.info.z && z < mz && y >= r.info.yTop && y < r.info.yBottom)
                return i;
        }
        return TR::NO_ROOM;
    }

    void reset(int room, const vec3 &pos, float angle, Stand forceStand = STAND_GROUND) {
        statsDistDelta = 0.0f;

        visibleMask = 0xFFFFFFFF;
        health = LARA_MAX_HEALTH;
        oxygen = LARA_MAX_OXYGEN;
        poison = 0.0f;
        dash   = LARA_DASH_TIME;
        keepDucked = false;
        onMonkey   = false;
        dozy   = false;
        landRun    = 0.0f;
        climbGoal  = -1;
        ladderJump = false;

        // off a vehicle she rides (the fly cheat on the boat): it lets her go and she takes back her own model,
        // the model of the ride has none of her animations
        bool ownModel = extraAnim || boat || skidoo || quad || bigGun || kayak || ride;
        if (boat)
            boat->dismount();
        if (skidoo)
            skidoo->dismount();
        if (quad)
            quad->dismount();
        if (bigGun)
            bigGun->dismount();
        if (kayak)
            kayak->dismount();
        if (ride)
            ride->dismount();

        keyHole = NULL;
        keyItem = NULL;
        zipline = NULL;
        boat    = NULL;
        skidoo  = NULL;
        quad    = NULL;
        bigGun  = NULL;
        kayak   = NULL;
        ride    = NULL;
        detonator = NULL;
        airlock   = NULL;
        extraAnim = false;
        if (ownModel)
            animation.setModel(animModel);

        if (room == TR::NO_ROOM) {
            stand = STAND_AIR;
            room  = getRoomByPos(pos);
        }

        if (room == TR::NO_ROOM)
            return;

        if (level->rooms[room].flags.water) {
            stand = STAND_UNDERWATER;
            animation.setAnim(ANIM_UNDERWATER);
        } else {
            stand = STAND_GROUND;
            animation.setAnim(ANIM_STAND);
        }

        velocity = vec3(0.0f);

        roomIndex   = room;
        this->pos   = pos;
        this->angle = vec3(0.0f, angle, 0.0f);

        if (forceStand != STAND_GROUND) {
            stand = forceStand;
            switch (stand) {
                case STAND_ONWATER    : animation.setAnim(ANIM_TO_ONWATER); break;
                case STAND_UNDERWATER : animation.setAnim(ANIM_UNDERWATER); break;
                default               : ;
            }
        }

        updateZone();
        updateLights(false);

        camera->changeView(camera->firstPerson);
    }

    void wpnSet(TR::Entity::Type wType) {
        wpnCurrent = wType;
        wpnState   = Weapon::IS_FIRING;

        wpnReload = wpnAuto = false;

    // pistol-like weapons share the pistols animations (TR3 Desert Eagle has its own two-handed animations)
        int model = level->extra.weapons[(isRifle(wType) || wType == TR::Entity::DESERT_EAGLE) ? wType : TR::Entity::PISTOLS];
        if (model < 0)
            model = isRifle(wType) ? TR::MODEL_SHOTGUN : TR::MODEL_PISTOLS;
        arms[0].animation = arms[1].animation = Animation(level, &level->models[model]);

        wpnSetAnim(arms[0], Weapon::IS_HIDDEN, Weapon::Anim::NONE, 0.0f, 0.0f);
        wpnSetAnim(arms[1], Weapon::IS_HIDDEN, Weapon::Anim::NONE, 0.0f, 0.0f);
    }

    void wpnSetAnim(Arm &arm, Weapon::State wState, Weapon::Anim::Type wAnim, float wAnimTime, float wAnimDir, bool playing = true) {
        arm.animation.setAnim(wpnGetAnimIndex(wAnim), 0, wAnim == Weapon::Anim::FIRE);
        arm.animation.dir = playing ? wAnimDir : 0.0f;

        if (arm.anim != wAnim)
            arm.animation.frameIndex = 0xFFFF;

        arm.anim = wAnim;

        if (wAnimDir > 0.0f)
            arm.animation.time = wAnimTime;
        else
            if (wAnimDir < 0.0f)
                arm.animation.time = arm.animation.timeMax + wAnimTime;
        arm.animation.updateInfo();

        wpnSetState(wState);
    }

    float wpnGetDamage() {
        switch (wpnCurrent) {
            case TR::Entity::PISTOLS : return 1;
            case TR::Entity::SHOTGUN : return 3;
            case TR::Entity::MAGNUMS : return 2;
            case TR::Entity::UZIS    : return 1;
            case TR::Entity::AUTOPISTOLS  : return 2;
            case TR::Entity::DESERT_EAGLE : return 21;
            case TR::Entity::M16          : return 3;
            case TR::Entity::MP5          : return 4;
            case TR::Entity::HARPOON      : return (level->version & TR::VER_TR3) ? 6 : 4;
            case TR::Entity::GRENADE      : return (level->version & TR::VER_TR3) ? 20 : 30;
            case TR::Entity::ROCKET       : return 30;
            default : ;
        }
        return 0;
    }

    void wpnSetState(Weapon::State wState) {
        if (wpnState == wState || !layers) return;

        int mask = 0;
        switch (wpnCurrent) {
            case TR::Entity::PISTOLS :
            case TR::Entity::MAGNUMS :
            case TR::Entity::UZIS    :
            case TR::Entity::AUTOPISTOLS :
                switch (wState) {
                    case Weapon::IS_HIDDEN : mask = JOINT_MASK_LEG_L1 | JOINT_MASK_LEG_R1;              break;
                    case Weapon::IS_ARMED  : mask = JOINT_MASK_ARM_L3 | JOINT_MASK_ARM_R3;              break;
                    case Weapon::IS_FIRING : mask = JOINT_MASK_ARM_L3 | JOINT_MASK_ARM_R3 | JOINT_MASK_HEAD;  break;
                }
                break;
            case TR::Entity::DESERT_EAGLE :
                switch (wState) {
                    case Weapon::IS_HIDDEN : mask = JOINT_MASK_LEG_L1 | JOINT_MASK_LEG_R1;              break;
                    case Weapon::IS_ARMED  : mask = JOINT_MASK_ARM_R3;                                  break;
                    case Weapon::IS_FIRING : mask = JOINT_MASK_ARM_R3 | JOINT_MASK_HEAD;                break;
                }
                break;
            case TR::Entity::SHOTGUN :
            case TR::Entity::M16     :
            case TR::Entity::MP5     :
            case TR::Entity::GRENADE :
            case TR::Entity::ROCKET  :
            case TR::Entity::HARPOON :
                switch (wState) {
                    case Weapon::IS_HIDDEN : mask = JOINT_MASK_CHEST;                             break;
                    case Weapon::IS_ARMED  : mask = JOINT_MASK_ARM_L3 | JOINT_MASK_ARM_R3;              break;
                    case Weapon::IS_FIRING : mask = JOINT_MASK_ARM_L3 | JOINT_MASK_ARM_R3 | JOINT_MASK_HEAD;  break;
                }
                break;
            default : ;
        }

        if (wpnState == Weapon::IS_HIDDEN && wState == Weapon::IS_ARMED)  game->playSound(TR::SND_UNHOLSTER, pos, Sound::PAN);
        if (wpnState == Weapon::IS_ARMED  && wState == Weapon::IS_HIDDEN) game->playSound(TR::SND_HOLSTER,   pos, Sound::PAN);

    // swap layers
    // 0 - body (full)
    // 1 - legs (hands, legs)
    // 2 - shotgun (hands, chest)
    // 3 - angry (head)

        // swap weapon parts
        if (!wpnIsRifle()) {
            meshSwap(1, level->extra.weapons[wpnCurrent], mask);
            // have a two-handed weapon in inventory place it on the back if another weapon is in use
            wpnState = wState;
            TR::Entity::Type back = getItemBack();
            if (back != TR::Entity::NONE)
                meshSwap(2, level->extra.weapons[back], JOINT_MASK_CHEST);
            else
                layers[2].mask = 0;
            itemHolster = (wState == Weapon::IS_HIDDEN) ? wpnCurrent : TR::Entity::NONE;
        } else {
            if (wState == Weapon::IS_HIDDEN)
                wpnBack = wpnCurrent;
            meshSwap(2, level->extra.weapons[wpnCurrent], mask);
        }

        // mesh swap to angry Lara's head while firing (from uzis model)
        meshSwap(3, level->extra.weapons[TR::Entity::UZIS], (wState == Weapon::IS_FIRING) ? JOINT_MASK_HEAD : 0);

        wpnState = wState;
    }

    // TR3: her middle is in the mud of a swamp
    bool inSwamp() {
        return (level->version & TR::VER_TR3) && getRoom().flags.swamp && !dozy;
    }

    // the surface of the swamp over her
    float getSwampLevel() {
        int x = int(pos.x), z = int(pos.z);
        TR::Room *room = &level->rooms[getRoomIndex()];
        TR::Room::Sector *sector = room->getSector((x - room->info.x) / 1024, (z - room->info.z) / 1024);
        while (sector->roomAbove != TR::NO_ROOM && level->rooms[sector->roomAbove].flags.swamp) {
            room   = &level->rooms[sector->roomAbove];
            sector = room->getSector((x - room->info.x) / 1024, (z - room->info.z) / 1024);
        }
        return sector->ceiling * 256.0f;
    }

    // TR3: ducking or on all fours, she is 400 high
    bool isCrouchState() const {
        return state == STATE_DUCK || state == STATE_DUCK_ROLL || isCrawlState();
    }

    bool isCrawlState() const {
        return state == STATE_ALL4S || state == STATE_CRAWL || state == STATE_CRAWL_BACK ||
               state == STATE_ALL4_TURN_LEFT || state == STATE_ALL4_TURN_RIGHT;
    }

    bool emptyHands() {
        return wpnCurrent == TR::Entity::NONE || arms[0].anim == Weapon::Anim::NONE;
    }

    bool canLookAt() {
        return (stand != STAND_HANG)
               && state != STATE_REACH
               && state != STATE_PUSH_BLOCK
               && state != STATE_PULL_BLOCK
               && state != STATE_PUSH_PULL_READY
               && state != STATE_PICK_UP;
    }

    bool canDrawWeapon() {
        if (wpnCurrent == TR::Entity::NONE || inVehicle())
            return false;

        if (dozy) return true;

        if (wpnCurrent == TR::Entity::HARPOON && (stand == STAND_UNDERWATER || stand == STAND_ONWATER))
            return state != STATE_UNDERWATER_DEATH && state != STATE_DIVE && state != STATE_WATER_OUT && state != STATE_PICK_UP && state != STATE_SWITCH_DOWN && state != STATE_SWITCH_UP && state != STATE_USE_KEY && state != STATE_USE_PUZZLE;

        if ((level->version & TR::VER_TR3) && state == STATE_DUCK &&
            (wpnCurrent == TR::Entity::SHOTGUN || wpnCurrent == TR::Entity::MP5 ||
             wpnCurrent == TR::Entity::ROCKET || wpnCurrent == TR::Entity::GRENADE ||
             wpnCurrent == TR::Entity::HARPOON))
            return false; // tomb3 larafire.cpp:721-723: no two-handed weapons while ducking

        return    !zipline // both hands hold the handle
               && !extraAnim
               && animation.index != ANIM_CLIMB_3
               && animation.index != ANIM_CLIMB_2
               && state != STATE_DEATH
               && state != STATE_HANG
               && state != STATE_REACH
               && state != STATE_TREAD
               && state != STATE_SWIM
               && state != STATE_GLIDE
               && state != STATE_HANG_UP
               && state != STATE_FALL_BACK
               && state != STATE_HANG_LEFT
               && state != STATE_HANG_RIGHT
               && state != STATE_SURF_TREAD
               && state != STATE_SURF_SWIM
               && state != STATE_DIVE
               && state != STATE_PUSH_BLOCK
               && state != STATE_PULL_BLOCK
               && state != STATE_PUSH_PULL_READY
               && state != STATE_PICK_UP
               && state != STATE_SWITCH_DOWN
               && state != STATE_SWITCH_UP
               && state != STATE_USE_KEY
               && state != STATE_USE_PUZZLE
               && state != STATE_UNDERWATER_DEATH
               && state != STATE_SPECIAL
               && state != STATE_SURF_BACK
               && state != STATE_SURF_LEFT
               && state != STATE_SURF_RIGHT
               && state != STATE_HANDSTAND
               && state != STATE_WATER_OUT
               && !isCrawlState()
               && !inMonkey()
               && state != STATE_DUCK_ROLL
               && state != STATE_DASH_DIVE
               && state != STATE_HANG_TO_DUCK
               && state != STATE_CRAWL_TO_HANG;
    }

    bool canHitAnim() {
        return    state == STATE_WALK
               || state == STATE_RUN
               || state == STATE_STOP
               || state == STATE_FAST_BACK
               || state == STATE_TURN_RIGHT
               || state == STATE_TURN_LEFT
               || state == STATE_BACK
               || state == STATE_FAST_TURN
               || state == STATE_STEP_RIGHT
               || state == STATE_STEP_LEFT;
    }

    bool wpnReady() {
        return arms[0].anim != Weapon::Anim::PREPARE && arms[0].anim != Weapon::Anim::UNHOLSTER && arms[0].anim != Weapon::Anim::HOLSTER;
    }

    void wpnDraw(bool instant = false) {
        if (flareState != FLARE_NONE) {
            flareThrow();
            flareThenWeapon = true;
            return;
        }

        if (!canDrawWeapon()) return;

        if (wpnReady() && emptyHands()) {
            if (wpnUseStates()) {
                wpnRifleDraw(instant);
                return;
            }

            if (!wpnIsRifle()) {
                wpnSetAnim(arms[0], wpnState, instant ? Weapon::Anim::AIM : Weapon::Anim::PREPARE, 0.0f, 1.0f);
                wpnSetAnim(arms[1], wpnState, instant ? Weapon::Anim::AIM : Weapon::Anim::PREPARE, 0.0f, 1.0f);
            } else
                wpnSetAnim(arms[0], wpnState, instant ? Weapon::Anim::AIM : Weapon::Anim::UNHOLSTER, 0.0f, 1.0f);
        }
    }

    void wpnHide() {
        if (wpnReady() && !emptyHands()) {
            if (wpnUseStates()) {
                arms[0].anim = Weapon::Anim::HOLSTER; // the animation states will lead to undraw
                return;
            }

            if (!wpnIsRifle()) {
                wpnSetAnim(arms[0], wpnState, Weapon::Anim::UNHOLSTER, 0.0f, -1.0f);
                wpnSetAnim(arms[1], wpnState, Weapon::Anim::UNHOLSTER, 0.0f, -1.0f);
            } else
                wpnSetAnim(arms[0], wpnState, Weapon::Anim::HOLSTER, 0.0f, 1.0f);
        }
    }

    void wpnChange(TR::Entity::Type wType) {
        if (wpnCurrent == wType || level->isHome()) {
            if (emptyHands())
                wpnDraw();
            return;
        }
        wpnNext = wType;
        wpnHide();
    }

    int wpnGetAnimIndex(Weapon::Anim::Type wAnim) {
        if (wpnIsRifle()) {
            switch (wAnim) {
                case Weapon::Anim::PREPARE   : ASSERT(false); break;    // rifle has no prepare animation
                case Weapon::Anim::UNHOLSTER : return 1;
                case Weapon::Anim::HOLSTER   : return 3;
                case Weapon::Anim::HOLD      :
                case Weapon::Anim::AIM       : return 0;
                case Weapon::Anim::FIRE      : return 2;
                default : ;
            }
        } else
            switch (wAnim) {
                case Weapon::Anim::PREPARE   : return 1;
                case Weapon::Anim::UNHOLSTER : return 2;
                case Weapon::Anim::HOLSTER   : ASSERT(false); break;    // pistols has no holster animation (it's reversed unholster)
                case Weapon::Anim::HOLD      :
                case Weapon::Anim::AIM       : return 0;
                case Weapon::Anim::FIRE      : return 3;
                default : ;
            }
        return 0;
    }

    int wpnGetSound() {
        switch (wpnCurrent) {
            case TR::Entity::PISTOLS : return TR::SND_PISTOLS_SHOT;
            case TR::Entity::SHOTGUN : return TR::SND_SHOTGUN_SHOT;
            case TR::Entity::MAGNUMS : return TR::SND_MAGNUMS_SHOT;
            case TR::Entity::UZIS    : return TR::SND_UZIS_SHOT;
            case TR::Entity::AUTOPISTOLS  : return SND_TR2_AUTOPISTOLS;
            case TR::Entity::DESERT_EAGLE : return SND_TR3_DESERT_EAGLE;
            default                  : return TR::SND_NO;
        }
    }

    void wpnFire() {
        bool armShot[2] = { false, false };
        for (int i = 0; i < 2; i++) {
            Arm &arm = arms[i];
            if (arm.anim == Weapon::Anim::FIRE) {
                Animation &anim = arm.animation;
                //int realFrameIndex = int(arms[i].animation.time * 30.0f / anim->frameRate) % ((anim->frameEnd - anim->frameStart) / anim->frameRate + 1);
                if (anim.frameIndex != anim.framePrev) {
                    if (anim.frameIndex == 0) { //realFrameIndex < arms[i].animation.framePrev) {
                        if ((input & ACTION) && (!arm.tracking || arm.target))
                            armShot[i] = true;
                        else
                            wpnSetAnim(arm, Weapon::IS_ARMED, Weapon::Anim::AIM, 0.0f, -1.0f, arm.target == NULL);
                    }
                // shotgun reload sound
                    if (wpnCurrent == TR::Entity::SHOTGUN) {
                        if (anim.frameIndex == 10)
                            game->playSound(TR::SND_SHOTGUN_RELOAD, pos, Sound::PAN);
                    }
                }
            }
            arm.animation.framePrev = arm.animation.frameIndex;

            if (wpnCurrent == TR::Entity::SHOTGUN || wpnCurrent == TR::Entity::DESERT_EAGLE) break;
        }

        if (armShot[0] || armShot[1])
            doShot(armShot[0], armShot[1]);
    }

    void wpnOutOfAmmo() {
        game->playSound(TR::SND_EMPTY, pos, Sound::PAN);
        if (game->invCount(TR::Entity::PISTOLS)) // some TR2 levels take the pistols away
            wpnChange(TR::Entity::PISTOLS);
        else
            wpnHide();
    }

    void doShot(bool rightHand, bool leftHand) {
        int *wpnAmmo = game->invCount(wpnCurrent);

        if (wpnAmmo && *wpnAmmo != UNLIMITED_AMMO && *wpnAmmo <= 0) // check for no ammo
            wpnOutOfAmmo();

        bool singlePistol = wpnCurrent == TR::Entity::DESERT_EAGLE;
        int count = wpnCurrent == TR::Entity::SHOTGUN ? 6 : ((wpnIsRifle() || singlePistol) ? 1 : 2);
        float nearDist = 32.0f * 1024.0f;
        vec3  nearPos;
        int   shots = 0, hits = 0;

        for (int i = 0; i < count; i++) {
            int armIndex;
            if (wpnIsRifle()) {
                if (!rightHand) continue;
                armIndex = 0;
            } else {
                if (!(i ? leftHand : rightHand)) continue;
                armIndex = i;
            }
            Arm *arm = &arms[armIndex];

            if (wpnAmmo && *wpnAmmo != UNLIMITED_AMMO) {
                if (*wpnAmmo <= 0)
                    continue;
                if (!wpnIsRifle())
                    *wpnAmmo -= 1;
            }

            shots++;

            if (!wpnIsRifle())
                game->addMuzzleFlash(this, i ? LARA_LGUN_JOINT : LARA_RGUN_JOINT, i ? LARA_LGUN_OFFSET : LARA_RGUN_OFFSET, 1 + camera->cameraIndex);

        // TODO: use new trace code
            int joint = wpnIsRifle() ? 8 : (i ? 11 : 8);
            vec3 p = getJoint(joint).pos;
            vec3 d = (wpnUseStates() && !arm->target) ? getDir() : arm->rotAbs * vec3(0, 0, 1);
            vec3 t = p + d * (24.0f * 1024.0f) + ((vec3(randf(), randf(), randf()) * 2.0f) - vec3(1.0f)) * 1024.0f;

            int room;
            vec3 hit = trace(getRoomIndex(), p, t, room, false);

        // a window in the way stops the bullet and breaks, a bell rings and the bullet ricochets off it, the hanging
        // raptor carcass of TR3 falls down
            Controller *object = getShotHit(level, p, hit, hit, true);
            bool bell = object && object->getEntity().type == TR::Entity::BELL;
            if (bell)
                ((Bell*)object)->ring();

            if (object && (object->getEntity().type == TR::Entity::ENEMY_RAPTOR_HUNG || object->getEntity().type == TR::Entity::ELECTRIC_SWITCH)) {
                object->hit(wpnGetDamage(), this);
                hits++;
            } else if (object && !bell && object->getEntity().type != TR::Entity::WINDOW_2) { // the bullets ricochet off that one
                ((BreakableWindow*)object)->smash();
                hits++;
            } else if (!bell && arm->target && checkHit(arm->target, p, hit, hit)) {
                Character *target = (Character*)arm->target;
                hit -= d * 64.0f;
                if (target->deflectsShot(this)) {
                    if (!target->onDeflect(hit, wpnCurrent)) {
                        Sprite *spark = (Sprite*)game->addEntity(TR::Entity::RICOCHET, room, hit);
                        if (spark && (level->version & TR::VER_TR3))
                            spark->velocity = -d;
                    }
                    float dist = (hit - p).length();
                    if (dist < nearDist) {
                        nearPos  = hit;
                        nearDist = dist;
                    }
                } else {
                    hits++;
                    TR::Entity::Type type = arm->target->getEntity().type;
                    target->hit(wpnGetDamage(), this);
                    if (type != TR::Entity::SCION_TARGET && type != TR::Entity::ASSAULT_TARGET && type != TR::Entity::ENEMY_PUNA)
                        game->addEntity(TR::Entity::BLOOD, room, hit);
                }
            } else {
                hit -= d * 64.0f;
                Sprite *spark = (Sprite*)game->addEntity(TR::Entity::RICOCHET, room, hit);
                if (spark && (level->version & TR::VER_TR3))
                    spark->velocity = -d;

                float dist = (hit - p).length();
                if (dist < nearDist) {
                    nearPos  = hit;
                    nearDist = dist;
                }
            }
        }

        if (shots) {
            saveStats.ammoUsed += ((wpnIsRifle() || singlePistol) ? 1 : 2);

            if (!wpnUseStates()) // TR2+ rifles play their sounds by animation commands
                game->playSound(wpnGetSound(), pos, Sound::PAN);
            if (shots != hits)
                game->playSound(TR::SND_RICOCHET, nearPos, Sound::PAN);

             if (wpnAmmo && *wpnAmmo != UNLIMITED_AMMO && wpnIsRifle())
                *wpnAmmo -= 1;
        }
    }

    void updateWeapon() {
        if (level->isCutsceneLevel()) return;

        wpnStopLoopSounds();
        flareUpdate();

        if (wpnNext != TR::Entity::NONE && flareState != FLARE_NONE)
            flareThrow();

        if (wpnNext != TR::Entity::NONE && emptyHands() && flareState == FLARE_NONE) {
            wpnSet(wpnNext);
            wpnDraw();
            wpnNext = TR::Entity::NONE;
        }

    // apply weapon state changes
        if (input & WEAPON) {
            if (emptyHands())
                wpnDraw();
            else
                wpnHide();
        }

        if (!emptyHands() && wpnUseStates()) {
            wpnRifleUpdate();
            return;
        }

        if (!emptyHands()) {
            bool isRifle = wpnIsRifle();
            bool single  = isRifle || wpnCurrent == TR::Entity::DESERT_EAGLE;

            for (int i = 0; i < 2; i++) {
                Arm &arm = arms[i];

                if (arm.target || ((input & ACTION) && !arm.tracking)) {
                    if (arm.anim == Weapon::Anim::HOLD)
                        wpnSetAnim(arm, wpnState, Weapon::Anim::AIM, 0.0f, 1.0f);
                } else
                    if (arm.anim == Weapon::Anim::AIM)
                        arm.animation.dir = -1.0f;

                if (single) break;
            }

            for (int i = 0; i < 2; i++)
                arms[i].animation.update();

            if (isRifle)
                animateShotgun();
            else
                animatePistols();

            wpnFire(); // make a shot
        }
    }

    void animatePistols() {
        for (int i = 0; i < 2; i++) {
            Arm &arm = arms[i];

            if (!arm.animation.isEnded) {
                if (wpnCurrent == TR::Entity::DESERT_EAGLE) break;
                continue;
            }

            if (arm.animation.dir >= 0.0f)
                switch (arm.anim) {
                    case Weapon::Anim::PREPARE   : wpnSetAnim(arm, Weapon::IS_ARMED, Weapon::Anim::UNHOLSTER, arm.animation.time - arm.animation.timeMax, 1.0f); break;
                    case Weapon::Anim::UNHOLSTER : wpnSetAnim(arm, Weapon::IS_ARMED, Weapon::Anim::HOLD, 0.0f, 1.0f, false); break;
                    case Weapon::Anim::AIM       :
                    case Weapon::Anim::FIRE      :
                        if (input & ACTION)
                            wpnSetAnim(arm, Weapon::IS_FIRING, Weapon::Anim::FIRE, arm.animation.time - arm.animation.timeMax, wpnCurrent == TR::Entity::UZIS ? 2.0f : 1.0f);
                        else
                            wpnSetAnim(arm, Weapon::IS_ARMED, Weapon::Anim::AIM, 0.0f, -1.0f, false);
                        break;
                    default : ;
                };

            if (arm.animation.dir < 0.0f)
                switch (arm.anim) {
                    case Weapon::Anim::PREPARE   : wpnSetAnim(arm, Weapon::IS_HIDDEN, Weapon::Anim::NONE,    0.0f, 1.0f, false);    break;
                    case Weapon::Anim::UNHOLSTER : wpnSetAnim(arm, Weapon::IS_HIDDEN, Weapon::Anim::PREPARE, arm.animation.time, -1.0f);  break;
                    case Weapon::Anim::AIM       : wpnSetAnim(arm, Weapon::IS_ARMED,  Weapon::Anim::HOLD,    0.0f, 1.0f, false);    break;
                    default : ;
                };

            if (wpnCurrent == TR::Entity::DESERT_EAGLE) break;
        }
    }

    void animateShotgun() {
        Arm &arm = arms[0];
        if (arm.animation.dir >= 0.0f) {
            if (arm.animation.isEnded) {
                switch (arm.anim) {
                    case Weapon::Anim::UNHOLSTER : wpnSetAnim(arm, Weapon::IS_ARMED,  Weapon::Anim::HOLD, 0.0f, 1.0f, false); break;
                    case Weapon::Anim::HOLSTER   : wpnSetAnim(arm, Weapon::IS_HIDDEN, Weapon::Anim::NONE, 0.0f, 1.0f, false); break;
                    case Weapon::Anim::AIM       :
                    case Weapon::Anim::FIRE      :
                        if (input & ACTION)
                            wpnSetAnim(arm, Weapon::IS_FIRING, Weapon::Anim::FIRE, arm.animation.time - arm.animation.timeMax, 1.0f);
                        else
                            wpnSetAnim(arm, Weapon::IS_ARMED,  Weapon::Anim::AIM, 0.0f, -1.0f, false);
                        break;
                    default : ;
                }
            } else
                if (arm.animation.frameIndex != arm.animation.framePrev) {
                    float delta = arm.animation.time / arm.animation.timeMax;
                    switch (arm.anim) {
                        case Weapon::Anim::UNHOLSTER : if (delta >= 0.3f) wpnSetAnim(arm, Weapon::IS_ARMED,  arm.anim, arm.animation.time, 1.0f); break;
                        case Weapon::Anim::HOLSTER   : if (delta >= 0.7f) wpnSetAnim(arm, Weapon::IS_HIDDEN, arm.anim, arm.animation.time, 1.0f); break;
                        default : ;
                    }
                }
        } else
            if (arm.animation.isEnded && arm.anim == Weapon::Anim::AIM)
                wpnSetAnim(arm, Weapon::IS_ARMED, Weapon::Anim::HOLD, 0.0f, 1.0f, false);
    }

// TR2+ two-handed weapons
    int wpnRifleFindAnim(int rifleState) {
        Animation &a = arms[0].animation;
        for (int i = 0; i < 16 && a.model->animation + i < level->animsCount; i++)
            if (a.anims[i].state == rifleState)
                return i;
        return 0;
    }

    bool wpnRifleHasState(int rifleState) {
        Animation &a = arms[0].animation;
        TR::Animation *anim = a;
        for (int i = 0; i < anim->scCount; i++)
            if (level->states[anim->scOffset + i].state == rifleState)
                return true;
        return false;
    }

    bool wpnCanFireMoving() {
        return wpnCurrent == TR::Entity::M16 || wpnCurrent == TR::Entity::MP5 || wpnCurrent == TR::Entity::HARPOON;
    }

    // the weapon is held low for the shots while moving (M16/MP5) or swimming (harpoon)
    bool wpnRifleLow() {
        if (stand == STAND_UNDERWATER)
            return true;
        return (wpnCurrent == TR::Entity::M16 || wpnCurrent == TR::Entity::MP5) && (velocity.x != 0.0f || velocity.z != 0.0f);
    }

    void wpnRifleDraw(bool instant) {
        Arm &arm = arms[0];
        wpnGoal  = instant ? Weapon::RIFLE_AIM : Weapon::RIFLE_DRAW;
        wpnFired = wpnAuto = false;
        arm.animation.setAnim(wpnRifleFindAnim(wpnGoal));
        arm.anim = arms[1].anim = instant ? Weapon::Anim::HOLD : Weapon::Anim::UNHOLSTER;
        if (instant)
            wpnSetState(Weapon::IS_ARMED);
    }

    void wpnRifleStopAuto() {
        if (wpnAuto) {
            wpnAuto = false;
            Sound::stop(SND_TR2_M16_FIRE);
            game->playSound(SND_TR2_M16_STOP, pos, Sound::PAN);
        }
    }

    // TR2+ uzi and M16 shots are looped sounds, the original plays them only while the shooting goes on
    void wpnStopLoopSounds() {
        if (level->version & TR::VER_TR1)
            return;

        bool uzis = wpnCurrent == TR::Entity::UZIS && !emptyHands() && (arms[0].anim == Weapon::Anim::FIRE || arms[1].anim == Weapon::Anim::FIRE);
        if (!uzis)
            Sound::stop(TR::SND_UZIS_SHOT);

        if (wpnAuto && ((wpnCurrent != TR::Entity::M16 && wpnCurrent != TR::Entity::MP5) || emptyHands()))
            wpnRifleStopAuto();
        else if (!wpnAuto)
            Sound::stop(SND_TR2_M16_FIRE);
    }

    bool wpnRifleFire(bool low) {
        int *wpnAmmo = game->invCount(wpnCurrent);
        if (wpnAmmo && *wpnAmmo != UNLIMITED_AMMO && *wpnAmmo <= 0) {
            wpnOutOfAmmo();
            return false;
        }

        switch (wpnCurrent) {
            case TR::Entity::SHOTGUN :
                if (low) return false;
                doShot(true, false);
                break;
            case TR::Entity::M16 :
            case TR::Entity::MP5 :
                doShot(true, false);
                game->playSound(SND_TR2_M16_FIRE, pos, Sound::PAN);
                wpnAuto = true;
                break;
            case TR::Entity::GRENADE :
                if (low) return false;
                wpnFireProjectile(TR::Entity::GRENADE_BULLET);
                break;
            case TR::Entity::ROCKET :
                if (low) return false;
                wpnFireProjectile(TR::Entity::BULLET_ROCKET);
                break;
            case TR::Entity::HARPOON :
                wpnFireProjectile(TR::Entity::HARPOON_BULLET);
                wpnShots++;
                if (wpnShots % HARPOON_RELOAD == 0 && wpnAmmo && *wpnAmmo > 0)
                    wpnReload = true;
                break;
            default : return false;
        }
        return true;
    }

    void wpnFireProjectile(TR::Entity::Type type) {
        int *wpnAmmo = game->invCount(wpnCurrent);
        if (wpnAmmo && *wpnAmmo != UNLIMITED_AMMO) {
            if (*wpnAmmo <= 0) return;
            *wpnAmmo -= 1;
        }
        saveStats.ammoUsed++;

        Arm &arm = arms[0];
        vec3 dir = arm.rotAbs * vec3(0, 0, 1);
        if (!arm.target) // shoot straight ahead
            dir = getDir().normal();
        vec3 p = getJoint(JOINT_ARM_R3).pos + dir * 128.0f;

    // don't start inside the wall
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (p.y >= info.floor || p.y <= info.ceiling)
            p = vec3(pos.x, getJoint(JOINT_ARM_R3).pos.y, pos.z);

        Projectile *projectile = (Projectile*)game->addEntity(type, getRoomIndex(), p, 0);
        if (projectile)
            projectile->launch(this, dir, wpnGetDamage());
    }

    void wpnPlayAnimSounds(Animation &a) {
        TR::Animation *anim = a;
        int16 *ptr = &level->commands[anim->animCommand];
        for (int i = 0; i < anim->acCount; i++) {
            int cmd = *ptr++;
            switch (cmd) {
                case TR::ANIM_CMD_OFFSET : ptr += 3; break;
                case TR::ANIM_CMD_JUMP   : ptr += 2; break;
                case TR::ANIM_CMD_SOUND  :
                case TR::ANIM_CMD_EFFECT : {
                    int frame = (*ptr++) - anim->frameStart;
                    int sfx   = (*ptr++);
                    if (cmd != TR::ANIM_CMD_SOUND || !a.isFrameActive(frame))
                        break;
                    if ((sfx & 0x8000) && waterDepth <= 0.0f) break;
                    if ((sfx & 0x4000) && waterDepth > 0.0f)  break;
                    game->playSound(sfx & 0x3FFF, pos, Sound::PAN);
                    break;
                }
                default : ;
            }
        }
        a.framePrev = a.frameIndex;
    }

    void wpnRifleUpdate() {
        Arm &arm = arms[0];
        Animation &a = arm.animation;

        bool action = (input & ACTION) != 0;
        bool low    = wpnRifleLow();
        bool canAim = (action && !arm.tracking) || arm.target;

    // choose the goal state like the original game does
        if (arm.anim == Weapon::Anim::HOLSTER) {
            wpnRifleStopAuto();
            wpnGoal = (stand == STAND_ONWATER && wpnRifleHasState(Weapon::RIFLE_SURF_UNDRAW)) ? Weapon::RIFLE_SURF_UNDRAW : Weapon::RIFLE_UNDRAW;
        } else if (arm.anim == Weapon::Anim::UNHOLSTER) {
            if (stand == STAND_UNDERWATER)
                wpnGoal = Weapon::RIFLE_UAIM;
        } else {
            switch (a.state) {
                case Weapon::RIFLE_AIM :
                case Weapon::RIFLE_UAIM : {
                    bool isLow = a.state == Weapon::RIFLE_UAIM;
                    wpnRifleStopAuto();
                    if (wpnReload) {
                        wpnGoal   = Weapon::RIFLE_RELOAD;
                        wpnReload = false;
                    } else if (low != isLow)
                        wpnGoal = low ? Weapon::RIFLE_UAIM : Weapon::RIFLE_AIM;
                    else if (canAim)
                        wpnGoal = isLow ? Weapon::RIFLE_URECOIL : Weapon::RIFLE_RECOIL;
                    else
                        wpnGoal = isLow ? Weapon::RIFLE_UUNAIM : Weapon::RIFLE_UNAIM;
                    break;
                }
                case Weapon::RIFLE_RECOIL  :
                case Weapon::RIFLE_URECOIL : {
                    bool isLow = a.state == Weapon::RIFLE_URECOIL;
                    if (a.frameIndex == 0) {
                        if (!wpnFired) {
                            wpnGoal = isLow ? Weapon::RIFLE_UUNAIM : Weapon::RIFLE_UNAIM;
                            if (low == isLow && !wpnReload) {
                                if (action) {
                                    if ((!arm.tracking || arm.target) && wpnRifleFire(isLow)) {
                                        wpnGoal  = a.state;
                                        wpnFired = true;
                                    }
                                } else if (arm.target)
                                    wpnGoal = isLow ? Weapon::RIFLE_UAIM : Weapon::RIFLE_AIM;
                            }
                            if (wpnGoal != a.state)
                                wpnRifleStopAuto();
                        }
                    } else
                        wpnFired = false;
                    break;
                }
                case Weapon::RIFLE_RELOAD :
                    wpnGoal = low ? Weapon::RIFLE_UAIM : Weapon::RIFLE_AIM; // don't reload again after the reload animation
                    break;
                default : ;
            }
        }

        a.update();

    // weapon is fully hidden
        if (a.isEnded && (a.state == Weapon::RIFLE_UNDRAW || a.state == Weapon::RIFLE_SURF_UNDRAW)) {
            wpnSetState(Weapon::IS_HIDDEN);
            arm.anim = arms[1].anim = Weapon::Anim::NONE;
            arm.tracking = arm.target = NULL;
            return;
        }

        if (a.isEnded)
            a.playNext();
        a.setState(wpnGoal);
        wpnPlayAnimSounds(a);

    // the weapon is in hands from the middle of the draw animation and till the middle of the undraw animation
        int frame = a.frameIndex;
        switch (a.state) {
            case Weapon::RIFLE_DRAW :
                if (frame >= (wpnCurrent == TR::Entity::GRENADE ? 13 : 10))
                    wpnSetState(Weapon::IS_ARMED);
                break;
            case Weapon::RIFLE_UNDRAW      :
            case Weapon::RIFLE_SURF_UNDRAW :
                if (frame >= (wpnCurrent == TR::Entity::GRENADE ? 14 : 21))
                    wpnSetState(Weapon::IS_HIDDEN);
                break;
            case Weapon::RIFLE_RECOIL  :
            case Weapon::RIFLE_URECOIL :
                wpnSetState(action ? Weapon::IS_FIRING : Weapon::IS_ARMED);
                break;
            default :
                if (wpnState != Weapon::IS_HIDDEN)
                    wpnSetState(Weapon::IS_ARMED);
        }

    // drawn and ready to aim
        if (arm.anim == Weapon::Anim::UNHOLSTER && (a.state == Weapon::RIFLE_AIM || a.state == Weapon::RIFLE_UAIM)) {
            wpnSetState(Weapon::IS_ARMED);
            arm.anim = arms[1].anim = Weapon::Anim::HOLD;
        }
    }

    void updateOverrides() {
        // Copy all current animation joints
        for (int i = 0; i < JOINT_MAX; i++)
            animation.overrides[i] = animation.getJointRot(i);

        int overrideMask = 0;
        // head & chest
        overrideMask |= JOINT_MASK_CHEST | JOINT_MASK_HEAD;

        // update hit anim
        if (hitDir >= 0) {
            Animation hitAnim = Animation(level, animModel);
            switch (hitDir) {
                case 0 : hitAnim.setAnim(ANIM_HIT_FRONT, 0, false); break;
                case 1 : hitAnim.setAnim(ANIM_HIT_LEFT,  0, false); break;
                case 2 : hitAnim.setAnim(ANIM_HIT_BACK , 0, false); break;
                case 3 : hitAnim.setAnim(ANIM_HIT_RIGHT, 0, false); break;
            }
            hitTime = min(hitTime, hitAnim.timeMax - EPS);
            hitAnim.time = hitTime;
            hitAnim.updateInfo();
            
            overrideMask &= ~(JOINT_MASK_CHEST | JOINT_MASK_HEAD);
            int hitMask = (JOINT_MASK_UPPER | JOINT_MASK_LOWER | JOINT_MASK_HEAD) & ~overrideMask;
            int index    = 0;
            while (hitMask) {
                if (hitMask & 1)
                    animation.overrides[index] = hitAnim.getJointRot(index);
                index++;
                hitMask >>= 1;
            }

            hitTime += Core::deltaTime;
            overrideMask = JOINT_MASK_UPPER | JOINT_MASK_LOWER | JOINT_MASK_HEAD;
        }

        // arms
        if (!emptyHands() && wpnUseStates()) {
            // TR2+ two-handed weapons animate the arms relative to the torso, M16/MP5 animate the torso too while held high
            Animation &wa = arms[0].animation;
            if ((wpnCurrent == TR::Entity::M16 || wpnCurrent == TR::Entity::MP5) && (wa.state == Weapon::RIFLE_AIM || wa.state == Weapon::RIFLE_RECOIL))
                animation.overrides[JOINT_CHEST] = wa.getJointRot(JOINT_CHEST);
            for (int j = JOINT_ARM_R1; j <= JOINT_ARM_L3; j++)
                animation.overrides[j] = wa.getJointRot(j);
            overrideMask |= (JOINT_MASK_ARM_R | JOINT_MASK_ARM_L);
        } else if (!emptyHands()) {
            // right arm
            Arm *arm = &arms[0];
            animation.overrides[JOINT_ARM_R1] = animation.overrides[JOINT_CHEST].inverse() * animation.overrides[JOINT_HIPS].inverse() * arm->animation.getJointRot(JOINT_ARM_R1);
            animation.overrides[JOINT_ARM_R2] = arm->animation.getJointRot(JOINT_ARM_R2);
            animation.overrides[JOINT_ARM_R3] = arm->animation.getJointRot(JOINT_ARM_R3);
            // left arm
            if (!wpnIsRifle() && wpnCurrent != TR::Entity::DESERT_EAGLE) arm = &arms[1];

            animation.overrides[JOINT_ARM_L1] = animation.overrides[JOINT_CHEST].inverse() * animation.overrides[JOINT_HIPS].inverse() * arm->animation.getJointRot(JOINT_ARM_L1);
            animation.overrides[JOINT_ARM_L2] = arm->animation.getJointRot(JOINT_ARM_L2);
            animation.overrides[JOINT_ARM_L3] = arm->animation.getJointRot(JOINT_ARM_L3);

            overrideMask |= (JOINT_MASK_ARM_R | JOINT_MASK_ARM_L);
        } else
            overrideMask &= ~(JOINT_MASK_ARM_R | JOINT_MASK_ARM_L);

    // TR2+ flare in the left hand, the arm is animated relative to the torso
        if (flareState != FLARE_NONE && flareControl && emptyHands() && !flareHandsBusy()) {
            flareSetArm();
            for (int j = JOINT_ARM_L1; j <= JOINT_ARM_L3; j++)
                animation.overrides[j] = flareAnim.getJointRot(j);
            overrideMask |= JOINT_MASK_ARM_L;
        }

        animation.overrideMask = overrideMask;
        jointsFrame = -1;
    }

// TR2+ flares
    bool flareHoldState() {
        switch (state) {
            case STATE_WALK       :
            case STATE_STOP       :
            case STATE_TURN_RIGHT :
            case STATE_TURN_LEFT  :
            case STATE_BACK       :
            case STATE_FAST_TURN  :
            case STATE_STEP_LEFT  :
            case STATE_STEP_RIGHT :
            case STATE_WADE       :
            case STATE_PICK_UP    :
            case STATE_SWITCH_DOWN:
            case STATE_SWITCH_UP  : return true;
            default               : return false;
        }
    }

    // drop the flare on death only, while hanging, climbing or pushing she keeps it in the hand (as in the original)
    bool flareMustDrop() {
        return health <= 0.0f;
    }

    // both hands are busy, no new flare can be lit and the arm follows the body animation
    bool flareHandsBusy() {
        return stand == STAND_HANG || isLadderState() || state == STATE_HANG_UP || state == STATE_HANDSTAND
            || state == STATE_HANG_TO_DUCK || state == STATE_CRAWL_TO_HANG
            || state == STATE_PUSH_BLOCK || state == STATE_PULL_BLOCK || state == STATE_PUSH_PULL_READY || zipline || inVehicle();
    }

    bool flareInHand() {
        switch (flareState) {
            case FLARE_DRAW  : return flareFrame >= FLARE_FRAME_GOT_IT;
            case FLARE_HOLD  : return true;
            case FLARE_THROW : return flareFrame < FLARE_FRAME_RELEASE;
            default          : return false;
        }
    }

    bool flareUse() {
        if (level->extra.laraFlare < 0 || stand == STAND_HANG || isLadderState() || inVehicle())
            return true; // keep the flare in the inventory

        if (flareState != FLARE_NONE) { // throw the current one and light a new one
            flareThrow();
            flarePending = true;
        } else if (!emptyHands()) {
            wpnHide();
            flarePending = true;
        } else
            flareStart();

        return true;
    }

    void flareStart() {
        flareState   = FLARE_DRAW;
        flareFrame   = FLARE_FRAME_DRAW;
        flareAge     = -1.0f;
        flareControl = true;
        flarePending = false;
    }

    void flareThrow() {
        if (flareState == FLARE_DRAW && flareFrame < FLARE_FRAME_GOT_IT) { // not taken yet
            flareState   = FLARE_NONE;
            flareControl = false;
            return;
        }

        if (flareState == FLARE_DRAW || flareState == FLARE_HOLD) {
            flareState   = FLARE_THROW;
            flareFrame   = FLARE_FRAME_THROW;
            flareControl = true;
        }
    }

    void flareSetMesh(bool enable) {
        if (!layers) initMeshOverrides();
        if (enable)
            meshSwap(4, level->extra.laraFlare, JOINT_MASK_ARM_L3);
        else
            layers[4].mask = 0;
    }

    void flareLightOff() {
        flareLight.off(level, entity);
        Sound::stop(SND_TR2_FLARE_BURN);
        flareFlameRemove(game, flareFlame);
    }

    void flareDispose(bool thrown) {
        vec3 p = getJoint(JOINT_ARM_L3).pos;

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (p.y >= info.floor || p.y <= info.ceiling) // don't start inside the wall
            p = vec3(pos.x, p.y, pos.z);

        float speed = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);

        FlareItem *flare = (FlareItem*)game->addEntity(TR::Entity::FLARE, getRoomIndex(), p, 0.0f);
        if (flare) {
            if (thrown)
                flare->launch(angle.y, speed + 50.0f, velocity.y - 50.0f, flareAge);
            else
                flare->launch(angle.y - PI * 0.25f, speed + 10.0f, velocity.y + 50.0f, flareAge);
        }

        flareSetMesh(false);
        flareLightOff();
        flareAge = -1.0f;
    }

    void flareSetArm() {
        int frame = int(flareFrame);
        int index;
        if (frame < FLARE_FRAME_THROW)
            index = 0;
        else if (frame < FLARE_FRAME_DRAW)
            index = 1;
        else if (frame < FLARE_FRAME_IGNITE)
            index = 2;
        else if (frame < FLARE_FRAME_HOLD2)
            index = 3;
        else
            index = 4;

        flareAnim.setAnim(index, 0, false);
        flareAnim.time = clamp(flareFrame - flareAnim.anims[index].frameStart, 0.0f, flareAnim.timeMax * 30.0f - EPS) / 30.0f;
        flareAnim.updateInfo();
    }

    void flareUpdate() {
        if (level->extra.laraFlare < 0)
            return;

        if (flareState == FLARE_NONE) {
            if (flarePending && emptyHands() && wpnNext == TR::Entity::NONE && !flareMustDrop() && !flareHandsBusy())
                flareStart();
            return;
        }

        if (flareMustDrop()) {
            if (flareInHand())
                flareDispose(false);
            flareState   = FLARE_NONE;
            flareControl = flarePending = flareThenWeapon = false;
            return;
        }

        float prev = flareFrame;
        flareFrame += Core::deltaTime * 30.0f;

        switch (flareState) {
            case FLARE_DRAW :
                if (state == STATE_PICKUP_FLARE || state == STATE_PICK_UP) { // just picked up, the arm follows the body
                    if (flareFrame >= FLARE_FRAME_HOLD2 - 2) {
                        flareFrame   = FLARE_FRAME_HOLD2 - 2;
                        flareControl = false;
                        break;
                    }
                }
                flareControl = true;
                if (prev < FLARE_FRAME_GOT_IT && flareFrame >= FLARE_FRAME_GOT_IT) {
                    flareSetMesh(true);
                    inventory->remove(TR::Entity::INV_FLARES);
                }
                if (prev < FLARE_FRAME_IGNITE && flareFrame >= FLARE_FRAME_IGNITE) {
                    flareAge = 0.0f;
                    game->playSound(SND_TR2_FLARE_IGNITE, pos, Sound::PAN);
                }
                if (flareFrame >= FLARE_FRAME_HOLD2 - 1) {
                    flareState = FLARE_HOLD;
                    flareFrame = FLARE_FRAME_HOLD;
                }
                break;
            case FLARE_HOLD :
                if (flareHoldState()) {
                    if (!flareControl) { // raise the arm back
                        flareControl = true;
                        flareFrame   = FLARE_FRAME_HOLD2;
                    } else if (flareFrame < FLARE_FRAME_HOLD2 || flareFrame >= FLARE_FRAME_END)
                        flareFrame = FLARE_FRAME_HOLD;
                } else {
                    flareControl = false;
                    flareFrame   = FLARE_FRAME_HOLD;
                }
                if (flareAge >= FLARE_MAX_AGE && !flareHandsBusy())
                    flareThrow();
                break;
            case FLARE_THROW :
                flareControl = true;
                if (prev < FLARE_FRAME_RELEASE && flareFrame >= FLARE_FRAME_RELEASE)
                    flareDispose(true);
                if (flareFrame >= FLARE_FRAME_DRAW) {
                    flareState   = FLARE_NONE;
                    flareControl = false;
                    flareFrame   = 0.0f;
                    if (flareThenWeapon) {
                        flareThenWeapon = false;
                        wpnDraw();
                    }
                }
                break;
        }

    // the burning flare in the hand lights the room
        if (flareAge >= 0.0f && flareInHand()) {
            flareAge += Core::deltaTime;
            vec3 p = getJoint(JOINT_ARM_L3).pos;
            flareLight.set(level, entity, getRoomIndex(), p, flareLightColor(flareBrightness(flareAge)), true);
            if (!flareFlame)
                flareFlame = flareFlameAdd(game, this, JOINT_ARM_L3, vec3(11.0f, 32.0f, 41.0f));
            game->playSound(SND_TR2_FLARE_BURN, p, Sound::PAN | Sound::UNIQUE);
        }
    }

    vec3 getAngle(const vec3 &dir) {
        return vec3(atan2f(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)) - angle.x, atan2f(dir.x, dir.z) - angle.y + PI, 0.0f);
    }

    vec3 getAngleAbs(const vec3 &dir) {
        return vec3(-atan2f(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)), -atan2f(dir.x, dir.z), 0.0f);
    }

    virtual void lookAt(Controller *target) {
        if (health <= 0.0f)
            return;

        updateOverrides();
        updateTargets();

        Controller *lookTarget = canLookAt() ? target : NULL;
        if (canLookAt() && (camera->mode == Camera::MODE_LOOK || (lookTarget == NULL && (camera->viewAngle.x != 0.0f || camera->viewAngle.y != 0.0f)))) {
            vec3 p = pos + vec3(camera->targetAngle.x, camera->targetAngle.y) * 8192.0f;
            Character::lookAtPos(&p);
        } else
            Character::lookAt(lookTarget);

        if (wpnReady() && !emptyHands()) {
            if (wpnUseStates())
                aimRifle();
            else if (wpnIsRifle() || wpnCurrent == TR::Entity::DESERT_EAGLE)
                aimShotgun();
            else
                aimPistols();
        }

        if (target) {
            Box box = target->getBoundingBox();
            vec3 dir = getJoint(jointHead).pos - box.center();
            vec3 angle = getAngle(dir) * RAD2DEG;
            camera->setAngle(angle.x, angle.y);
        } else {
            if (camera->mode == ICamera::MODE_COMBAT) {
                camera->setAngle(0, 0);
            }
        }
    }

    // TR2+ two-handed weapons follow the torso turned to the target, only the shot direction is needed
    void aimRifle() {
        quat rot;
        Arm &arm = arms[0];
        if (!aim(arm.target, JOINT_ARM_R1, vec4(-PI * 0.4f, PI * 0.4f, -PI * 0.25f, PI * 0.25f), rot, &arm.rotAbs))
            arm.target = NULL;
    }

    void aimShotgun() {
        float speed = 8.0f * Core::deltaTime;

        int joints[2] = { JOINT_ARM_R1, JOINT_ARM_L1 };

        bool hasAim = true;

        quat rot;
        Arm &arm = arms[0];
        if (!aim(arm.target, JOINT_ARM_R1, vec4(-PI * 0.4f, PI * 0.4f, -PI * 0.25f, PI * 0.25f), rot, &arm.rotAbs)) {
            rot = quat(0, 0, 0, 1);
            arm.target = NULL;
            hasAim = false;
        }

        if (hasAim)
            rot = animation.getJointRot(JOINT_HIPS) * animation.getJointRot(JOINT_CHEST) * rot;

        for (int i = 0; i < 2; i++) {
            int j = joints[i];
            arm.rot = arm.rot.slerp(rot, speed);
            animation.overrides[j] = arm.rot * animation.overrides[j];
            jointsFrame = -1;
        }
    }

    void aimPistols() {
        float speed = 8.0f * Core::deltaTime;

        int joints[2] = { JOINT_ARM_R1, JOINT_ARM_L1 };

        vec4 ranges[2] = {
            vec4(-PI * 0.4f, PI * 0.4f, -PI * 0.2f, PI * 0.5f),
            vec4(-PI * 0.4f, PI * 0.4f, -PI * 0.5f, PI * 0.2f),
        };
        
        for (int i = 0; i < 2; i++) {
            quat rot;
            Arm &arm = arms[i];
            int j = joints[i];

            bool hasAim = true;
            if (!aim(arm.target, j, ranges[i], rot, &arm.rotAbs)) {
                arm.target = arms[i^1].target;
                if (!aim(arm.target, j, ranges[i], rot, &arm.rotAbs)) {
                    rot = quat(0, 0, 0, 1);
                    arm.target = NULL;
                    hasAim = false;
                }
            }

            if (hasAim)
                rot = animation.getJointRot(JOINT_HIPS) * animation.getJointRot(JOINT_CHEST) * rot;

            arm.rot = arm.rot.slerp(rot, speed);
            animation.overrides[j] = arm.rot * animation.overrides[j];
            jointsFrame = -1;
        }
    }

    void updateTargets() {
        arms[0].target = arms[1].target = NULL;
        viewTarget = NULL;

        if (emptyHands() || !wpnReady()) {
            arms[0].tracking = arms[1].tracking = NULL;
            return;
        }

        // auto retarget 
        bool retarget = false;
        if (Core::settings.controls[camera->cameraIndex].retarget) {
            for (int i = 0; i < 2; i++)
                if (!arms[i].tracking || !((Character*)arms[i].tracking)->isActiveTarget()) {
                    retarget = true;
                    break;
                }
        }

        int count = (!wpnIsRifle() && wpnCurrent != TR::Entity::DESERT_EAGLE) ? 2 : 1;
        if (!(input & ACTION) || retarget) {
            getTargets(arms[0].tracking, arms[1].tracking);
            if (count == 1)
                arms[1].tracking = NULL;
            else if (!arms[0].tracking && arms[1].tracking)
                arms[0].tracking = arms[1].tracking;
            else if (!arms[1].tracking && arms[0].tracking)
                arms[1].tracking = arms[0].tracking;
            arms[0].target = arms[0].tracking;
            arms[1].target = arms[1].tracking;
        } else {
            if (!arms[0].tracking && !arms[1].tracking)
                return;

        // flip left and right by relative target direction
            if (count > 1) {
                float side[2] = { 0, 0 };
                vec3 dir = getDir();
                dir.y = 0.0f;

                for (int i = 0; i < count; i++)
                    if (arms[i].tracking) {
                        vec3 v = arms[i].tracking->pos - pos;
                        v.y = 0;
                        side[i] = sign(v.cross(dir).y);
                    }

                if (side[0] > 0 && side[1] < 0)
                    swap(arms[0].tracking, arms[1].tracking);
            }

        // check occlusion for tracking targets
            for (int i = 0; i < count; i++)
                if (arms[i].tracking) {
                    Controller *enemy = (Controller*)arms[i].tracking;

                    vec3 from = pos - vec3(0, 650, 0);
                    vec3 to;
                    arms[i].target = getVisiblePoint(enemy, from, to) ? arms[i].tracking : NULL;
                }

            if (count == 1)
                arms[1].target = NULL;
            else if (!arms[0].target && arms[1].target)
                arms[0].target = arms[1].target;
            else if (!arms[1].target && arms[0].target)
                arms[1].target = arms[0].target;
        }

        if (arms[0].target && arms[1].target && arms[0].target != arms[1].target) {
            viewTarget = (arms[0].target->pos - pos).length2() < (arms[1].target->pos - pos).length2() ? arms[0].target : arms[1].target;
        } else if (arms[0].target)
            viewTarget = arms[0].target;
        else if (arms[1].target)
            viewTarget = arms[1].target;
        else if (arms[0].tracking)
            viewTarget = arms[0].tracking;
        else if (arms[1].tracking)
            viewTarget = arms[1].tracking;
    }

    void getTargets(Controller *&target1, Controller *&target2) {
        vec3 dir = getDir().normal();
        float dist[2]  = { TARGET_MAX_DIST, TARGET_MAX_DIST };

        target1 = target2 = NULL;

        vec3 from = pos - vec3(0, 650, 0);

        Controller *c = Controller::first;
        do {
            if (!c->getEntity().isEnemy())
                continue;

            Character *enemy = (Character*)c;
            if (!enemy->isActiveTarget())
                continue;

            Box box = enemy->getBoundingBox();
            vec3 p = box.center();
            p.y = box.min.y + (box.max.y - box.min.y) / 3.0f;
            
            vec3 v = p - pos;
            if (dir.dot(v.normal()) <= 0.5f)
                continue; // target is out of view range -60..+60 degrees

            float d = v.length();

            if ((d > dist[0] && d > dist[1]) || !getVisiblePoint(enemy, from, p))
                continue;

            if (d < dist[0]) {
                target2 = target1;
                dist[1] = dist[0];
                target1 = enemy;
                dist[0] = d;
            } else if (d < dist[1]) {
                target2 = enemy;
                dist[1] = d;
            }
        } while ((c = c->next));

        if (!target2 || dist[1] > dist[0] * 4)
            target2 = target1;
    }

    // the chest of an enemy or its head if the chest is hidden (behind a balcony railing for example)
    bool getVisiblePoint(Controller *enemy, const vec3 &from, vec3 &point) {
        Box box = enemy->getBoundingBox();
        point = box.center();

        point.y = box.min.y + (box.max.y - box.min.y) / 3.0f;
        if (checkOcclusion(from, point))
            return true;

        point.y = box.min.y + (box.max.y - box.min.y) / 10.0f;
        return checkOcclusion(from, point);
    }

    // the line of sight of the original (the one of the enemies too): it follows the rooms sector by sector, so it sees
    // over the edge of a balcony down into the room below, and a closed door (a wall in its sector) hides what's behind
    bool checkOcclusion(const vec3 &from, const vec3 &to) {
        TR::Location a, b;
        a.room = getRoomIndex();
        a.box  = TR::NO_BOX;
        a.pos  = from;
        b.room = a.room;
        b.box  = TR::NO_BOX;
        b.pos  = to;
        return trace(a, b);
    }

    bool checkHit(Controller *target, const vec3 &from, const vec3 &to, vec3 &point) {
        Box box = target->getBoundingBoxLocal();
        mat4 m  = target->getMatrix();

        float t;
        vec3 v = to - from;
        
        if (box.intersect(m, from, v, t)) {
            t *= v.length();
            v = v.normal();
            Sphere spheres[MAX_JOINTS];
            int count = target->getSpheres(spheres);
            for (int i = 0; i < count; i++) {
                float st;
                if (spheres[i].intersect(from, v, st)) {
                    point = from + v * max(t, st);
                    return true;
                }
            }
        }
        return false;
    }

    virtual void cmdEmpty() {
        wpnHide();
    }

    virtual void cmdOffset(const vec3 &offset) {
        Character::cmdOffset(offset);
        move();
    }

    virtual void cmdJump(const vec3 &vel) {
        vec3 v = vel;
        if (ladderJump)
            v.y = CLIMB_LADDER_JUMP;
        else if (state == STATE_HANG_UP)
            v.y = (3.0f - sqrtf(-2.0f * GRAVITY * (collision.info[Collision::FRONT].floor - pos.y + 800.0f - 128.0f)));
        ladderJump = false;
        Character::cmdJump(v);
    }

    void drawGun(int right) {
        wpnCurrent = TR::Entity::PISTOLS;
        int mask = (right ? JOINT_MASK_ARM_R3 : JOINT_MASK_ARM_L3); // unholster
        if (layers[1].mask & mask)
            mask = (layers[1].mask & ~mask) | (right ? JOINT_MASK_LEG_R1 : JOINT_MASK_LEG_L1); // holster
        else
            mask |= layers[1].mask;
        meshSwap(1, level->extra.weapons[wpnCurrent], mask);
    }

    void doBubbles() {
        if ((level->version & TR::VER_VERSION) > TR::VER_TR2) {
            return; // TODO
        }
        if (getRoom().lava)
            return; // no breath in the lava
        int count = rand() % 3;
        if (!count) return;
        game->playSound(TR::SND_BUBBLE, pos, Sound::PAN);
        vec3 head = getJoint(jointHead) * vec3(0.0f, 0.0f, 50.0f);
        for (int i = 0; i < count; i++)
            game->addEntity(TR::Entity::BUBBLE, getRoomIndex(), head, 0);
    }

    virtual void cmdEffect(int fx) {
        switch (fx) {
            case TR::Effect::LARA_NORMAL    : animation.setAnim(ANIM_STAND); break;
            case TR::Effect::LARA_BUBBLES   : doBubbles(); break;
            case TR::Effect::LARA_HANDSFREE : break;//meshSwap(1, level->extra.weapons[wpnCurrent], BODY_LEG_L1 | BODY_LEG_R1); break;
            case TR::Effect::DRAW_RIGHTGUN  : drawGun(true); break;
            case TR::Effect::DRAW_LEFTGUN   : drawGun(false); break;
            case TR::Effect::SHOT_RIGHTGUN  : game->addMuzzleFlash(this, LARA_RGUN_JOINT, LARA_RGUN_OFFSET, 1 + camera->cameraIndex); break;
            case TR::Effect::SHOT_LEFTGUN   : game->addMuzzleFlash(this, LARA_LGUN_JOINT, LARA_LGUN_OFFSET, 1 + camera->cameraIndex); break;
            case TR::Effect::MESH_SWAP_1    : 
            case TR::Effect::MESH_SWAP_2    : 
            case TR::Effect::MESH_SWAP_3    : Character::cmdEffect(fx);
            case 26 : break; // TODO TR2 reset_hair
            default : LOG("unknown effect command %d (anim %d)\n", fx, animation.index); ASSERT(false);
        }
    }

    // as in the original (AddFootprint): the floor is the one under the foot (left on the land flag, else right) and
    // its material picks the step sound, stone, marble, concrete and puddles have none of their own; the plain step of
    // the sound command plays besides it (a material step took its place before, from a table out of the order of the
    // sounds: grass gave the gravel step)
    virtual void cmdFootprint(bool left) {
        static const int  SND_FOOTSTEPS_MUD = 288; // then ice, gravel, sand & grass, wood, snow, metal
        static const int8 FOOT_SOUNDS[14]   = { 0, 5, 3, 2, 1, -1, -1, 4, 6, -1, 3, -1, 4, 6 };
        vec3 foot = getJoint(left ? JOINT_LEG_L3 : JOINT_LEG_R3).pos;
        int16 roomIndex = getRoomIndex();
        TR::Room::Sector *s = level->getSector(roomIndex, foot);
        if (!s || s->material >= COUNT(FOOT_SOUNDS) || FOOT_SOUNDS[s->material] < 0)
            return;
        game->playSound(SND_FOOTSTEPS_MUD + FOOT_SOUNDS[s->material], pos, Sound::PAN);
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (dozy || level->isCutsceneLevel()) return;

        if (health <= 0.0f && hitType != TR::HIT_FALL) return;

        damageTime = LARA_DAMAGE_TIME;

        Character::hit(damage, enemy, hitType);

        hitTimer = LARA_VIBRATE_HIT_TIME;

        switch (hitType) {
            case TR::HIT_DART      : addBlood(enemy->pos, vec3(0)); break;
            case TR::HIT_BLADE     : addBloodBlade(); break;
            case TR::HIT_SPIKES    : addBloodSpikes(); break;
            case TR::HIT_SWORD     : addBloodBlade(); break;
            case TR::HIT_SLAM      : addBloodSlam(enemy); break;
            case TR::HIT_LIGHTNING :
                if (enemy && enemy->getEntity().type == TR::Entity::LIGHTNING) // the tripwires of TR3 hit like that too
                    lightning = (Lightning*)enemy;
                break;
            default                : ;
        }

        if (health > 0.0f)
            return;

        game->stopTrack();

        Core::lightColor[1 + 0] = Core::lightColor[1 + 1] = vec4(0, 0, 0, 1);
        arms[0].tracking  = arms[1].tracking  = NULL;
        arms[0].target    = arms[1].target    = NULL;
        viewTarget        = NULL;
        animation.overrideMask = 0;
        int oldState = state;

        if (!boat && !skidoo && !quad && !bigGun && !kayak && !ride)
        switch (hitType) {
            case TR::HIT_FALL : {
                animation.setState(STATE_DEATH);
                break;
            }
            case TR::HIT_BOULDER : {
                animation.setAnim(ANIM_DEATH_BOULDER);

                vec3 v(0.0f);
                if (enemy && enemy->getEntity().isBoulder()) {
                    angle = enemy->angle;
                    TR::Level::FloorInfo info;
                    getFloorInfo(getRoomIndex(), pos, info);
                    vec3 d = getDir();
                    v = info.getSlant(d);
                    float dp = d.dot(v);
                    if (fabsf(dp) < 0.999)
                        angle.x = -acosf(dp);
                    v = ((TrapBoulder*)enemy)->velocity * 2.0f;
                }

                for (int i = 0; i < 15; i++)
                    addBlood(256.0f, 512.0f, v);
                break;
            }
            case TR::HIT_SPIKES : {
                pos.y = enemy->pos.y;
                animation.setAnim(ANIM_DEATH_SPIKES);
                for (int i = 0; i < 19; i++)
                    addBloodSpikes();
                break;
            }
            case TR::HIT_REX : {
                pos   = enemy->pos;
                angle = enemy->angle;

                meshSwap(1, TR::MODEL_LARA_SPEC, JOINT_MASK_UPPER | JOINT_MASK_LOWER);
                meshSwap(2, level->extra.weapons[TR::Entity::SHOTGUN], 0);
                meshSwap(3, level->extra.weapons[TR::Entity::UZIS],    0);

                animation.setAnim(level->models[TR::MODEL_LARA_SPEC].animation + 1);
                break;
            }
            case TR::HIT_MIDAS : {
            // generate environment map for reflections
                bakeEnvironment(environment);
            // set death animation
                animation.setAnim(level->models[TR::MODEL_LARA_SPEC].animation + 1);
                camera->doCutscene(pos, angle.y);
                break;
            }
            case TR::HIT_GIANT_MUTANT : {
                pos   = enemy->pos;
                angle = enemy->angle;

                animation.setAnim(level->models[TR::MODEL_LARA_SPEC].animation);
                break;
            }
            case TR::HIT_TRAIN : // on the front of a train
                angle = vec3(0.0f, enemy->angle.y, 0.0f);
                extraStart(LARA_EXTRA_TRAIN);
                break;
            case TR::HIT_SHARK : // in the jaws of the shark, as it shakes her
            case TR::HIT_YETI  :   // in the hands of the yeti, as it beats her
            case TR::HIT_GUARD : { // on the spear of a Xian spearman
                pos   = enemy->pos;
                angle = enemy->angle;
                roomIndex = enemy->getRoomIndex();
                extraStart(hitType == TR::HIT_SHARK ? LARA_EXTRA_SHARK : (hitType == TR::HIT_GUARD ? LARA_EXTRA_GUARD : LARA_EXTRA_YETI));
                break;
            }

            default : ;
        }

        if (hitType != TR::HIT_LAVA && hitType != TR::HIT_RAPIDS && hitType != TR::HIT_ELECTRIC) {
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), pos, info);

            if (info.lava && info.floor == pos.y)
                hitType = level->getDeathTile();
        }

        if (hitType == TR::HIT_RAPIDS)
            rapidsDrown();

        if (hitType == TR::HIT_ELECTRIC)
            electricFX.start();

        if (hitType == TR::HIT_LAVA) {
            Flame::add(game, this, 0);
            for (int i = 1; i < 10; i++)
                Flame::add(game, this, rand() % getModel()->mCount);
        }

        if (state != oldState)
            velocity = vec3(0.0f);
    };

    void stopElectric() {
        if (electricFX.isActive()) {
            electricLight.off(level, entity);
            Sound::stop(SND_TR3_ELECTRIC_LOOP, &pos);
            Sound::stop(SND_TR3_ELECTRIC_CRACKLES, &pos);
        }
        electricFX.reset();
    }

    void updateElectric() {
        if (!electricFX.isActive()) return;

        if (health > 0.0f) { // she is alive again (the cheats, the second player)
            stopElectric();
            return;
        }

        if (electricFX.update()) {
            vec3  color;
            float radius;
            electricFX.getLight(color, radius);
            electricLight.set(level, entity, getRoomIndex(), pos - vec3(0.0f, 128.0f, 0.0f), color, radius);
            game->playSound(SND_TR3_ELECTRIC_CRACKLES, pos, Sound::PAN | Sound::UNIQUE);
        }
        game->playSound(SND_TR3_ELECTRIC_LOOP, pos, Sound::PAN);
    }

    // the rapids whirl her around, the floor is the surface of them (LaraRapidsDrown)
    void rapidsDrown() {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_UPV);
        if (!model || extraAnim || inVehicle())
            return;

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);

        animation.setModel(model);
        animation.setAnim(Kayak::ANIM_RAPIDS_DROWN);
        extraState      = -1;
        extraAnim       = true;
        stand           = STAND_GROUND;
        pos.y           = info.floor + LARA_RAPIDS_SINK;
        angle.x         = angle.z = 0.0f;
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        hitDir          = -1;
    }

    bool isRapidsDrowning() const {
        return extraAnim && health <= 0.0f && level->id == TR::LVL_TR3_RAPIDS && animation.state == LARA_EXTRA_RAPIDS;
    }

    void updateRapidsDrown() {
        Controller::updateAnimation(true);

        angle.y  = clampAngle(angle.y + (1024.0f * 30.0f) * (PI / 32768.0f) * Core::deltaTime);
        velocity = vec3(0.0f);

        if (game->getWaterFX()) {
            float a = randf() * PI2;
            game->getWaterFX()->addFallMist(pos - vec3(0.0f, LARA_RAPIDS_SINK, 0.0f), vec3(sinf(a), 0.0f, cosf(a)));
        }
    }

    bool useItem(TR::Entity::Type item) {
        if (game->isCutscene()) return false;

        switch (item) {
            case TR::Entity::INV_PISTOLS       : wpnChange(TR::Entity::PISTOLS); break;
            case TR::Entity::INV_SHOTGUN       : wpnChange(TR::Entity::SHOTGUN); break;
            case TR::Entity::INV_MAGNUMS       : wpnChange(TR::Entity::MAGNUMS); break;
            case TR::Entity::INV_UZIS          : wpnChange(TR::Entity::UZIS);    break;
            case TR::Entity::INV_AUTOPISTOLS   : wpnChange(TR::Entity::AUTOPISTOLS);  break;
            case TR::Entity::INV_DESERT_EAGLE  : wpnChange(TR::Entity::DESERT_EAGLE); break;
            case TR::Entity::INV_HARPOON       : wpnChange(TR::Entity::HARPOON);      break;
            case TR::Entity::INV_M16           : wpnChange(TR::Entity::M16);          break;
            case TR::Entity::INV_MP5           : wpnChange(TR::Entity::MP5);          break;
            case TR::Entity::INV_GRENADE       : wpnChange(TR::Entity::GRENADE);      break;
            case TR::Entity::INV_ROCKET        : wpnChange(TR::Entity::ROCKET);       break;
            case TR::Entity::INV_FLARES        : return flareUse();
            case TR::Entity::INV_MEDIKIT_SMALL :
            case TR::Entity::INV_MEDIKIT_BIG   :
                saveStats.mediUsed += (item == TR::Entity::INV_MEDIKIT_SMALL) ? 1 : 2;
                usedItem = item;
                break;
            case TR::Entity::INV_PUZZLE_1   :
            case TR::Entity::INV_PUZZLE_2   :
            case TR::Entity::INV_PUZZLE_3   :
            case TR::Entity::INV_PUZZLE_4   :
            case TR::Entity::INV_KEY_ITEM_1 :
            case TR::Entity::INV_KEY_ITEM_2 :
            case TR::Entity::INV_KEY_ITEM_3 :
            case TR::Entity::INV_KEY_ITEM_4 :
                if (usedItem == item)
                    return false;
                usedItem = item;
                break;
            case TR::Entity::INV_LEADBAR  :
                for (int i = 0; i < level->entitiesCount; i++) {
                    const TR::Entity &e = level->entities[i];
                    if (e.controller && e.type == TR::Entity::MIDAS_HAND) {
                        MidasHand *controller = (MidasHand*)e.controller;
                        if (controller->interaction) {
                            controller->invItem = item;
                            return false; // remove item from inventory
                        }
                        return true;
                    }
                }
                return false;
            // an item she can't use from the inventory (the Talion, the gong hammer, the Scion...) stays in it,
            // a false here would take it away (as the original, choosing it does nothing)
            default : return true;
        }
        return true;
    }

    bool waterOut() {
        // TODO: playSound 36
        if (collision.side != Collision::FRONT || pos.y - collision.info[Collision::FRONT].floor > 256 + 128)
            return false;

        vec3 dst = pos + getDir() * (LARA_RADIUS + 32.0f);

    // a floor under the surface is in the room of the water, one out of it in the room above (the front of the
    // collision tells which, the point ahead may be out of the room of the water)
        int room = getRoomIndex();
        TR::Level::FloorInfo info;
        if (collision.info[Collision::FRONT].floor > pos.y)
            getFloorInfo(room, dst, info);
        else {
            getFloorInfo(room, pos, info);
            room = info.roomAbove;
            if (room == TR::NO_ROOM)
                return false;
            getFloorInfo(room, dst, info);
        }

        // not out onto a steep slope: the original put her on it at the wall of the sector ahead, in the floor
        // (fix_water_exit of TRX), she gets out where the floor ahead is fit to stand on
        if (abs(info.slantX) > 2 || abs(info.slantZ) > 2)
            return false;

        int h = int(pos.y - info.floor);

        if (h >= -int(LARA_SURF_FLOOR) && h <= (256 + 128) && (state == STATE_SURF_TREAD || animation.setState(STATE_SURF_TREAD)) && animation.setState(STATE_STOP)) {
            if ((level->version & TR::VER_VERSION) > TR::VER_TR1) {
                if (h <= -128) // up to the knees in the water
                    animation.setAnim(ANIM_SURF_STAND);
                else if (h < 128) // 0 clicks out of water animation
                    animation.setAnim(ANIM_WATER_OUT);
            }
            alignToWall(LARA_RADIUS);
            roomIndex = room;
            pos.y    = info.floor;
            specular = LARA_WET_SPECULAR;
            move();
            return true;
        }

        return false;
    }

    int goUnderwater() {
        angle.x = -PI * 0.25f;
        game->waterDrop(pos, 256.0f, 0.2f);
        stand = STAND_UNDERWATER;
        return animation.setAnim(ANIM_TO_UNDERWATER);
    }

    // TR3: an item in reach of her on all fours, she ducks first to take it (PickUpCollision of the original)
    bool pickupInReach() {
        int room = getRoomIndex();
        for (int i = 0; i < level->entitiesCount; i++) {
            TR::Entity &entity = level->entities[i];
            if (!entity.controller || !entity.isPickup() || entity.type == TR::Entity::CRYSTAL || entity.type == TR::Entity::FLARE)
                continue;
            Controller *controller = (Controller*)entity.controller;
            if (isNearRoom(room, controller->getRoomIndex()) && !controller->flags.invisible && canPickup(controller, false))
                return true;
        }
        return false;
    }

    bool doPickUp() {
        if (!animation.canSetState(STATE_PICK_UP))
            return false;

        int room = getRoomIndex();

        pickupListCount = 0;

        for (int i = 0; i < level->entitiesCount; i++) {
            TR::Entity &entity = level->entities[i];
            if (!entity.controller || !entity.isPickup())
                continue;

            Controller *controller = (Controller*)entity.controller;

            if (!isNearRoom(room, controller->getRoomIndex()) || controller->flags.invisible)
                continue;

            if (entity.type == TR::Entity::CRYSTAL) {
                if (Input::lastState[camera->cameraIndex] == cAction) {
                    vec3 dir = controller->pos - pos;
                    if (dir.length2() < SQR(350.0f) && getDir().dot(dir.normal()) > COS30) {
                        pickupListCount = 0;
                        game->invShow(camera->cameraIndex, Inventory::PAGE_SAVEGAME, i);
                        return true;
                    }
                }
            } else {
                if (!canPickup(controller, pickupListCount == 0)) // she steps to the first one, the others are taken from there
                    continue;

                ASSERT(pickupListCount < COUNT(pickupList));
                pickupList[pickupListCount++] = controller;
            }
        }

        for (int i = 0; i < pickupListCount; i++) {
            if (pickupList[i]->getEntity().type != TR::Entity::FLARE)
                continue;
            // a flare is picked up alone with its own animation
            pickupList[0]   = pickupList[i];
            pickupListCount = 1;
            if (stand == STAND_UNDERWATER) {
                velocity = vec3(0.0f);
                animation.setAnim(ANIM_FLARE_PICKUP_UW);
            } else if (animation.canSetState(STATE_PICKUP_FLARE)) {
                state = STATE_PICKUP_FLARE;
            } else {
                pickupListCount = 0;
                return false;
            }
            return true;
        }

        if (pickupListCount > 0) {
            state = STATE_PICK_UP;
            return true;
        }

        return false;
    }

    // all three secrets of a TR2 level found, the reward of the level goes to the inventory at once (a gun she has
    // turns into its ammo)
    void giveSecretReward() {
        static const struct {
            TR::LevelID      level;
            TR::Entity::Type type;
            int              count;
        } rewards[] = {
            { TR::LVL_TR2_WALL,     TR::Entity::GRENADE,          1 },
            { TR::LVL_TR2_WALL,     TR::Entity::AMMO_GRENADE,     2 },
            { TR::LVL_TR2_WALL,     TR::Entity::MEDIKIT_SMALL,    1 },
            { TR::LVL_TR2_BOAT,     TR::Entity::AMMO_AUTOPISTOLS, 4 },
            { TR::LVL_TR2_VENICE,   TR::Entity::AMMO_SHOTGUN,     4 },
            { TR::LVL_TR2_OPERA,    TR::Entity::UZIS,             1 },
            { TR::LVL_TR2_OPERA,    TR::Entity::AMMO_UZIS,        4 },
            { TR::LVL_TR2_RIG,      TR::Entity::UZIS,             1 },
            { TR::LVL_TR2_RIG,      TR::Entity::AMMO_UZIS,        2 },
            { TR::LVL_TR2_PLATFORM, TR::Entity::AMMO_UZIS,        4 },
            { TR::LVL_TR2_UNWATER,  TR::Entity::AMMO_HARPOON,     4 },
            { TR::LVL_TR2_KEEL,     TR::Entity::GRENADE,          1 },
            { TR::LVL_TR2_KEEL,     TR::Entity::AMMO_GRENADE,     2 },
            { TR::LVL_TR2_LIVING,   TR::Entity::AMMO_M16,         4 },
            { TR::LVL_TR2_DECK,     TR::Entity::AMMO_GRENADE,     4 },
            { TR::LVL_TR2_SKIDOO,   TR::Entity::AMMO_UZIS,        4 },
            { TR::LVL_TR2_MONASTRY, TR::Entity::AMMO_M16,         4 },
            { TR::LVL_TR2_CATACOMB, TR::Entity::AMMO_GRENADE,     2 },
            { TR::LVL_TR2_CATACOMB, TR::Entity::AMMO_M16,         2 },
            { TR::LVL_TR2_ICECAVE,  TR::Entity::AMMO_GRENADE,     4 },
            { TR::LVL_TR2_EMPRTOMB, TR::Entity::AMMO_UZIS,        8 },
            { TR::LVL_TR2_FLOATING, TR::Entity::AMMO_GRENADE,     8 },
        };

        vec2 center = vec2(UI::width * (game->getLara(1) ? 0.25f : 0.5f), UI::height * 0.5f);
        for (int i = 0; i < COUNT(rewards); i++) {
            if (rewards[i].level != level->id)
                continue;
            for (int j = 0; j < rewards[i].count; j++) {
                game->invAdd(rewards[i].type, 1);
                UI::addPickup(rewards[i].type, camera->cameraIndex, center);
            }
        }
    }

    TR::Limits::Limit* pickupLimit() const {
        return (level->version & TR::VER_TR1) ? &TR::Limits::PICKUP : &TR::Limits::PICKUP_TR2;
    }

    bool canPickup(Controller *controller, bool align = true) {
        TR::Entity::Type type = controller->getEntity().type;

        if (type == TR::Entity::FLARE) {
            if (flareState != FLARE_NONE) // one flare in the hand at a time
                return false;
            if (stand != STAND_UNDERWATER) // she takes it where she stands (as in the original)
                return flareInReach(controller);
        }

        // get limits
        TR::Limits::Limit *limit;
        switch (type) {
            case TR::Entity::SCION_PICKUP_QUALOPEC : limit = &TR::Limits::SCION; break;
            case TR::Entity::SCION_PICKUP_HOLDER   : limit = &TR::Limits::SCION_HOLDER; break;
            default : limit = stand == STAND_UNDERWATER ? &TR::Limits::PICKUP_UNDERWATER : pickupLimit(); // standing in the water she picks up as on the ground
        }

        if (!checkInteraction(controller, limit, true, align))
            return false;

        if (!align)
            return true;

        if (stand == Character::STAND_UNDERWATER)
            angle.x = -25 * DEG2RAD;

        // set new state
        switch (type) {
            case TR::Entity::SCION_PICKUP_QUALOPEC :
                animation.setAnim(level->models[TR::MODEL_LARA_SPEC].animation);
                camera->doCutscene(pos, angle.y);
                break;
            case TR::Entity::SCION_PICKUP_HOLDER   :
                animation.setAnim(level->models[TR::MODEL_LARA_SPEC].animation);
                
                angle = controller->angle;
                pos   = controller->pos - vec3(0, -280, LARA_RADIUS + 512).rotateY(angle.y);

                camera->doCutscene(pos, angle.y - PI * 0.5f);
                break;
            default : ; 
        }

        return true;
    }

    // a flare lying in front of her (the pickup box, turned her way)
    bool flareInReach(Controller *controller) {
        if (state != STATE_STOP || !emptyHands())
            return false;
        vec3 a = controller->angle;
        controller->angle = vec3(0.0f, angle.y, 0.0f);
        mat4 m = controller->getMatrix();
        controller->angle = a;
        return pickupLimit()->box.contains((m.transpose() * vec4(pos - controller->pos, 0.0f)).xyz());
    }

    // she has picked up a burning flare, it goes on burning in her hand (as in the original)
    void flarePickUp(FlareItem *item) {
        flareState   = FLARE_DRAW;
        flareFrame   = FLARE_FRAME_HOLD2 - 2;
        flareAge     = item->age;
        flareControl = flarePending = false;
        flareSetMesh(true);
        game->removeEntity(item);
    }

    int doTutorial(int track) {
        if (level->version & TR::VER_TR1)
            switch (track) { // GYM tutorial routine
                case 28 : if (level->state.tracks[track].once && state == STATE_UP_JUMP) track = 29; break;
                case 37 : 
                case 41 : if (state != STATE_HANG) return 0; break;
                case 42 : if (level->state.tracks[track].once && state == STATE_HANG) track = 43; break;
                case 49 : if (state != STATE_SURF_TREAD) return 0; break;
                case 50 : // end of GYM
                    if (level->state.tracks[track].once) {
                        timer += Core::deltaTime;
                        if (timer > 3.0f)
                            game->loadNextLevel();
                    } else {
                        if (state != STATE_WATER_OUT)
                            return 0;
                        timer = 0.0f;
                    }
                    break;
            }
        return track;
    }


    // TR2 and TR3: she stays where she is if the place to pick up from is over a ledge, in a wall or too low
    // (AlignLaraPosition of the original)
    bool canStepTo(const vec3 &p) {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        return fabsf(info.floor - pos.y) <= 256.0f && fabsf(info.ceiling - pos.y) >= LARA_HEIGHT;
    }

    bool checkInteraction(Controller *controller, const TR::Limits::Limit *limit, bool action, bool align = true) {
        if (boat || skidoo || quad || bigGun || kayak || ride)
            return false;
        // TR3: ducked or on all fours she picks up too (with the same box)
        bool ducked = limit == &TR::Limits::PICKUP_TR2 && (state == STATE_DUCK || state == STATE_ALL4S);
        if ((state != STATE_STOP && state != STATE_TREAD && state != STATE_PUSH_PULL_READY && !ducked) || !action || !emptyHands())
            return false;

        vec3 tmpAngle = controller->angle;
        vec3 ctrlAngle = controller->angle;
        if (stand == STAND_UNDERWATER)
            ctrlAngle.x = -25 * DEG2RAD;
        if (!limit->alignAngle)
            ctrlAngle.y = angle.y;
        controller->angle = ctrlAngle;
        mat4 m = controller->getMatrix();
        controller->angle = tmpAngle;

        float fx = 0.0f;
        if (!limit->alignHoriz)
            fx = (m.transpose() * vec4(pos - controller->pos, 0.0f)).x;

        vec3 targetPos = controller->pos + (m * vec4(fx, limit->dy, limit->dz, 0.0f)).xyz();

        vec3 deltaAbs = pos - targetPos;

        vec3 deltaRel = (m.transpose() * vec4(pos - controller->pos, 0.0f)).xyz(); // inverse transform
        
        // set item orientation to hack limits check
        if (limit->box.contains(deltaRel)) {
            float deltaAngY = shortAngle(angle.y, ctrlAngle.y);

            if (stand == STAND_UNDERWATER && align) {
                float deltaAngX = shortAngle(angle.x, ctrlAngle.x);

                if (deltaAbs.length() > 64.0f || max(fabs(deltaAngX), fabs(deltaAngY)) > (10.0f * DEG2RAD)) {
                    pos     -= deltaAbs.normal() * min(deltaAbs.length(), Core::deltaTime * 512.0f);
                    angle.x += sign(deltaAngX)   * min(fabsf(deltaAngX), Core::deltaTime * (90.0f * DEG2RAD));
                    angle.y += sign(deltaAngY)   * min(fabsf(deltaAngY), Core::deltaTime * (90.0f * DEG2RAD));
                    return false;
                }
            }

            if (fabsf(deltaAngY) <= limit->ay * DEG2RAD) {
                if (!align)
                    return true;
            // align
                if (limit->alignAngle)
                    angle = controller->angle;
                else
                    angle.x = angle.z = 0.0f;

                if (limit != &TR::Limits::PICKUP_TR2 || canStepTo(targetPos))
                    pos  = targetPos;
                velocity = vec3(0.0f);
                speed    = 0.0f;

                return true;
            }
        }

        return false;
    }

    void refreshCamera(const TR::Level::FloorInfo &info) {
        const TR::FloorData::TriggerCommand *cameraCmdSwitch = NULL;
        const TR::FloorData::TriggerCommand *cameraCmdTarget = NULL;
        
        int cmdIndex = 0;

        while (cmdIndex < info.trigCmdCount) {
            const TR::FloorData::TriggerCommand &cmd = info.trigCmd[cmdIndex++];

            switch (cmd.action) {
                case TR::Action::CAMERA_SWITCH :
                    ASSERT(!cameraCmdSwitch);
                    cameraCmdSwitch = &cmd;
                    cmdIndex++; // skip camera info cmd
                    break;
                case TR::Action::CAMERA_TARGET :
                    ASSERT(!cameraCmdTarget);
                    cameraCmdTarget = &cmd;
                    break;
                default : ;
            }
        }

        if (cameraCmdTarget && camera->mode != Camera::MODE_LOOK && camera->mode != Camera::MODE_COMBAT) {
            camera->viewTarget = (Controller*)level->entities[cameraCmdTarget->args].controller;
        }

        if (cameraCmdSwitch) {
            if (cameraCmdSwitch->args == camera->viewIndexLast) {
                camera->viewIndex = camera->viewIndexLast;

                if (camera->mode == Camera::MODE_LOOK || camera->mode == Camera::MODE_COMBAT || camera->timer < 0) {
                    camera->timer = -1.0f;
                    camera->viewTarget = NULL;
                } else {
                    camera->mode = Camera::MODE_STATIC;
                }
            } else {
                camera->viewTarget = NULL;
            }
        } else {
            if (viewTarget && camera->viewTarget != camera->viewTargetLast) {
                camera->viewTarget = NULL;
            }
        }
    }

    void checkTrigger(Controller *controller, bool heavy) {
        TR::Level::FloorInfo info;
        getFloorInfo(controller->getRoomIndex(), controller->pos, info);

    // the kayak carries her over the deadly floor of the rapids, whatever the height she sits at
        if (!heavy && getEntity().isLara() && info.lava && !kayak &&
            (info.floor == pos.y || ((level->version & TR::VER_TR3) && (stand == STAND_UNDERWATER || stand == STAND_ONWATER || stand == STAND_WADE)))) {
            hit(LARA_MAX_HEALTH + 1, NULL, level->getDeathTile());
            return;
        }

        if (!info.trigCmdCount) return; // has no trigger

        // heavy objects (boulders, blocks, enemies) trip heavy triggers only (as in the original),
        // otherwise e.g. a rolling boulder would trip the pad triggers it passes while Lara stands on the same floor
        if (heavy && info.trigger != TR::Level::Trigger::HEAVY) return;

        if (camera->mode != Camera::MODE_HEAVY) {
            refreshCamera(info);
        }

        TR::Limits::Limit *limit = NULL;
        bool switchIsDown = false;
        float timer = info.trigInfo.timer == 1 ? EPS : float(info.trigInfo.timer);
        int cmdIndex = 0;
        int actionState = state;

        switch (info.trigger) {
            case TR::Level::Trigger::ACTIVATE : break;

            case TR::Level::Trigger::SWITCH : {
                Switch *controller = (Switch*)level->entities[info.trigCmd[cmdIndex++].args].controller;

                // the TR2 airlock goes off once, as soon as its wheel turns (Switch_Trigger fires it as the wheel
                // leaves its first state), so the door opens with it; the TR3 wheel fires below as any switch,
                // once it has turned and Lara stands again
                if (controller->getEntity().type == TR::Entity::AIRLOCK_SWITCH) {
                    if (controller != airlock || controller->state != Switch::STATE_UP) {
                        useAirlock(controller);
                        return;
                    }
                    airlock = NULL;
                    break;
                }

                // only a switch at rest takes a press (Item_IsInactive in the original): one that has
                // finished moving fires its trigger below first, else a press in that frame would swallow
                // the toggle of its return and leave the items of a timed switch inverted for good
                if (controller->flags.state == TR::Entity::asNone && controller->getEntity().type == TR::Entity::WHEEL_SWITCH) {
                    useAirlock(controller);
                } else if (controller->flags.state == TR::Entity::asNone) {
                    limit = state == STATE_STOP ? (controller->getEntity().type == TR::Entity::SWITCH_BUTTON ? &TR::Limits::SWITCH_BUTTON : &TR::Limits::SWITCH) : &TR::Limits::SWITCH_UNDERWATER;
                    if (checkInteraction(controller, limit, Input::state[camera->cameraIndex][cAction])) {
                        actionState = (controller->state == Switch::STATE_DOWN && stand == STAND_GROUND) ? STATE_SWITCH_UP : STATE_SWITCH_DOWN;

                        int animIndex;
                        switch (controller->getEntity().type) {
                            case TR::Entity::SWITCH_BUTTON : animIndex = ANIM_PUSH_BUTTON; break;
                            case TR::Entity::SWITCH_BIG    : animIndex = controller->state == Switch::STATE_DOWN ? ANIM_SWITCH_BIG_UP : ANIM_SWITCH_BIG_DOWN; break;
                            default : animIndex = -1;
                        }

                        if (animation.setState(actionState, animIndex)) 
                            controller->activate();
                    }
                }

                if (!controller->setTimer(timer))
                    return;

                switchIsDown = controller->state == Switch::STATE_DOWN;
                break;
            }

            case TR::Level::Trigger::KEY : {
                TR::Entity &entity = level->entities[info.trigCmd[cmdIndex++].args];
                KeyHole *controller = (KeyHole*)entity.controller;

                if (controller->flags.state == TR::Entity::asNone) {
                    if (controller->flags.active == TR::ACTIVE || state != STATE_STOP)
                        return;

                    if (entity.type == TR::Entity::DETONATOR) {
                        useDetonator((DetonatorBox*)entity.controller);
                        return;
                    }

                    actionState = entity.isPuzzleHole() ? STATE_USE_PUZZLE : STATE_USE_KEY;
                    if (!animation.canSetState(actionState))
                        return;

                    limit = actionState == STATE_USE_PUZZLE ? &TR::Limits::PUZZLE_HOLE : &TR::Limits::KEY_HOLE;
                    if (!checkInteraction(controller, limit, isPressed(ACTION) || usedItem != TR::Entity::NONE))
                        return;

                    if (usedItem == TR::Entity::NONE) {
                        if (isPressed(ACTION) && !game->invChooseKey(camera->cameraIndex, entity.type))
                            game->playSound(TR::SND_NO, pos, Sound::PAN); // no compatible items in inventory
                        return;
                    }

                    if (TR::Level::convToInv(TR::Entity::getItemForHole(entity.type)) != usedItem) { // check compatibility if user select other
                        game->playSound(TR::SND_NO, pos, Sound::PAN); // uncompatible item
                        return;
                    }

                    keyHole = controller;

                    // TR3 leaves no key in the hole (as in the original), its keys have too many shapes to look right there
                    if (game->invUse(camera->cameraIndex, usedItem) && !(level->version & TR::VER_TR3)) {
                        keyItem = game->addEntity(usedItem, getRoomIndex(), pos, 0);
                        keyItem->lockMatrix = true;
                        keyItem->pos     = keyHole->pos + vec3(0, -590, 484).rotateY(-keyHole->angle.y);
                        keyItem->angle.x = PI * 0.5f;
                        keyItem->angle.y = keyHole->angle.y;
                        keyItem->flags.invisible = true;
                    }

                    animation.setState(actionState);
                }

                if (controller->flags.state != TR::Entity::asInactive)
                    return;

                break;
            }

            case TR::Level::Trigger::PICKUP : {
                Controller *controller = (Controller*)level->entities[info.trigCmd[cmdIndex++].args].controller;
                if (!controller->flags.invisible)
                    return;
                break;
            }

            case TR::Level::Trigger::COMBAT : // with her guns out and ready only, as in the original
                if (!wpnReady() || emptyHands())
                    return;
                break;

            case TR::Level::Trigger::PAD :
            case TR::Level::Trigger::ANTIPAD :
                if (pos.y != info.floor) return;
                break;

            case TR::Level::Trigger::HEAVY :
                if (!heavy) return;
                break;
            case TR::Level::Trigger::DUMMY :
                return;
        }

        bool needFlip = false;
        bool canFlip  = false; // the trigger has a flip, done or not
        TR::Effect::Type effect = TR::Effect::NONE;
        Controller *cameraTarget = NULL;

        while (cmdIndex < info.trigCmdCount) {
            TR::FloorData::TriggerCommand &cmd = info.trigCmd[cmdIndex++];

            switch (cmd.action) {
                case TR::Action::ACTIVATE : {
                    if (cmd.args >= level->entitiesBaseCount) {
                        break;
                    }
                    TR::Entity &e = level->entities[cmd.args];
                    Controller *controller = (Controller*)e.controller;
                    ASSERT(controller);
                    TR::Entity::Flags &flags = controller->flags;

                    bool isAnti = (info.trigger == TR::Level::Trigger::ANTIPAD || info.trigger == TR::Level::Trigger::ANTITRIGGER);
                    bool isSpent = flags.once;
                    if (level->version & TR::VER_TR3) { // a door shut by a one-shot trigger still opens by its switches
                        if (isAnti)
                            isSpent = (controller->onceSpent & ONCE_ANTI) != 0;
                        else if (info.trigger == TR::Level::Trigger::SWITCH)
                            isSpent = (controller->onceSpent & ONCE_SWITCH) != 0;
                    }
                    if (isSpent)
                        break;

                    if (level->version & TR::VER_TR3) {
                        // tomb3 control.cpp:1152-1203: timer-as-config for spikes/pendulum/firehead, dart emitter re-trigger guard, earthquake antitrigger reset
                        if (!isAnti && e.type == TR::Entity::TRAP_DART_EMITTER && flags.active == TR::ACTIVE)
                            break;
                        if (isAnti && e.type == TR::Entity::EARTHQUAKE) {
                            controller->timer = 0.0f;
                            flags.unused = 0;
                        }
                        if (!isAnti && (e.type == TR::Entity::TRAP_SPIKES_CEILING || e.type == TR::Entity::TRAP_SPIKES_VERT ||
                                        e.type == TR::Entity::TRAP_SWING_THING ||
                                        e.type == TR::Entity::DRAGON_STATUE)) {
                            controller->setTriggerTime(int(info.trigInfo.timer));
                            controller->timer = 0.0f;
                        } else {
                            controller->timer = timer;
                        }
                    } else {
                        controller->timer = timer;
                    }

                    if (info.trigger == TR::Level::Trigger::SWITCH) {
                        flags.active ^= info.trigInfo.mask;
                        if (info.trigInfo.once && (level->version & TR::VER_TR3))
                            controller->onceSpent |= ONCE_SWITCH;
                    } else if (isAnti) {
                        if (level->version & TR::VER_TR3) {
                            // TR3 ANTITRIGGER/ANTIPAD clears all codebits and IFL_REVERSE unconditionally (tomb3 TestTriggers)
                            flags.active  = 0;
                            flags.reverse = 0;
                            if (info.trigInfo.once)
                                controller->onceSpent |= ONCE_ANTI;
                        } else {
                            flags.active &= ~info.trigInfo.mask;
                            // a one-shot antitrigger of TR1 and TR2 turns the item off for good (as in the original, see
                            // Item_Trigger of TRX), the blade statues of Bartoli's Hideout stay still once passed
                            if (info.trigInfo.once && (level->version & (TR::VER_TR1 | TR::VER_TR2)))
                                flags.once = 1;
                        }
                    } else
                        flags.active |= info.trigInfo.mask;

                    if (flags.active != TR::ACTIVE)
                        break;

                    flags.once |= info.trigInfo.once;

                    controller->activate();
                    break;
                }
                case TR::Action::CAMERA_SWITCH : {
                    TR::FloorData::TriggerCommand &cam = info.trigCmd[cmdIndex++];

                    if (!level->cameras[cmd.args].flags.once) {
                        camera->viewIndex = cmd.args;

                        // looking around or with the guns out she keeps her camera (as in the original),
                        // else it would jump there for a frame and glide back as she leaves it at once
                        if (camera->mode != Camera::MODE_LOOK && camera->mode != Camera::MODE_COMBAT &&
                            !(info.trigger == TR::Level::Trigger::COMBAT) &&
                            !(info.trigger == TR::Level::Trigger::SWITCH && info.trigInfo.timer && !switchIsDown) &&
                             (info.trigger == TR::Level::Trigger::SWITCH || camera->viewIndex != camera->viewIndexLast))
                        {
                            camera->smooth = cam.speed > 0;
                            camera->mode   = heavy ? Camera::MODE_HEAVY : Camera::MODE_STATIC;
                            camera->timer  = float(cam.timer); // in seconds, 1 is one too (as in the original)
                            camera->speed  = cam.speed * 8;

                            level->cameras[camera->viewIndex].flags.once |= cam.once;
                        }
                    }
                    break;
                }
                case TR::Action::FLOW :
                    applyFlow(level->cameras[cmd.args]);
                    break;
                case TR::Action::FLIP : {
                    SaveState::ByteFlags &flip = level->state.flipmaps[cmd.args];
                    canFlip = true;

                    if (flip.once)
                        break;

                    if (info.trigger == TR::Level::Trigger::SWITCH)
                        flip.active ^= info.trigInfo.mask;
                    else
                        flip.active |= info.trigInfo.mask;

                    if (flip.active == TR::ACTIVE)
                        flip.once |= info.trigInfo.once;

                    if ((flip.active == TR::ACTIVE) ^ level->state.flags.flipped)
                         needFlip = true;

                    break;
                }
                case TR::Action::FLIP_ON :
                    canFlip = true;
                    if (level->state.flipmaps[cmd.args].active == TR::ACTIVE && !level->state.flags.flipped)
                        needFlip = true;
                    break;
                case TR::Action::FLIP_OFF :
                    canFlip = true;
                    if (level->state.flipmaps[cmd.args].active == TR::ACTIVE && level->state.flags.flipped)
                        needFlip = true;
                    break;
                case TR::Action::CAMERA_TARGET :
                    cameraTarget = (Controller*)level->entities[cmd.args].controller;
                    break;
                case TR::Action::END :
                    game->loadNextLevel();
                    break;
                case TR::Action::SOUNDTRACK : {
                    int track = doTutorial(cmd.args);

                    if (track == 0) break;

                    if (level->version & TR::VER_TR3) {
                        // TR3 looping atmosphere tracks bypass cd_flags so revisiting zones restores ambient audio (tomb3 TriggerCDTrack)
                        bool isAtmosphere = (track >= 26 && track <= 36) || (track >= 73 && track <= 78) || track == 117;
                        if (isAtmosphere) {
                            if (info.trigger != TR::Level::Trigger::ANTIPAD && info.trigger != TR::Level::Trigger::ANTITRIGGER)
                                game->playTrack(track);
                            break;
                        }

                    // as in the original (TriggerNormalCDTrack): a track plays once for the code bits of its trigger (the
                    // one shot bit among them), whatever the type of the trigger; it played again whenever any bit was
                    // on, so standing on the trigger once the track was over (the ambient track back) played it again
                    // and again (the stinger of the raptors of Crash Site)
                        SaveState::ByteFlags &flags = level->state.tracks[track];
                        bool once = info.trigInfo.once != 0;
                        if ((flags.active & info.trigInfo.mask) == info.trigInfo.mask && (!once || flags.once))
                            break;
                        flags.active |= info.trigInfo.mask;
                        if (once)
                            flags.once = 1;
                        game->playTrack(track);
                        break;
                    }

                // check trigger
                    SaveState::ByteFlags &flags = level->state.tracks[track];

                    if (flags.once)
                        break;

                    if (info.trigger == TR::Level::Trigger::SWITCH)
                        flags.active ^= info.trigInfo.mask;
                    else if (info.trigger == TR::Level::Trigger::ANTIPAD || info.trigger == TR::Level::Trigger::ANTITRIGGER)
                        flags.active &= ~info.trigInfo.mask;
                    else
                        flags.active |= info.trigInfo.mask;

                    if ( (flags.active == TR::ACTIVE) || (((level->version & (TR::VER_TR2 | TR::VER_TR3))) && flags.active) ) {
                        flags.once |= info.trigInfo.once;
                        game->playTrack(track);
                    } else
                        game->stopTrack();

                    break;
                }
                case TR::Action::EFFECT :
                    effect = TR::Effect::remap(level->version, cmd.args);
                    break;
                case TR::Action::SECRET :
                    // TR2 counts its secrets with their music as the dragons are picked up, a trigger under one (or left
                    // over without one, all of them number 0) would count another and play the TR1 track (a voice of
                    // the training level)
                    if (level->version & TR::VER_TR2)
                        break;
                    if (!(saveStats.secrets & (1 << cmd.args))) {
                        saveStats.secrets |= 1 << cmd.args;
                        if (level->version & TR::VER_TR3)
                            game->playTrack(TR::TRACK_TR3_SECRET, true);
                        else if (!game->playSound(TR::SND_SECRET, pos))
                            game->playTrack(TR::TRACK_TR1_SECRET, true);
                    }
                    break;
                case TR::Action::CLEAR_BODIES :
                    if (level->version & TR::VER_TR3) {
                        for (Controller *c = Controller::first; c; c = c->next) {
                            const TR::Entity &e = c->getEntity();
                            if (e.isEnemy() && ((Character*)c)->health <= 0.0f && c->flags.state != TR::Entity::asActive)
                                c->flags.invisible = true;
                        }
                    }
                    break;
                case TR::Action::FLYBY :
                    cmdIndex++; // TODO
                    break;
                case TR::Action::CUTSCENE :
                    cmdIndex++; // TODO
                    break;
            }
        }

        // the target goes to a static or heavy camera of the trigger, after all the commands (as in the original), so a
        // target ahead of the camera switch counts too
        if (cameraTarget && (camera->mode == Camera::MODE_STATIC || camera->mode == Camera::MODE_HEAVY))
            camera->viewTarget = cameraTarget;

        if (needFlip)
            game->flipMap();

        // as in the original, the effect of a trigger with a flip goes with the flip only: a switch that flipped once
        // for good shakes the earth no more
        if (effect != TR::Effect::NONE && (needFlip || !canFlip))
            game->setEffect(this, effect);
    }

    void waterSplash() {
        if (level->extra.waterSplash > -1)
            game->addEntity(TR::Entity::WATER_SPLASH, getRoomIndex(), vec3(pos.x, waterLevel, pos.z));
        specular = LARA_WET_SPECULAR;
    }

    // the animation ends with the jump command: the take-off of a jump, still on the ground
    bool isTakeOff() {
        vec3 jump(0.0f);
        animation.getCommand(animation, 0, NULL, &jump, NULL);
        return jump.y != 0.0f;
    }

    // landing on a steep slope with forward held she runs two frames before the slope is tested: the original animates
    // her once more as she lands (lara_col_forwardjump) and again before the collision of the run. The steps take her
    // over the top of a slope the jump just reaches. The second one is undone if the slope goes on up ahead of it.
    // The original also lands half a frame of the jump past the slope on average, shorter frames land right on it
    float getLandRun(const TR::Level::FloorInfo &info) {
        if (stand != STAND_AIR || state != STATE_FORWARD_JUMP || !(input & FORTH) || (input & WALK) || health <= 0.0f)
            return 0.0f;
        if (abs(info.slantX) <= 2 && abs(info.slantZ) <= 2)
            return 0.0f;

        float late = vec2(velocity.x, velocity.z).length() * 0.5f * max(0.0f, 1.0f - Core::deltaTime * 30.0f);
        vec3 dir(sinf(angle.y), 0.0f, cosf(angle.y));
        vec3 p = pos + dir * (late + LARA_RUN_STEP * 2.0f);
        TR::Level::FloorInfo mid, front;
        getFloorInfo(getRoomIndex(), p, mid);
        getFloorInfo(getRoomIndex(), p + dir * LARA_RADIUS, front);
        bool wall = (abs(front.slantX) > 2 || abs(front.slantZ) > 2) && front.floor < mid.floor && front.floor < pos.y;
        return late + LARA_RUN_STEP * (wall ? 1.0f : 2.0f);
    }

    virtual Stand getStand() {
        if (dozy) return STAND_UNDERWATER;

        if (zipline) {
            if (zipline->riding && (state != STATE_DEATH_SLIDE || (input & ACTION)))
                return STAND_HANG;
            releaseZipline();
            return STAND_AIR;
        }

        if (stand == STAND_ONWATER && state == STATE_STOP)
            return STAND_GROUND;

        if (isLadderState()) {
            if ((input & ACTION) && health > 0.0f)
                return STAND_HANG;
            animation.setAnim(ANIM_FALL_FORTH);
            velocity = vec3(0.0f);
            return STAND_AIR;
        }

        if (state == STATE_BACK_JUMP && animation.index == ANIM_LADDER_BACKFLIP)
            return STAND_HANG; // push off the wall at the end of the animation

        if (inMonkey()) {
            if ((input & ACTION) && health > 0.0f)
                return STAND_HANG;
            onMonkey = false;
            velocity = vec3(0.0f);
            if (animation.canSetState(STATE_FALL))
                animation.setState(STATE_FALL);
            else
                animation.setAnim(ANIM_FALL_HANG);
            return STAND_AIR;
        }

        if (isHangState()) {
            if (input & ACTION)
                return STAND_HANG;
            animation.setAnim(ANIM_FALL_HANG);
            velocity = vec3(0.0f);
            pos.y += 128.0f;
            return STAND_AIR;
        }

        if (state == STATE_HANDSTAND || (state == STATE_HANG_UP && animation.index != ANIM_CLIMB_JUMP)
            || state == STATE_HANG_TO_DUCK || state == STATE_CRAWL_TO_HANG) // moved by the animation, as the climb up
            return STAND_HANG;

        // in the mud of a swamp she neither falls nor swims nor slides: she wades and sinks slowly down to the floor
        // tomb3 laramisc.cpp:473,518-534,620-626: only enters swamp wade when depth > 256; swan-dive plunges deep
        if (inSwamp() && stand != STAND_HANG && (pos.y - getSwampLevel() > 256.0f || stand == STAND_AIR)) {
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), pos, info);
            float h = Core::deltaTime * 30.0f;

            if (stand != STAND_WADE) {
                swampFall = (stand == STAND_AIR) ? max(0.0f, velocity.y) : 0.0f;
                if (stand == STAND_AIR && (state == STATE_SWAN_DIVE || state == STATE_FAST_DIVE))
                    pos.y = min(info.floor, getSwampLevel() + 1000.0f);
                stopScreaming();
                if (health > 0.0f && state != STATE_WADE)
                    animation.setAnim(ANIM_WADE);
                velocity = vec3(0.0f);
            }

            if (swampFall > 128.0f)
                swampFall *= 0.5f;
            if (swampFall > 0.0f) {
                swampFall *= powf(0.75f, h);
                if (swampFall < LARA_SWAMP_FALL_MIN)
                    swampFall = 0.0f;
            }

            if (pos.y < info.floor)
                pos.y = min(info.floor, pos.y + max(LARA_SWAMP_SINK, swampFall) * h);
            else
                pos.y = info.floor;
            updateRoom();
            return STAND_WADE;
        }

        if (getRoom().flags.water) {
            if (waterDepth > LARA_WADE_MAX_DEPTH || (waterLevel == 0.0f && waterDepth == 0.0f)) {
                if (stand == STAND_GROUND)
                    return STAND_AIR;
                if (wpnCurrent != TR::Entity::HARPOON)
                    wpnHide();
                if (stand == STAND_UNDERWATER || stand == STAND_ONWATER)
                    return stand;
                if (stand == STAND_AIR) {
                    if (velocity.y > 0.0f && pos.y - waterLevel > 300.0f) {
                        stopScreaming();
                        return STAND_UNDERWATER;
                    }
                } else if (stand == STAND_GROUND) {
                    return STAND_UNDERWATER;
                } else {
                    pos.y = waterLevel;
                    updateRoom();
                    switch (state) {
                        case STATE_BACK       : animation.setAnim(ANIM_ONWATER_SWIM_B); break;
                        case STATE_STEP_LEFT  : animation.setAnim(ANIM_ONWATER_SWIM_L); break;
                        case STATE_STEP_RIGHT : animation.setAnim(ANIM_ONWATER_SWIM_R); break;
                        default               : animation.setAnim(ANIM_ONWATER_SWIM_F); 
                    }
                    return STAND_ONWATER;
                }
            } else if (waterDepth > LARA_WADE_DEPTH || (stand == STAND_ONWATER && waterDepth > LARA_SURF_FLOOR && (level->version & TR::VER_VERSION) > TR::VER_TR1)) {
                if (stand == STAND_GROUND && (waterLevel + waterDepth) - pos.y > 300)
                    return STAND_AIR;

                if (stand == STAND_AIR) {
                    if (velocity.y > 0.0f && pos.y - waterLevel > 300.0f) {
                        waterSplash();
                        pos.y = waterLevel + waterDepth;
                        game->playSound(TR::SND_WATER_SPLASH, pos, Sound::PAN);
                        updateRoom();
                        animation.setAnim(ANIM_SWIM_STAND);
                        stopScreaming();
                        return STAND_WADE;
                    }
                } else if (stand == STAND_UNDERWATER) {
                    if (waterDepth <= LARA_SWIM_MIN_DEPTH) {
                        pos.y = waterLevel + waterDepth;
                        updateRoom();
                        animation.setAnim(ANIM_SWIM_STAND);
                        return STAND_WADE;
                    }
                } else if (isWadeSlide()) {
                    pos.y = waterLevel + waterDepth;
                    slide();
                    return STAND_SLIDE;
                } else if (stand == STAND_ONWATER && isFloorSteep()) {
                    return STAND_ONWATER; // she does not stand up on a steep slope, she swims on over it (as the original does)
                } else if (stand == STAND_ONWATER || stand == STAND_GROUND) {
                    // from the surface she steps up out of the water onto a floor close under it, deeper she wades on (TR2+)
                    if (stand == STAND_ONWATER && waterDepth < LARA_SURF_HEIGHT - 128 && (level->version & TR::VER_VERSION) > TR::VER_TR1)
                        animation.setAnim(ANIM_WADE_ASCEND);
                    else if (state == STATE_RUN || state == STATE_SURF_SWIM)
                        animation.setAnim(ANIM_WADE);
                    pos.y = waterLevel + waterDepth;
                    updateRoom();
                    return STAND_WADE;
                } else
                    return STAND_WADE;
            }
        }

        if (stand == STAND_ONWATER && state != STATE_STOP) {
            if (!getRoom().flags.water && state != STATE_WATER_OUT && state != STATE_STOP)
                return STAND_AIR;
            if (state != STATE_DIVE)
                return stand;
        }

        if (stand == STAND_UNDERWATER || stand == STAND_ONWATER) {
            return stand;
        }

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);

        if (stand != STAND_GROUND || state != STATE_RUN)
            landRun = 0.0f;

        if ((stand == STAND_SLIDE || stand == STAND_GROUND) && (state != STATE_FORWARD_JUMP && state != STATE_BACK_JUMP) && landRun <= 0.0f && health > 0.0f) {
            if (pos.y + 8 >= info.floor && (abs(info.slantX) > 2 || abs(info.slantZ) > 2)) {
                pos.y = info.floor;

                slide();

                return STAND_SLIDE;
            }
        }

    // the take-off of a jump (the animation that ends with the jump command) stays on the ground though its run takes
    // her past an edge: the original turns the gravity on with that command only. Falling through it she started
    // the jump lower (28 off a standing jump forward) and missed the ledges that jump just reaches
        if ((stand == STAND_GROUND || stand == STAND_SLIDE) && health > 0.0f && isTakeOff()) // a slide too: off a slope
            return STAND_GROUND;

        int extra = (stand != STAND_AIR && stand != STAND_SLIDE) ? 256 : 0;

        if (pos.y + extra >= info.floor && !(stand == STAND_AIR && velocity.y < 0)) {
            if (stand != STAND_GROUND) {
                pos.y = info.floor;
                landRun = getLandRun(info);
            // get damage from falling
                if (velocity.y > 0.0f) {
                    stopScreaming();
                    if (state == STATE_FAST_DIVE && velocity.y > 133.0f) {
                        hit(health + 1.0f, NULL, TR::HIT_FALL);
                    } else {
                        float v = velocity.y - 140.0f;
                        if (v > 14.0f)
                            hit(health + 1.0f, NULL, TR::HIT_FALL);
                        else
                            if (v > 0.0f)
                                hit(v * v * LARA_MAX_HEALTH / 196.0f, NULL, TR::HIT_FALL);
                    }

                    if (state == STATE_FALL && health > 0.0f)
                        animation.setAnim(ANIM_LANDING);
                }
            }
            return STAND_GROUND;
        }

        return STAND_AIR;
    }

    void stopScreaming() {
        if (velocity.y >= 154.0f)
            Sound::stop(TR::SND_SCREAM);
    }

    virtual int getHeight() {
        if (stand == STAND_GROUND && isCrouchState())
            return LARA_HEIGHT_DUCK;
        if (stand == STAND_GROUND || stand == STAND_AIR)
            return 768;
        return 0;
    }

    virtual int getStateAir() {
        angle.x = 0.0f;

        float EPSILON = 3.0f;
        if (velocity.y > (131.0f + EPSILON) && state != STATE_SWAN_DIVE && state != STATE_FAST_DIVE)
            return STATE_FALL;

        if (state == STATE_REACH && getDir().dot(vec3(velocity.x, 0.0f, velocity.z)) < 0)
            velocity.x = velocity.z = 0.0f;

        if ((state == STATE_REACH || state == STATE_UP_JUMP) && (input & ACTION) && emptyHands()) {
            if (state == STATE_REACH && velocity.y < 0.0f) {
                if (level->version & TR::VER_TR3)
                    testMonkeyGrab();
                return state;
            }

            Box bounds = animation.getBoundingBox(pos, 0);

            // falling, the ledge is caught right after the hands pass under its edge: it is looked for from where they
            // were a frame ago, above it (from under its top, inside the wall, the ledge is not seen)
            vec3 p = vec3(pos.x, bounds.min.y - (velocity.y > 0.0f ? (velocity.y + 1.0f) : 0.0f), pos.z);

            // the original tests the ledge a radius ahead of her (Collide_GetCollisionInfo) after the move of the frame
            // (her jump speed: 50, 75 from a run, 2 jumping up; it keeps it at a wall, which only shifts her back) and
            // the push out of objects. Here it comes before them: a frame (1/30 s) of her speed and of the last push stand
            // for them. A closed door under a ledge pushes her off as fast as she goes, its ledge is out of reach
            // (the grille of the Emperor's Tomb, room 37)
            vec3 v = (velocity.x != 0.0f || velocity.z != 0.0f) ? velocity : jumpVelocity;
            vec3 step = v + collisionOffset * (1.0f / max(Core::deltaTime * 30.0f, EPS));

            // flying back (a jump back, the reach stops her backward speed) or not moving at all, she still faces the
            // ledge she left: a frame of a speed away from it would look behind her, the ledge is looked for ahead as before
            vec3 dir = getDir();
            if (v.x * dir.x + v.z * dir.z <= 0.0f)
                step = dir * 128.0f;

            Collision c = Collision(this, getRoomIndex(), p, vec3(step.x, 0.0f, step.z), vec3(0.0f), LARA_RADIUS, angleExt, 0, 0, 0, 0);

            if (c.side == Collision::FRONT) {
                float floor   = c.info[Collision::FRONT].floor;
                float ceiling = c.info[Collision::FRONT].ceiling;
                float hands   = bounds.min.y;

                // the ledge is caught as in the original (Lara_Col_TestEdgeCatch): only on the frame the hands pass its
                // edge, on the way up or down. They don't snap to a ledge still above them (it was caught from up to 64 below)
                bool catchEdge = false;
                if (fabsf(floor - hands) < 256 && int(floor) != int(ceiling)) {
                    vec3  opos   = pos;
                    float oangle = angle.y;

                    alignToWall(-LARA_RADIUS);

                // the floor above was sampled deeper inside the ledge, re-sample it at the edge so hands match slanted ledges
                    {
                        TR::Level::FloorInfo info;
                        getLedgeInfo(pos + getDir() * (LARA_RADIUS + 2.0f), floor, info);
                        if (fabsf(info.floor - floor) < 256.0f)
                            floor = info.floor;
                    }

                    float h1 = floor - hands;                                                    // > 0 with the hands above the edge
                    float h2 = h1 + (velocity.y < 0.0f ? min(velocity.y, -1.0f) : max(velocity.y, 1.0f)); // a frame (1/30 s) on
                    catchEdge = !((h1 < 0.0f && h2 < 0.0f) || (h1 > 0.0f && h2 > 0.0f));

                // a ceiling over her own place too close to her head (mid_ceiling of the original) keeps her from it: under a
                // platform that goes on over the next sector she took its top there for a ledge and climbed up through it
                    if (catchEdge) {
                        TR::Level::FloorInfo info;
                        getFloorInfo(getRoomIndex(), opos, info);
                        if (info.ceiling - (opos.y - (state == STATE_UP_JUMP ? LARA_HEIGHT_JUMP : LARA_HEIGHT)) > -LARA_HEAD_SPACE)
                            catchEdge = false;
                    }

                // a solid static mesh in her body where she would hang keeps her from catching it (hit_static of the original)
                    if (catchEdge && hitStatic(vec3(pos.x, floor + LARA_HANG_OFFSET, pos.z), LARA_HEIGHT))
                        catchEdge = false;

                    if (!catchEdge) {
                        pos     = opos;
                        angle.y = oangle;
                    }
                }

                if (catchEdge) {
                    // tested from where she is at the wall, her feet still at the height she caught it from
                    bool swingIn = state == STATE_REACH && (level->version & TR::VER_TR3) && testHangSwingIn(pos);

                    pos.y = float(floor + LARA_HANG_OFFSET);
                    stand = STAND_HANG;
                    onMonkey = false;

                    if (state == STATE_REACH && (level->version & TR::VER_TR3)) {
                        velocity = vec3(0.0f);
                        if (!swingIn)
                            return animation.setAnim(ANIM_HANG);
                        animation.setAnim(ANIM_SWING_IN_TR3);
                        // its hands are not where those of the reach to hang are: put them on the edge
                        pos.y = floor - animation.getBoundingBox(vec3(0.0f), 0).min.y;
                        return state;
                    }

                    if (state == STATE_REACH) {
                        velocity = vec3(0.0f);
                        TR::Level::FloorInfo info;
                        getLedgeInfo(pos + getDir() * 256.0f, floor, info);
                        int h = int(info.ceiling - floor);
                        return animation.setAnim((h > 0 && h < 400) ? ANIM_HANG_SWING : ANIM_HANG);
                    } else
                        return animation.setAnim(ANIM_HANG, -15);
                }

            // TR2+ climbable wall can be grabbed at any height, but only falling: the hands catch the grid line they pass in the
            // next frame (1/30 s) of the original (Lara_TestEdgeCatch), not the one above them
            // (a line right under the top of the jump goes by between two frames there, whatever the frame rate is here)
                float line = floorf((hands + velocity.y) / 256.0f) * 256.0f;
                if (velocity.y > GRAVITY + 1.0f && hands < line && getClimbStatus()) {
                    vec3  opos   = pos;
                    float oangle = angle.y;
                    int   height = int(bounds.max.y - bounds.min.y);

                    alignToWall(-LARA_RADIUS);
                    pos.y = line + LARA_HANG_OFFSET;

                    if (testLadderHang(-LARA_HANG_OFFSET, height)) {
                        stand    = STAND_HANG;
                        onMonkey = false;
                        velocity = vec3(0.0f);
                        return (state == STATE_REACH) ? animation.setAnim(ANIM_HANG) : animation.setAnim(ANIM_HANG, -15);
                    }

                    pos     = opos;
                    angle.y = oangle;
                }
            }

            // TR3 overhead monkey bars: checked whether or not a front wall is present
            if ((level->version & TR::VER_TR3) && testMonkeyGrab())
                return state;
        }

        if ((level->version & TR::VER_VERSION) > TR::VER_TR1) {
            bool roll = (input & (FORTH | BACK)) == (FORTH | BACK);

            if ((state == STATE_FORWARD_JUMP && (roll || (input & BACK)  )) ||
                (state == STATE_BACK_JUMP    && (roll || (input & FORTH) )) || 
                (state == STATE_FAST_DIVE    &&  roll))
                return STATE_ROLL_AIR;
        }

        if (state == STATE_FORWARD_JUMP || state == STATE_FALL_BACK) {
            if (emptyHands()) {
                if (input & ACTION) return STATE_REACH;
                if ((input & (JUMP | FORTH | WALK)) == (JUMP | FORTH | WALK)) return STATE_SWAN_DIVE;
            }
        } else
            if (state != STATE_FALL && state != STATE_FALL_BACK && state != STATE_SWAN_DIVE && state != STATE_FAST_DIVE && state != STATE_REACH && state != STATE_UP_JUMP && state != STATE_BACK_JUMP && state != STATE_LEFT_JUMP && state != STATE_RIGHT_JUMP && state != STATE_DASH_DIVE)
                return animation.setAnim(ANIM_FALL_FORTH);// (state == STATE_FAST_BACK || state == STATE_SLIDE_BACK || state == STATE_ROLL_2) ? ANIM_FALL_BACK :  ANIM_FALL_FORTH);

        if (state == STATE_SWAN_DIVE)
            return STATE_FAST_DIVE;

        return state;
    }

    int entityQuadrant(const TR::Entity &entity) {
        int ix = int(pos.x) / 1024;
        int iz = int(pos.z) / 1024;

        int bx = entity.x / 1024;
        int bz = entity.z / 1024;

        int q = -1;
        if (abs(bx - ix) ^ abs(bz - iz)) {
            if (bx > ix) q = 1;
            if (bx < ix) q = 3;
            if (bz > iz) q = 0;
            if (bz < iz) q = 2;
        }

        return q;
    }

// TR2 speedboat
    #define ANIM_JUMP_FORWARD 77

    // the detonator box takes the detonator key, Lara pushes its plunger (the trigger goes off once she's done)
    void useDetonator(DetonatorBox *box) {
        if (!checkInteraction(box, &TR::Limits::DETONATOR, isPressed(ACTION) || usedItem != TR::Entity::NONE))
            return;

        if (usedItem == TR::Entity::NONE) {
            if (isPressed(ACTION) && !game->invChooseKey(camera->cameraIndex, box->getEntity().type))
                game->playSound(TR::SND_NO, pos, Sound::PAN);
            return;
        }

        if (TR::Level::convToInv(TR::Entity::getItemForHole(box->getEntity().type)) != usedItem) {
            game->playSound(TR::SND_NO, pos, Sound::PAN);
            return;
        }

        if (!extraStart(LARA_EXTRA_PLUNGER))
            return;

        game->invUse(camera->cameraIndex, usedItem);
        usedItem  = TR::Entity::NONE;
        detonator = box;
        box->use(angle.y);
    }

    // the gong ahead of her takes the gong hammer (the second key), she strikes it standing at its origin turned to it
    // and the hammer swings along (as in the original), the trigger under it goes off at the end of the stroke
    void checkGong() {
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            TR::Entity &e = level->entities[i];
            if (e.type != TR::Entity::GONG || !e.controller)
                continue;
            Gong *gong = (Gong*)e.controller;
            if (!gong->isSpent() && (gong->pos - pos).length2() < 2048.0f * 2048.0f)
                useGong(gong);
        }
    }

    void useGong(Gong *gong) {
        vec3 oldPos = pos, oldAngle = angle;
        if (!checkInteraction(gong, &TR::Limits::GONG, isPressed(ACTION) || usedItem != TR::Entity::NONE))
            return;

        // she stays where she is till she strikes (the hammer chosen), she's in range then too
        bool strike = usedItem != TR::Entity::NONE && TR::Level::convToInv(TR::Entity::getItemForHole(gong->getEntity().type)) == usedItem;
        float a = gong->angle.y + PI;
        if (!strike || !extraStart(LARA_EXTRA_GONG)) {
            pos   = oldPos;
            angle = oldAngle;
            if (usedItem != TR::Entity::NONE || (isPressed(ACTION) && !game->invChooseKey(camera->cameraIndex, gong->getEntity().type)))
                game->playSound(TR::SND_NO, pos, Sound::PAN);
            return;
        }

        game->invUse(camera->cameraIndex, usedItem);
        usedItem = TR::Entity::NONE;
        angle.y  = a;
        gong->strike();
        game->addEntity(TR::Entity::GONG_STICK, getRoomIndex(), pos, angle.y);
    }

    // a ring of Sophia throws her back
    virtual void knockBack(const vec3 &center) {
        if (health <= 0.0f || extraAnim || inKayak())
            return;
        float a  = atan2f(pos.x - center.x, pos.z - center.z);
        angle    = vec3(0.0f, fabsf(clampAngle(angle.y - a)) < PIH ? a : a + PI, 0.0f);
        velocity = vec3(sinf(a) * 75.0f, -50.0f, cosf(a) * 75.0f);
        angleExt = a;
        stand    = STAND_AIR;
        animation.setAnim(ANIM_FALL_FORTH);
    }

    // a sphere of doom throws her out of it as from a fall start (as in the original)
    virtual void blastAway(const vec3 &center, float radius) {
        if (health <= 0.0f || extraAnim || boat || skidoo || quad || bigGun || kayak || ride)
            return;
        float a = atan2f(pos.x - center.x, pos.z - center.z);
        angle   = vec3(0.0f, fabsf(clampAngle(angle.y - a)) < PIH ? a : a + PI, 0.0f);

        // out to its edge, unless a wall stands there
        vec3 p = vec3(center.x + sinf(a) * (radius + 50.0f), pos.y, center.z + cosf(a) * (radius + 50.0f));
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (info.floor >= pos.y - 256.0f && info.ceiling <= pos.y - LARA_HEIGHT) {
            pos.x = p.x;
            pos.z = p.z;
        }
        velocity = vec3(sinf(a) * 150.0f, -50.0f, cosf(a) * 150.0f);
        angleExt = a;
        stand    = STAND_AIR;
        animation.setAnim(ANIM_FALL_FORTH);
    }

    // the dragon a body of which that is
    Dragon* dragonOf(const TR::Entity &e, Controller *c) {
        if (e.type == TR::Entity::ENEMY_DRAGON_FRONT)
            return (Dragon*)c;
        if (e.type == TR::Entity::ENEMY_DRAGON_BACK)
            return ((DragonBack*)c)->front;
        return NULL;
    }

    // she comes home: the dagger of Xian in her hand goes to her hip and to the inventory (as in the original)
    void updateStartHouse(int framePrev) {
        const TR::Model *spec = getLaraModel(TR::Entity::LARA_SPEC);
        int16 specIndex = spec ? int16(spec - level->models) : -1;

        if (framePrev < START_HOUSE_FRAME_BEGIN && animation.frameIndex >= START_HOUSE_FRAME_BEGIN) {
            game->playTrack(TRACK_TR2_REVEAL_2);
            meshSwap(1, specIndex, JOINT_MASK_ARM_R3);
        }

        if (framePrev < START_HOUSE_FRAME_DAGGER && animation.frameIndex >= START_HOUSE_FRAME_DAGGER) {
            meshSwap(1, specIndex, JOINT_MASK_HIPS);
            game->invAdd(TR::Entity::PUZZLE_1, 1);
        }
    }

    bool endHouseScene() {
        return extraAnim && level->id == TR::LVL_TR2_HOUSE && animation.state == LARA_EXTRA_END_HOUSE;
    }

    // the last fight in her house is over: she drops what she holds and goes to the shower at the given place, the
    // cinematic of the level shows it till the game ends (as in the original)
    virtual void endHouse(Controller *place) {
        if (extraAnim)
            return;

        if (flareState != FLARE_NONE) {
            if (flareInHand())
                flareDispose(false);
            flareLightOff();
            flareState = FLARE_NONE;
        }
        flareControl = flarePending = flareThenWeapon = false;

        if (wpnCurrent != TR::Entity::NONE) {
            wpnSetAnim(arms[0], Weapon::IS_HIDDEN, Weapon::Anim::NONE, 0.0f, 0.0f);
            wpnSetAnim(arms[1], Weapon::IS_HIDDEN, Weapon::Anim::NONE, 0.0f, 0.0f);
        }
        wpnNext = TR::Entity::NONE;

        pos       = place->pos;
        angle     = vec3(0.0f, place->angle.y, 0.0f);
        roomIndex = place->getRoomIndex();
        stand     = STAND_GROUND;
        health    = LARA_MAX_HEALTH;
        if (!extraStart(LARA_EXTRA_END_HOUSE))
            return;
        camera->doCutscene(place->pos, place->angle.y, END_HOUSE_CINE_FRAME, true);
    }

    // the shower goes on (the frame of its animation before this step)
    void updateEndHouse(int animPrev, int framePrev) {
        health = LARA_MAX_HEALTH;

        if (animation.index != animPrev) { // it's over, the game ends
            game->loadNextLevel();
            return;
        }

        #define END_HOUSE_FRAME(f) (framePrev < (f) && animation.frameIndex >= (f))

        if (END_HOUSE_FRAME(END_HOUSE_FRAME_START)) { // no guns, no flare, no backpack
            if (!layers) initMeshOverrides();
            for (int i = 1; i < MAX_LAYERS; i++)
                layers[i].mask = 0;
            game->playTrack(TRACK_TR2_BATH);
        }

        if (END_HOUSE_FRAME(END_HOUSE_FRAME_SHOTGUN))
            meshSwap(1, level->extra.weapons[TR::Entity::SHOTGUN], JOINT_MASK_ARM_R3);

        #undef END_HOUSE_FRAME
    }

    // she pulls the dagger out of its side, the camera shows it (as in the original)
    void pullDagger(Dragon *dragon, Controller *back) {
        pos       = back->pos;
        angle     = vec3(0.0f, back->angle.y, 0.0f);
        roomIndex = back->getRoomIndex();
        velocity  = vec3(0.0f);
        speed     = 0.0f;
        stand     = STAND_GROUND;
        if (!extraStart(LARA_EXTRA_DAGGER))
            return;
        camera->doCutscene(pos, angle.y);
        dragon->daggerPulled();
    }

    // by the dragon lying down: at its side she can reach the dagger, it pushes her off sideways (as in the original,
    // the halves lie at the same place, touching either of them she reaches it);
    // 0 - push her out as usual, 1 - done, 2 - she pulls the dagger
    int touchDragonDown(Dragon *dragon, Controller *body) {
        float r  = body->angle.y;
        vec3  d  = pos - body->pos;
        float lx = d.x * cosf(r) - d.z * sinf(r); // across it
        float lz = d.x * sinf(r) + d.z * cosf(r); // along it
        if (lz <= -DRAGON_SIDE_DAGGER || lz >= DRAGON_SIDE_DAGGER)
            return 0;

        float a = clampAngle(angle.y - r);
        if ((input & ACTION) && stand == STAND_GROUND && dragon->canPullDagger() &&
            lx <= DRAGON_MID_SHIFT && lx > DRAGON_CLOSE_SHIFT - 350 && lz > -350 && lz < 350 && a > 60.0f * DEG2RAD && a < 120.0f * DEG2RAD) {
            pullDagger(dragon, dragon->back ? (Controller*)dragon->back : body);
            return 2;
        }

        float base = lx < DRAGON_MID_SHIFT ? DRAGON_CLOSE_SHIFT : DRAGON_FAR_SHIFT;
        pos += vec3(sinf(r + PIH), 0.0f, cosf(r + PIH)) * (base - lx);
        return 1;
    }

    // a springboard throws her up as from a fall start into a forward jump (as in the original): on she goes with the
    // speed she has, the way she faces, so sliding back onto it she flies forward, only a step or a hop back keeps going
    // back (its speed turns negative). Landing on it, forward held or not tells whether she flies on or goes straight up. On a snowmobile it throws the snowmobile up
    // (a step up and a fall speed of -200), the boat stays
    virtual bool spring() {
        if (boat)
            return false;
        if (skidoo) {
            skidoo->fallSpeed = -200;
            skidoo->y -= 256;
            skidoo->pos.y = float(skidoo->y);
            return true;
        }
        if (quad) {
            quad->fallSpeed = -200;
            quad->y -= 256;
            quad->pos.y = float(quad->y);
            return true;
        }
        if (stand == STAND_AIR)
            return false; // on it once her feet are on it: it throws her the frame after she lands, as the original

    // her speed as the original keeps it (item->speed): that of her animation. Landing on it with forward held (from a
    // jump or coming down from a throw) she flies on with the speed of a landing into a run, else straight up
        bool  landing = animation.index == ANIM_LANDING || animation.index == ANIM_LANDING_STOP;
        float sp      = (landing && (input & FORTH)) ? animation.anims[ANIM_LANDING_RUN].speed : animation.getSpeed();
        float s       = (state == STATE_BACK || state == STATE_FAST_BACK) ? -sp : sp;
        velocity.x = sinf(angle.y) * s;
        velocity.z = cosf(angle.y) * s;
        velocity.y = -240.0f;
        stand = STAND_AIR;
        animation.setAnim(ANIM_FALL_FORTH);
        return true;
    }

    // Lara turns the wheel of a TR2 airlock (AIRLOCK_SWITCH, once) or a TR3 wheel (WHEEL_SWITCH, back and forth). The airlock
    // fires its trigger as the wheel turns (updateExtra tests it then); the wheel fires as any switch once it has turned
    // and she stands again (the original tests no trigger in a special animation), and then holds its camera on what it opens
    void useAirlock(Switch *wheel) {
        // only the airlock stays turned, the TR3 wheel turns back and forth as any switch (M_Collision of TRX)
        if (wheel->getEntity().type == TR::Entity::AIRLOCK_SWITCH && wheel->state != Switch::STATE_DOWN)
            return;
        if (wheel->flags.state != TR::Entity::asNone)
            return;
        if (!checkInteraction(wheel, &TR::Limits::SWITCH_AIRLOCK, Input::state[camera->cameraIndex][cAction]))
            return;
        if (!extraStart(LARA_EXTRA_AIRLOCK))
            return;
        if (wheel->getEntity().type == TR::Entity::AIRLOCK_SWITCH)
            airlock = wheel;
        wheel->activate();
    }

    // plays a special animation of LARA_SPEC, from the breath it comes back to (the first one of it)
    bool extraStart(int extra) {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_SPEC);
        if (!model)
            return false;

        const TR::Animation &breath = level->anims[model->animation];
        bool exists = breath.state == extra; // the one of the trains is alone
        for (int i = 0; i < breath.scCount; i++)
            if (level->states[breath.scOffset + i].state == extra)
                exists = true;
        if (!exists)
            return false;

        animation.setModel(model);
        animation.setAnim(0);
        extraState = extra;
        extraAnim  = true;
        velocity   = vec3(0.0f);
        speed      = 0.0f;
        return true;
    }

    void updateExtra() {
        lastInput = input;
        input = 0;

        if (isRapidsDrowning()) {
            updateRapidsDrown();
            return;
        }

        if (extraState >= 0) {
            if (animation.state == extraState)
                extraState = -1;
            else
                animation.setState(extraState);
        }

        bool endHouse  = endHouseScene();
        bool startHouse = level->id == TR::LVL_TR2_HOUSE && animation.state == LARA_EXTRA_START_HOUSE;
        int  animPrev  = animation.index;
        int  framePrev = animation.frameIndex;

        Controller::updateAnimation(true);

        if (startHouse && animation.index == animPrev)
            updateStartHouse(framePrev);

        if (endHouse) {
            updateEndHouse(animPrev, framePrev);
            return;
        }

        if (animation.state == LARA_EXTRA_GONG) { // the view of the stroke, as in the original
            camera->setAngle(-20, -25);
            camera->distance = 3072.0f;
        }

        if (airlock && airlock->state == Switch::STATE_UP)
            checkTrigger(this, false); // the TR2 airlock wheel turns: its door opens with it

        if (extraState < 0 && animation.state == 0) { // back to the breath, done
            extraAnim = false;
            if (camera->mode == Camera::MODE_CUTSCENE) // the cinematic of the special animation ends with it (as in the original)
                camera->mode = Camera::MODE_FOLLOW;
            animation.setModel(animModel);
            animation.setAnim(ANIM_STAND);
            airlock = NULL;
            if (detonator) { // the key trigger goes off now, then the box is spent
                detonator->flags.state  = TR::Entity::asInactive;
                detonator->flags.active = TR::ACTIVE;
                detonator = NULL;
                checkTrigger(this, false);
            }
        }

        velocity = vec3(0.0f);
        if (animation.state == LARA_EXTRA_TRAIN && (level->version & TR::VER_TR3)) { // thrown along the track
            vec3 p = pos + getDir() * (animation.getSpeed() * 30.0f * Core::deltaTime);
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), p, info);
            if (fabsf(info.floor - p.y) < 512.0f && info.ceiling < p.y - 256.0f)
                pos = vec3(p.x, info.floor, p.z);
        }
        updateRoom();
    }

    const TR::Model* getLaraModel(TR::Entity::Type type) {
        int index = level->getModelIndex(type);
        return index > 0 ? &level->models[index - 1] : NULL;
    }

    // which way Lara gets on the boat (0 - she doesn't), as in the original
    int boatGetOn(SpeedBoat *b) {
        if (!emptyHands() || health <= 0.0f || b->driver || b->isDestroyed())
            return 0;

        vec3 d = pos - b->pos;
        float s = sinf(b->angle.y), c = cosf(b->angle.y);
        if (d.x * s + d.z * c > 200.0f) // in front of the boat
            return 0;

        float rot = shortAngle(angle.y, b->angle.y); // boat - Lara

        if (stand == STAND_ONWATER || stand == STAND_WADE) {
            if (!(input & ACTION) || b->speed != 0)
                return 0;
            if (rot > PI * 0.25f && rot < PI * 0.75f)
                return 1;
            if (rot < -PI * 0.25f && rot > -PI * 0.75f)
                return 2;
            return 0;
        }

        if (stand == STAND_AIR) {
            if (velocity.y > 0.0f && fabsf(rot) < PI * 0.75f && pos.y > b->pos.y)
                return 3;
            return 0;
        }

        if (stand == STAND_GROUND && fabsf(rot) < PI * 0.75f)
            return 3;

        return 0;
    }

    void mountBoat(SpeedBoat *b, int getOn) {
        // TR3 has the animations of the vehicle of the level in one slot (LARA_UPV), the ones of the boat are those of TR2
        const TR::Model *model = getLaraModel((level->version & TR::VER_TR3) ? TR::Entity::LARA_UPV : TR::Entity::LARA_BOAT);
        if (!model) return;

        boat = b;
        boat->mount(this);

        int anim;
        switch (getOn) {
            case 1  : anim = SpeedBoat::ANIM_MOUNT_RIGHT; break;
            case 2  : anim = SpeedBoat::ANIM_MOUNT_LEFT;  break;
            case 3  : anim = SpeedBoat::ANIM_MOUNT_JUMP;  break;
            default : anim = SpeedBoat::ANIM_MOUNT_START;
        }

        animation.setModel(model);
        animation.setAnim(anim);

        pos       = boat->pos + vec3(0.0f, float(BOAT_SHIFT_Y), 0.0f);
        angle     = vec3(0.0f, boat->angle.y, 0.0f);
        roomIndex = boat->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
    }

    void dismountBoat() {
        int s = animation.state;
        angle.y += (s == SpeedBoat::STATE_JUMP_L) ? -PI * 0.5f : PI * 0.5f;
        angle.x = angle.z = 0.0f;

        boat->dismount();
        boat = NULL;

        animation.setModel(animModel);
        animation.setAnim(ANIM_JUMP_FORWARD);
        stand    = STAND_AIR;
        angleExt = angle.y;
        velocity = getDir() * 20.0f;
        velocity.y = -40.0f;

        vec3 p = pos + getDir() * 360.0f;
        p.y -= 90.0f;
        int16 room = getRoomIndex();
        TR::Room::Sector *sector = level->getSector(room, p);
        if (level->getFloor(sector, p) >= p.y - 256.0f) {
            pos.x = p.x;
            pos.z = p.z;
            roomIndex = room;
        }
        pos.y = p.y;
    }

    // Lara on the boat: the boat moves, she plays her animations on it
    void updateBoat() {
        lastInput = input;
        input = getInput();
        if (!boat) // the fly cheat (O key) took her off it in getInput
            return;

        int s = animation.state;
        bool mounting = animation.index == SpeedBoat::ANIM_MOUNT_LEFT || animation.index == SpeedBoat::ANIM_MOUNT_RIGHT || animation.index == SpeedBoat::ANIM_MOUNT_JUMP;
        bool hitting  = animation.index >= SpeedBoat::ANIM_HIT_LEFT && animation.index <= SpeedBoat::ANIM_HIT_BACK;

        boat->control = !mounting && s != SpeedBoat::STATE_JUMP_R && s != SpeedBoat::STATE_JUMP_L && s != SpeedBoat::STATE_DEATH;

        if (health <= 0.0f) {
            if (s != SpeedBoat::STATE_DEATH)
                animation.setAnim(SpeedBoat::ANIM_DEATH);
        } else if (boat->y < boat->water - 128 && boat->fallSpeed > 0) {
            if (s != SpeedBoat::STATE_FALL)
                animation.setAnim(SpeedBoat::ANIM_FALL);
        } else if (boat->collide && !hitting && !mounting) {
            animation.setAnim(boat->collide);
        } else {
            switch (s) {
                case SpeedBoat::STATE_STILL  :
                case SpeedBoat::STATE_MOVING :
                    if ((input & JUMP) && (input & RIGHT) && boat->canGetOff(false))
                        animation.setState(SpeedBoat::STATE_JUMP_R);
                    else if ((input & JUMP) && (input & LEFT) && boat->canGetOff(true))
                        animation.setState(SpeedBoat::STATE_JUMP_L);
                    else
                        animation.setState(boat->speed > 0 ? SpeedBoat::STATE_MOVING : SpeedBoat::STATE_STILL);
                    break;
                case SpeedBoat::STATE_FALL :
                    animation.setState(SpeedBoat::STATE_MOVING);
                    break;
            }
        }

        s = animation.state;
        bool jumpEnd = (s == SpeedBoat::STATE_JUMP_R || s == SpeedBoat::STATE_JUMP_L) && animation.frameIndex >= animation.framesCount - 1;

        Controller::updateAnimation(true);

        pos       = boat->pos;
        angle     = boat->angle;
        roomIndex = boat->getRoomIndex();
        velocity  = vec3(0.0f);
        boat->syncAnim(animation.index, animation.frameIndex);

        checkTrigger(this, false);
        updateLights();

        if (camera->mode == ICamera::MODE_FOLLOW)
            camera->setAngle(-20, 0);

        if (jumpEnd)
            dismountBoat();
    }

// TR2 snowmobile
    #define ANIM_FREE_FALL      23
    #define SKIDOO_GUN_DIST     (8.0f * 1024.0f)
    #define SKIDOO_GUN_ANGLE    (30.0f * DEG2RAD)
    #define SKIDOO_GUN_HEIGHT   400
    #define SKIDOO_GUN_DAMAGE   3.0f

    // which side Lara gets on the snowmobile from (0 - she doesn't), as in the original
    int skidooGetOn(Snowmobile *s) {
        if (!(input & ACTION) || !emptyHands() || health <= 0.0f || s->driver || !s->isCollider())
            return 0;
        if (stand != STAND_GROUND && stand != STAND_WADE)
            return 0;

        TR::Level::FloorInfo info;
        getFloorInfo(s->getRoomIndex(), s->pos, info);
        if (info.floor == TR::NO_FLOOR * 256.0f)
            return 0;

        float rot = shortAngle(angle.y, s->angle.y); // snowmobile - Lara
        if (rot > PI * 0.25f && rot < PI * 0.75f)
            return Snowmobile::ANIM_GET_ON_L;
        if (rot < -PI * 0.25f && rot > -PI * 0.75f)
            return Snowmobile::ANIM_GET_ON_R;
        return 0;
    }

    void mountSkidoo(Snowmobile *s, int anim) {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_SNOWMOBILE);
        if (!model) return;

        skidoo = s;
        skidoo->mount(this);

        animation.setModel(model);
        animation.setAnim(anim);

        pos       = skidoo->pos;
        angle     = vec3(0.0f, skidoo->angle.y, 0.0f);
        roomIndex = skidoo->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
    }

    // she's back on her feet beside it
    void dismountSkidoo() {
        int s = animation.state;
        angle.y += (s == Snowmobile::STATE_GET_OFF_L) ? PI * 0.5f : -PI * 0.5f;
        angle.x = angle.z = 0.0f;
        pos -= vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * float(SKIDOO_GET_OFF_DIST);

        skidoo->dismount();
        skidoo = NULL;

        animation.setModel(animModel);
        animation.setAnim(ANIM_STAND);
        stand    = STAND_GROUND;
        velocity = vec3(0.0f);
        speed    = 0.0f;
        updateRoom();
    }

    // she let go of it falling too fast: down she goes on her own, it crashes where it lands
    void letGoSkidoo() {
        Snowmobile *s = skidoo;
        skidoo = NULL;

        animation.setModel(animModel);
        animation.setAnim(ANIM_FREE_FALL);
        stand    = STAND_AIR;
        angle.x  = angle.z = 0.0f;
        angleExt = s->angle.y;

        if (s->y == s->floor) { // it's down already, so is she, and that's her end
            velocity = vec3(0.0f, float(SKIDOO_FATAL_FALL), 0.0f);
            s->driver = NULL;
            s->destroy();
        } else {
            pos.y   -= 200.0f;
            velocity = vec3(sinf(s->angle.y), 0.0f, cosf(s->angle.y)) * float(s->speed);
            velocity.y = float(s->fallSpeed);
            s->letGo();
        }
    }

    // the nearest enemy alive within 30 degrees ahead of the snowmobile and in sight
    Controller* skidooTarget() {
        Controller *best = NULL;
        float bestDist = SKIDOO_GUN_DIST;
        for (Controller *c = Controller::first; c; c = c->next) {
            if (!c->getEntity().isEnemy() || ((Character*)c)->health <= 0.0f)
                continue;
            vec3  d    = c->pos - pos;
            float dist = sqrtf(SQR(d.x) + SQR(d.z));
            if (dist >= bestDist || fabsf(clampAngle(atan2f(d.x, d.z) - skidoo->angle.y)) > SKIDOO_GUN_ANGLE)
                continue;
            TR::Location from, to;
            from.room = getRoomIndex();
            from.pos  = pos - vec3(0.0f, float(SKIDOO_GUN_HEIGHT), 0.0f);
            to.pos    = c->getBoundingBox().center();
            if (!trace(from, to))
                continue;
            best     = c;
            bestDist = dist;
        }
        return best;
    }

    // both guns of the black snowmobile at once
    void skidooFire() {
        static const vec3 guns[2] = { vec3(219.0f, -71.0f, 550.0f), vec3(-235.0f, -71.0f, 550.0f) };
        Controller *target = skidooTarget();

        for (int i = 0; i < 2; i++) {
            vec3 p = skidoo->getJoint(0) * guns[i];
            vec3 d = target ? (target->getBoundingBox().center() - p).normal() : skidoo->getDir();
            vec3 t = p + d * (24.0f * 1024.0f) + ((vec3(randf(), randf(), randf()) * 2.0f) - vec3(1.0f)) * 1024.0f;

            game->addMuzzleFlash(skidoo, 0, guns[i] - vec3(0.0f, 0.0f, 180.0f), 1 + camera->cameraIndex, true);

            int room;
            vec3 hit = trace(getRoomIndex(), p, t, room, false);
            if (target && checkHit(target, p, hit, hit)) {
                Character *enemy = (Character*)target;
                if (enemy->deflectsShot(this)) {
                    Sprite *spark = (Sprite*)game->addEntity(TR::Entity::RICOCHET, room, hit - d * 64.0f);
                    if (spark && (level->version & TR::VER_TR3))
                        spark->velocity = -d;
                } else {
                    enemy->hit(SKIDOO_GUN_DAMAGE, this);
                    game->addEntity(TR::Entity::BLOOD, room, hit - d * 64.0f);
                }
            } else {
                Sprite *spark = (Sprite*)game->addEntity(TR::Entity::RICOCHET, room, hit - d * 64.0f);
                if (spark && (level->version & TR::VER_TR3))
                    spark->velocity = -d;
            }
        }
        game->playSound(SND_TR2_UZI_FIRE, pos, Sound::PAN);
    }

    // they fire every step with action held (as in the original)
    void skidooGuns() {
        skidooGunTime += Core::deltaTime;
        while (skidooGunTime >= 1.0f / 30.0f) {
            skidooGunTime -= 1.0f / 30.0f;
            if (input & ACTION)
                skidooFire();
        }
    }

    // Lara on the snowmobile: it moves, she plays her animations on it
    void updateSkidoo() {
        lastInput = input;
        input = getInput();
        if (!skidoo) // the fly cheat (O key) took her off it in getInput
            return;

        Snowmobile *sk = skidoo;
        int s = animation.state;
        bool mounting = animation.index == Snowmobile::ANIM_GET_ON_L || animation.index == Snowmobile::ANIM_GET_ON_R;
        bool dead = health <= 0.0f || s == Snowmobile::STATE_LET_GO;

        sk->control = !mounting && s != Snowmobile::STATE_GET_OFF_L && s != Snowmobile::STATE_GET_OFF_R && s != Snowmobile::STATE_LET_GO;

        if (sk->y != sk->floor && sk->fallSpeed > 0 && s != Snowmobile::STATE_FALL && !dead) {
            animation.setAnim(Snowmobile::ANIM_FALL);
            sk->goal = Snowmobile::STATE_FALL;
        } else if (sk->collide && !dead && s != Snowmobile::STATE_FALL) {
            if (s != Snowmobile::STATE_HIT) {
                game->playSound(sk->collide == Vehicle::ANIM_HIT_FRONT ? SND_TR2_CLATTER_2 : SND_TR2_CLATTER_1, sk->pos, Sound::PAN);
                animation.setAnim(sk->collide);
                sk->goal = Snowmobile::STATE_HIT;
            }
            sk->collide = 0;
        } else {
            int &goal = sk->goal;
            switch (s) {
                case Snowmobile::STATE_SIT :
                    if (sk->speed == 0)
                        goal = Snowmobile::STATE_STILL;
                    if (dead)
                        goal = Snowmobile::STATE_FALLOFF;
                    else if (input & LEFT)
                        goal = Snowmobile::STATE_LEFT;
                    else if (input & RIGHT)
                        goal = Snowmobile::STATE_RIGHT;
                    break;
                case Snowmobile::STATE_LEFT :
                    if (!(input & LEFT))
                        goal = Snowmobile::STATE_SIT;
                    break;
                case Snowmobile::STATE_RIGHT :
                    if (!(input & RIGHT))
                        goal = Snowmobile::STATE_SIT;
                    break;
                case Snowmobile::STATE_FALL :
                    if (sk->fallSpeed <= 0 || sk->leftFall <= 0 || sk->rightFall <= 0) {
                        if (goal != Snowmobile::STATE_SIT)
                            game->playSound(SND_TR2_CLATTER_3, sk->pos, Sound::PAN);
                        goal = Snowmobile::STATE_SIT;
                    } else if (sk->fallSpeed > SKIDOO_FATAL_FALL)
                        goal = Snowmobile::STATE_LET_GO;
                    break;
                case Snowmobile::STATE_STILL :
                    if (dead) {
                        goal = Snowmobile::STATE_DEATH;
                        break;
                    }
                    goal = Snowmobile::STATE_STILL;
                    if (input & JUMP) {
                        if ((input & RIGHT) && sk->canGetOff(false)) {
                            goal = Snowmobile::STATE_GET_OFF_R;
                            sk->speed = 0;
                            sk->control = false; // no more steering this step
                        } else if ((input & LEFT) && sk->canGetOff(true)) {
                            goal = Snowmobile::STATE_GET_OFF_L;
                            sk->speed = 0;
                            sk->control = false; // no more steering this step
                        }
                    } else if (input & LEFT)
                        goal = Snowmobile::STATE_LEFT;
                    else if (input & RIGHT)
                        goal = Snowmobile::STATE_RIGHT;
                    else if (input & (BACK | FORTH))
                        goal = Snowmobile::STATE_SIT;
                    break;
                default : ;
            }
            animation.setState(goal);
        }

        s = animation.state;
        bool lastFrame = animation.frameIndex >= animation.framesCount - 1;
        bool getOff = (s == Snowmobile::STATE_GET_OFF_L || s == Snowmobile::STATE_GET_OFF_R) && lastFrame;
        bool letGo  = s == Snowmobile::STATE_LET_GO && (sk->y == sk->floor || lastFrame);

        Controller::updateAnimation(true);

        if (animation.state == Snowmobile::STATE_FALLOFF) {
            angle.x = angle.z = 0.0f;
        } else {
            pos       = sk->pos;
            roomIndex = sk->getRoomIndex();
            if (sk->drive >= 0)
                angle = sk->angle;
            else
                angle = vec3(0.0f, sk->angle.y, 0.0f);
        }
        velocity = vec3(0.0f);

        if (!dead && sk->drive >= 0 && sk->isArmed())
            skidooGuns();

        if (dead)
            sk->animation.setAnim(Snowmobile::ANIM_DEAD);
        else
            sk->syncAnim(animation.index, animation.frameIndex);

        checkTrigger(this, false);
        game->checkTrigger(sk, true);
        updateLights();

        if (camera->mode == ICamera::MODE_FOLLOW)
            camera->setAngle(-20, 0);

        if (getOff)
            dismountSkidoo();
        else if (letGo)
            letGoSkidoo();
    }

// TR3 quadbike
    int quadGetOn(Quadbike *q) {
        if (!(input & ACTION) || !emptyHands() || health <= 0.0f || q->driver || !q->isCollider())
            return 0;
        if ((stand != STAND_GROUND && stand != STAND_WADE) || isCrouchState() || onMonkey || isLadderState())
            return 0;

        TR::Level::FloorInfo info;
        getFloorInfo(q->getRoomIndex(), q->pos, info);
        if (info.floor == TR::NO_FLOOR * 256.0f)
            return 0;

        float rot = shortAngle(angle.y, q->angle.y); // quadbike - Lara
        if (rot < -PI * 0.25f && rot > -PI * 0.75f)
            return Quadbike::ANIM_GET_ON_L;
        if (rot > PI * 0.25f && rot < PI * 0.75f)
            return Quadbike::ANIM_GET_ON_R;
        return 0;
    }

    void mountQuad(Quadbike *q, int anim) {
        // TR3 shares slot 11 (LARA_UPV) for Lara's active level vehicle animations
        const TR::Model *model = getLaraModel(TR::Entity::LARA_UPV);
        if (!model) return;

        quad = q;
        quad->mount(this);

        animation.setModel(model);
        animation.setAnim(anim);

        pos       = quad->pos;
        angle     = vec3(0.0f, quad->angle.y, 0.0f);
        roomIndex = quad->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
    }

    void dismountQuad(bool waterBail = false) {
        int s = animation.state;
        angle.x = angle.z = 0.0f;
        if (waterBail) {
            pos       = quad->pos;
            roomIndex = quad->getRoomIndex();
        } else {
            angle.y += (s == Quadbike::STATE_GET_OFF_L) ? PI * 0.5f : -PI * 0.5f;
            pos -= vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * float(QUAD_GET_OFF_DIST);
        }

        quad->dismount();
        quad = NULL;

        animation.setModel(animModel);
        if (waterBail) {
            animation.setAnim(ANIM_UNDERWATER);
            stand = STAND_UNDERWATER;
        } else {
            animation.setAnim(ANIM_STAND);
            stand = STAND_GROUND;
        }
        velocity = vec3(0.0f);
        speed    = 0.0f;
        updateRoom();
    }

    void updateQuad() {
        lastInput = input;
        input = getInput();
        if (!quad) // fly cheat took her off in getInput
            return;

        Quadbike *q = quad;
        if (q->isSubmerged()) {
            // tomb3 quadbike.cpp:1167-1172: entering water or swamp explodes the quadbike and kills Lara
            bool inWater = q->getRoom().flags.water;
            q->explode();
            dismountQuad(inWater);
            hit(LARA_MAX_HEALTH + 1.0f, q, TR::HIT_EXPLOSION);
            return;
        }

        int  s        = animation.state;
        bool mounting = animation.index == Quadbike::ANIM_GET_ON_L || animation.index == Quadbike::ANIM_GET_ON_R;
        bool dismount = s == Quadbike::STATE_GET_OFF_L || s == Quadbike::STATE_GET_OFF_R;
        bool dead     = health <= 0.0f || s == Quadbike::STATE_DEATH || s == Quadbike::STATE_FALLOFF || s == Quadbike::STATE_FALL_DEATH;
        bool hitState = s >= Quadbike::STATE_HIT_L && s <= Quadbike::STATE_HIT_B;

        q->control = !mounting && !dismount && !dead;

        if (q->y < q->floor - 256 && q->fallSpeed > 0 && s != Quadbike::STATE_FALL && s != Quadbike::STATE_LAND && !dead) {
            animation.setAnim(Quadbike::ANIM_FALL);
            q->goal = Quadbike::STATE_FALL;
        } else if (q->collide && !dead && !mounting && !dismount && s != Quadbike::STATE_FALL && s != Quadbike::STATE_LAND) {
            if (!hitState) {
                animation.setAnim(q->collide);
                q->goal = q->collide;
            }
            q->collide = 0;
        } else {
            int &goal = q->goal;
            int  pid   = camera->cameraIndex;
            bool gas   = (input & ACTION) != 0;
            bool brake = (input & JUMP) != 0;
            bool roll  = (input & (FORTH | BACK)) == (FORTH | BACK) || Input::state[pid][cRoll];
            bool offL  = (input & LEFT)  != 0 || Input::state[pid][cLeft];
            bool offR  = (input & RIGHT) != 0 || Input::state[pid][cRight];

            switch (s) {
                case Quadbike::STATE_DRIVE :
                    if (dead)
                        goal = Quadbike::STATE_DEATH;
                    else if (q->speed == 0 && !gas && !brake && !(input & (LEFT | RIGHT | DASH)))
                        goal = Quadbike::STATE_STILL;
                    else if (q->speed < 0)
                        goal = Quadbike::STATE_REVERSE;
                    else if (input & LEFT)
                        goal = Quadbike::STATE_LEFT;
                    else if (input & RIGHT)
                        goal = Quadbike::STATE_RIGHT;
                    else
                        goal = Quadbike::STATE_DRIVE;
                    break;
                case Quadbike::STATE_LEFT :
                    if (!(input & LEFT))
                        goal = (q->speed == 0) ? Quadbike::STATE_STILL : Quadbike::STATE_DRIVE;
                    break;
                case Quadbike::STATE_RIGHT :
                    if (!(input & RIGHT))
                        goal = (q->speed == 0) ? Quadbike::STATE_STILL : Quadbike::STATE_DRIVE;
                    break;
                case Quadbike::STATE_REVERSE :
                    if (q->speed >= 0)
                        goal = Quadbike::STATE_DRIVE;
                    break;
                case Quadbike::STATE_FALL :
                    if (q->fallSpeed <= 0 || q->leftFall <= 0 || q->rightFall <= 0) {
                        if (q->fallSpeed > QUAD_FATAL_FALL && level->id != TR::LVL_TR3_HOUSE) {
                            q->explode();
                            dismountQuad(false);
                            hit(LARA_MAX_HEALTH + 1.0f, q, TR::HIT_EXPLOSION);
                            return;
                        } else {
                            goal = Quadbike::STATE_LAND;
                        }
                    } else if (q->fallSpeed > QUAD_FATAL_FALL && level->id != TR::LVL_TR3_HOUSE) {
                        health = 0.0f;
                        goal   = Quadbike::STATE_FALL_DEATH;
                    }
                    break;
                case Quadbike::STATE_LAND :
                    goal = (q->speed == 0) ? Quadbike::STATE_STILL : Quadbike::STATE_DRIVE;
                    break;
                case Quadbike::STATE_STILL :
                    if (dead) {
                        goal = Quadbike::STATE_DEATH;
                        break;
                    }
                    goal = Quadbike::STATE_STILL;
                    if (roll && q->speed == 0) {
                        if (offR && q->canGetOff(false)) {
                            goal       = Quadbike::STATE_GET_OFF_R;
                            q->speed   = 0;
                            q->control = false;
                        } else if (offL && q->canGetOff(true)) {
                            goal       = Quadbike::STATE_GET_OFF_L;
                            q->speed   = 0;
                            q->control = false;
                        }
                    } else if (gas || brake || q->speed != 0) {
                        goal = Quadbike::STATE_DRIVE;
                    }
                    break;
                default :
                    if (hitState)
                        goal = Quadbike::STATE_DRIVE;
                    break;
            }
            animation.setState(goal);
        }

        Controller::updateAnimation(true);

        s = animation.state;
        int  fr     = max(int(animation.anims[animation.index].frameRate), 1);
        bool getOff = (s == Quadbike::STATE_GET_OFF_L || s == Quadbike::STATE_GET_OFF_R) && animation.frameIndex >= animation.framesCount - fr;

        pos       = q->pos;
        roomIndex = q->getRoomIndex();
        if (mounting || dismount || s == Quadbike::STATE_FALLOFF)
            angle = vec3(0.0f, q->angle.y, 0.0f);
        else
            angle = q->angle;
        velocity = vec3(0.0f);

        q->syncAnim(animation.index, animation.frameIndex);

        checkTrigger(this, false);
        game->checkTrigger(q, true);
        updateLights();

        if (camera->mode == ICamera::MODE_FOLLOW)
            camera->setAngle(-20, 0);

        if (getOff)
            dismountQuad(false);
    }

// TR3 Crash Site mounted cannon (BigGunControl)
    void mountBigGun(BigGun *bg) {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_UPV);
        if (!model) return;
        bigGun = bg;
        bigGun->mount(this);
        animation.setModel(model);
        animation.setAnim(0);
        pos             = bg->pos;
        angle           = vec3(0.0f, bg->angle.y, 0.0f);
        roomIndex       = bg->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
    }

    void dismountBigGun() {
        if (!bigGun) return;
        bigGun->dismount();
        bigGun = NULL;
        animation.setModel(animModel);
        animation.setAnim(ANIM_STAND);
        angle.x  = angle.z = 0.0f;
        velocity = vec3(0.0f);
        speed    = 0.0f;
        stand    = STAND_GROUND;
        updateRoom();
    }

    void updateBigGun() {
        lastInput = input;
        input = getInput();
        if (!bigGun) return;

        BigGun *bg = bigGun;
        if (bg->fireCount > 0.0f)
            bg->fireCount = max(0.0f, bg->fireCount - Core::deltaTime);

        bool rollInput = (input & (FORTH | BACK)) == (FORTH | BACK) || Input::state[camera->cameraIndex][cRoll];
        bg->tickAccum += Core::deltaTime * 30.0f;
        while (bg->tickAccum >= 1.0f) {
            bg->tickAccum -= 1.0f;
            if (bg->gunFlags & 1) {
                if (health <= 0.0f || rollInput) {
                    bg->gunFlags = 2;
                } else if ((input & ACTION) && bg->fireCount <= 0.0f) {
                    bg->fireRocket();
                    bg->fireCount = 26.0f / 30.0f;
                } else {
                    if (input & LEFT) {
                        if (bg->rotYAdd > 0) bg->rotYAdd >>= 1;
                        bg->rotYAdd = max(-64, bg->rotYAdd - 8);
                    } else if (input & RIGHT) {
                        if (bg->rotYAdd < 0) bg->rotYAdd >>= 1;
                        bg->rotYAdd = min(64, bg->rotYAdd + 8);
                    } else {
                        bg->rotYAdd -= bg->rotYAdd >> 2;
                        if (abs(bg->rotYAdd) < 8) bg->rotYAdd = 0;
                    }
                    bg->rotY = clamp(bg->rotY + (bg->rotYAdd >> 2), -544, 544);
                    if (abs(bg->rotY) >= 544) bg->rotYAdd = 0;

                    if ((input & FORTH) && bg->rotX < 59)
                        bg->rotX++;
                    else if ((input & BACK) && bg->rotX > 0)
                        bg->rotX--;
                }
            } else if (bg->gunFlags & 2) {
                if (bg->rotX < 30) bg->rotX++;
                else if (bg->rotX > 30) bg->rotX--;
                else {
                    animation.setAnim(1);
                    bg->gunFlags = 4;
                }
            }
        }

        if (animation.state == BigGun::STATE_UPDOWN) {
            animation.setAnim(2, -bg->rotX);
            bg->syncAnim(2, bg->rotX);
            if (!(bg->gunFlags & 6))
                bg->gunFlags = 1;
        } else {
            updateAnimation(true);
            bg->syncAnim(animation.index, animation.frameIndex);
            if ((bg->gunFlags & 4) && (animation.isEnded || animation.state != BigGun::STATE_GETOFF)) { // it goes on into getting on
                dismountBigGun();
                return;
            }
        }

        bg->angle.y = bg->startAngleY + float(bg->rotY * 45) * (PI * 2.0f / 65536.0f);
        pos         = bg->pos;
        angle       = vec3(0.0f, bg->angle.y, 0.0f);
        roomIndex   = bg->getRoomIndex();
        updateLights();
        if (camera->mode == ICamera::MODE_FOLLOW)
            camera->setAngle(-15, 0);
    }

// TR3 Madubu Gorge kayak (KayakControl)
    void mountKayak(Kayak *ky, int side) {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_UPV);
        if (!model) return;
        kayak = ky;
        kayak->mount(this);
        animation.setModel(model);
        animation.setAnim(side > 0 ? Kayak::ANIM_CLIMBIN_R : Kayak::ANIM_CLIMBIN_L);
        pos             = ky->pos;
        angle           = vec3(0.0f, ky->angle.y, 0.0f);
        roomIndex       = ky->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
    }

    // back into the kayak of the save, once all the items are read
    void restoreKayak() {
        int index = kayakSaved - 1;
        kayakSaved = 0;
        if (index < 0 || index >= level->entitiesBaseCount)
            return;
        TR::Entity::Type type = level->entities[index].type;
        if (type == TR::Entity::VEHICLE_MINECART || type == TR::Entity::HYDRO_PROPELLER) {
            Ride *r = (Ride*)level->entities[index].controller;
            if (r && r->hasSave) {
                velocity = vec3(0.0f);
                mountRide(r, 0);
                if (ride)
                    ride->restore(ride->saved);
            }
            return;
        }
        if (type != TR::Entity::VEHICLE_KAYAK)
            return;
        vec3 motion = velocity;
        velocity = vec3(0.0f);
        Kayak *ky = (Kayak*)level->entities[index].controller;
        if (!ky)
            return;
        mountKayak(ky, 1);
        if (!kayak)
            return;
        animation.setAnim(Kayak::ANIM_POSE);
        kayak->restore(motion);
    }

    void dismountKayak(int dirSign) {
        if (!kayak) return;
        angle.x = angle.z = 0.0f;
        angle.y += (dirSign < 0) ? -PI * 0.5f : PI * 0.5f;
        pos     += vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * 400.0f;
        kayak->dismount();
        kayak = NULL;
        animation.setModel(animModel);
        animation.setAnim(ANIM_FALL_FORTH);
        velocity = vec3(0.0f);
        speed    = 0.0f;
        stand    = STAND_AIR;
        updateRoom();
    }

    void updateKayak() {
        lastInput = input;
        input = getInput();
        if (!kayak) return;

        Kayak *ky = kayak;
        ky->trackFrame(animation.index, animation.frameIndex);
        ky->turnDir = 0;
        bool moving     = ky->vel != 0 || ky->curVelX != 0 || ky->curVelZ != 0;
        int  pid        = camera->cameraIndex;
        bool rollInput  = (input & (FORTH | BACK)) == (FORTH | BACK) || Input::state[pid][cRoll];
        int  exitSide   = 0;
        if (rollInput) { // she stops paddling to get out, getInput drops the arrows for the roll key
            if ((input & LEFT) || Input::state[pid][cLeft])
                exitSide = -1;
            else if ((input & RIGHT) || Input::state[pid][cRight])
                exitSide = 1;
            input &= ~(FORTH | BACK | LEFT | RIGHT);
        }
        bool stepLInput = (input & (WALK | LEFT))  == (WALK | LEFT);
        bool stepRInput = (input & (WALK | RIGHT)) == (WALK | RIGHT);

    // the paddle is in the water at these frames, they are checked before the state (and the frame) changes
        bool stroke      = ky->passedFrame(7);
        bool strokeBackL = animation.index == Kayak::ANIM_BACK && ky->passedFrame(8);
        bool strokeBackR = animation.index == Kayak::ANIM_BACK && ky->passedFrame(31);

        if (health <= 0.0f && animation.state != Kayak::STATE_DEATHIN) // no state leads there
            animation.setAnim(Kayak::ANIM_DEATH);

        switch (animation.state) {
            case Kayak::STATE_POSE :
                if (rollInput) {
                    if (exitSide && ky->canGetOut(exitSide)) { // she puts the paddle down first
                        ky->exitSide = exitSide;
                        animation.setState(Kayak::STATE_JUMPOUT);
                    }
                } else if (input & FORTH) {
                    ky->forwardMode = true;
                    ky->turnMode    = false;
                    animation.setState(Kayak::STATE_RIGHT);
                } else if (input & BACK) {
                    animation.setState(Kayak::STATE_BACK);
                } else if (stepLInput && moving) { // before the strokes, the walk key comes with the same arrows
                    animation.setState(Kayak::STATE_TURNL);
                } else if (stepRInput && moving) {
                    animation.setState(Kayak::STATE_TURNR);
                } else if (input & (LEFT | RIGHT)) {
                    ky->forwardMode = false;
                    ky->turnMode    = ky->vel == 0; // turns on the spot
                    animation.setState((input & LEFT) ? Kayak::STATE_LEFT : Kayak::STATE_RIGHT);
                }
                break;

            case Kayak::STATE_LEFT :
            case Kayak::STATE_RIGHT : {
                bool left = animation.state == Kayak::STATE_LEFT;
                int  side = input & (left ? LEFT : RIGHT);

                if (!ky->forwardMode) {
                    if (!side)
                        animation.setState(Kayak::STATE_POSE);
                } else if (!(input & FORTH)) {
                    animation.setState(Kayak::STATE_POSE);
                } else if (!side || ky->strokes >= 2) // two strokes on the side she steers from, one on the other
                    animation.setState(left ? Kayak::STATE_RIGHT : Kayak::STATE_LEFT);

                if (stroke)
                    ky->stroke(left ? -1 : 1);
                break;
            }

            case Kayak::STATE_BACK :
                if (!(input & BACK))
                    animation.setState(Kayak::STATE_POSE);
                if (strokeBackL || strokeBackR) {
                    ky->rot += strokeBackL ? 0x800000 : -0x800000;
                    ky->vel -= 0x180000;
                }
                break;

            case Kayak::STATE_TURNL :
                if (!stepLInput || !moving)
                    animation.setState(Kayak::STATE_POSE);
                else if (animation.index == Kayak::ANIM_TURNL)
                    ky->turnDir = -1;
                break;

            case Kayak::STATE_TURNR :
                if (!stepRInput || !moving)
                    animation.setState(Kayak::STATE_POSE);
                else if (animation.index == Kayak::ANIM_TURNR)
                    ky->turnDir = 1;
                break;

            case Kayak::STATE_CLIMBIN :
                if (animation.index == Kayak::ANIM_SIT_DOWN && ky->passedFrame(24))
                    ky->paddle = true;
                break;

            case Kayak::STATE_JUMPOUT :
                if (ky->passedFrame(27))
                    ky->paddle = false;
                animation.setState(ky->exitSide < 0 ? Kayak::STATE_CLIMBOUTL : Kayak::STATE_CLIMBOUTR);
                break;

            case Kayak::STATE_CLIMBOUTL :
                if (animation.frameIndex >= 83 || animation.isEnded) {
                    dismountKayak(-1);
                    return;
                }
                break;

            case Kayak::STATE_CLIMBOUTR :
                if (animation.frameIndex >= 83 || animation.isEnded) {
                    dismountKayak(1);
                    return;
                }
                break;
        }

        updateAnimation(true);
        ky->syncAnim(animation.index, animation.frameIndex);

        pos       = ky->pos + vec3(0.0f, 32.0f, 0.0f);
        angle     = vec3(ky->angle.x, ky->angle.y, ky->angle.z * 0.5f);
        roomIndex = ky->getRoomIndex();

        checkTrigger(this, false);
        game->checkTrigger(ky, true);
        updateLights();

        if (camera->mode == ICamera::MODE_FOLLOW)
            camera->setAngle(-30, 0);
    }

// TR3 mine cart and propeller
    void mountRide(Ride *r, int anim) {
        const TR::Model *model = getLaraModel(TR::Entity::LARA_UPV);
        if (!model) return;
        ride = r;
        ride->mount(this);
        animation.setModel(model);
        animation.setAnim(anim);
        pos             = r->pos;
        angle           = vec3(0.0f, r->angle.y, 0.0f);
        roomIndex       = r->getRoomIndex();
        velocity        = vec3(0.0f);
        collisionOffset = vec3(0.0f);
        flowVelocity    = vec3(0.0f);
        speed           = 0.0f;
        stand           = STAND_GROUND;
        hitDir          = -1;
        ride->begin(this);
    }

    // she goes on by herself with an animation of her own
    void leaveRide(const vec3 &p, float angleY, int anim, Stand newStand) {
        if (!ride) return;
        roomIndex = ride->getRoomIndex();
        ride->dismount();
        ride = NULL;
        animation.setModel(animModel);
        animation.setAnim(anim);
        pos      = p;
        angle    = vec3(0.0f, angleY, 0.0f);
        velocity = vec3(0.0f);
        speed    = 0.0f;
        stand    = newStand;
        updateRoom();
    }

    void updateRide() {
        lastInput = input;
        input = getInput();
        if (!ride) return;

        Ride *r = ride;
        r->stepTime += Core::deltaTime;
        for (int i = 0; i < 4 && r->stepTime >= 1.0f / 30.0f - EPS; i++) {
            r->stepTime = max(0.0f, r->stepTime - 1.0f / 30.0f);
            r->keepLast();
            r->trackFrame(animation.index, animation.frameIndex);
            r->tick(this);
            if (!ride) return;
        }

        updateAnimation(true);
        if (!ride) return;
        r->syncAnim(animation.index, animation.frameIndex);
        r->place();

        pos       = r->pos;
        angle     = r->angle;
        roomIndex = r->getRoomIndex();

        checkTrigger(this, false);
        updateLights();
        if (ride)
            r->follow(this);
    }

    Zipline* getZipline() {
        for (int i = 0; i < level->entitiesCount; i++) {
            TR::Entity &e = level->entities[i];
            if (!e.controller || e.type != TR::Entity::ZIPLINE_HANDLE)
                continue;

            Zipline *z = (Zipline*)e.controller;
            if (!z->riding && checkInteraction(z, &TR::Limits::ZIPLINE, true))
                return z;
        }
        return NULL;
    }

    // let go of the zipline handle, keeping the slide speed
    void releaseZipline() {
        float speed = zipline->speed;
        zipline = NULL;
        if (state != STATE_DEATH_SLIDE)
            return;
        animation.setAnim(animZiplineFall());
        angleExt   = angle.y;
        velocity   = getDir() * speed;
        velocity.y = speed * 0.25f;
    }

    Block* getBlock() {
        for (int i = 0; i < level->entitiesCount; i++) {
            TR::Entity &e = level->entities[i];
            if (!e.controller || !e.isBlock())
                continue;

            Block *block = (Block*)e.controller;
            float oldAngle = block->angle.y;
            block->angle.y = angleQuadrant(angle.y, 0.25f) * (PI * 0.5f);

            if (!checkInteraction(block, &TR::Limits::BLOCK, (input & ACTION) != 0)) {
                block->angle.y = oldAngle;
                continue;
            }

            return block;
        }
        return NULL;
    }

    int getTurn() {
        if (state == STATE_FAST_TURN)
            return state;

        bool weaponReady = wpnReady() && !emptyHands();

        if (input & LEFT)  return (state == STATE_TURN_LEFT  && (animation.prev == animation.index || weaponReady)) ? STATE_FAST_TURN : STATE_TURN_LEFT;
        if (input & RIGHT) return (state == STATE_TURN_RIGHT && (animation.prev == animation.index || weaponReady)) ? STATE_FAST_TURN : STATE_TURN_RIGHT;

        ASSERT(false);
        return STATE_STOP;
    }

// TR2+ climbable walls (ladders)
    bool isLadderState() const {
        return state >= STATE_CLIMB_START && state <= STATE_CLIMB_DOWN;
    }

    // Lara's sector is flagged as having a climbable wall in the direction she faces
    bool getClimbStatus() {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);
        return (info.climb & (1 << angleQuadrant(angle.y, 0.25f))) != 0;
    }

    // floor for the ladder tests, bridges and trapdoors count as in the original (GetHeight)
    int getClimbFloor(int16 &room, int x, int y, int z, int sy) {
        vec3 p = vec3(float(x), float(sy), float(z));
        TR::Room::Sector *sector = level->getSector(room, p);

    // in a wall there is no floor: the tilt of the floor data of a wall sector doesn't count (as in the original), with
    // it the wall over the hands seemed to be a ledge with no room on it and Lara stopped halfway up the ladder
        const TR::Room::Sector *low = sector;
        while (low->roomBelow != TR::NO_ROOM && !level->isSolidFloorTriangle(low, x, z)) {
            TR::Room &below = level->rooms[low->roomBelow];
            low = below.getSector((x - below.info.x) / 1024, (z - below.info.z) / 1024);
        }
        if (low->floor == TR::NO_FLOOR)
            return CLIMB_NO_HEIGHT;

        p.y = float(y);
        int floor = int(level->getFloor(sector, p));
        if (floor == CLIMB_NO_HEIGHT)
            return floor;

        TR::Level::FloorInfo info;
        getFloorInfo(room, p, info);
        return min(floor, int(info.floor));
    }

    // the ceiling of the room and of the objects in it: a closed trap door over a ladder stops the climb (as in the
    // original: GetCeiling takes the ceiling of the objects of the triggers, TrapDoorCeiling)
    int getClimbCeiling(int16 &room, int x, int y, int z) {
        vec3 p = vec3(float(x), float(y), float(z));
        TR::Room::Sector *sector = level->getSector(room, p);

    // in a wall there is no ceiling: the tilt of the floor data of a wall sector doesn't count (as in the original
    // TR3 GetCeiling; TR1 and TR2 took it, so a ladder by such a wall seemed to end at the feet and Lara let go of it)
        const TR::Room::Sector *top = sector;
        while (top->roomAbove != TR::NO_ROOM && !level->isSolidCeilingTriangle(top, x, z)) {
            TR::Room &above = level->rooms[top->roomAbove];
            top = above.getSector((x - above.info.x) / 1024, (z - above.info.z) / 1024);
        }
        if (top->ceiling == TR::NO_FLOOR)
            return CLIMB_NO_HEIGHT;

        int ceiling = int(level->getCeiling(sector, p));

        TR::Level::FloorInfo info;
        getFloorInfo(room, p, info);
        return max(ceiling, int(info.ceiling));
    }

    // probe points for the wall Lara faces: (x, z) is the last unit in front of the wall, (x + dx, z + dz) is inside the wall
    void getClimbProbe(int right, int &x, int &z, int &dx, int &dz) {
        int px = int(pos.x);
        int pz = int(pos.z);
        int sx = px & ~1023;
        int sz = pz & ~1023;
        dx = dz = 0;
        switch (angleQuadrant(angle.y, 0.25f)) {
            case 0  : x = px + right; z = sz + 1023; dz =  CLIMB_WALL_DEPTH; break;
            case 1  : x = sx + 1023;  z = pz - right; dx =  CLIMB_WALL_DEPTH; break;
            case 2  : x = px - right; z = sz;         dz = -CLIMB_WALL_DEPTH; break;
            default : x = sx;         z = pz + right; dx = -CLIMB_WALL_DEPTH; break;
        }
    }

    // checks the wall part from "origin" to "origin + height" relative to Lara at the "right" side offset
    // returns 1 if it can be climbed, -1 if Lara can only hang on its top and 0 if it's blocked
    // shift returns vertical correction to fit hands and feet
    // climbStatus: the climbable flag to use, -1 to take it at the current position
    int testClimbPos(int right, int origin, int height, int &shift, int climbStatus = -1) {
        shift = 0;
        if (climbStatus == -1)
            climbStatus = getClimbStatus();
        if (!climbStatus)
            return 0;

        int x, z, dx, dz;
        getClimbProbe(right, x, z, dx, dz);
        int y = int(pos.y) + origin;

    // free space in front of the wall
        int16 room = getRoomIndex();
        int floor = getClimbFloor(room, x, y, z, y - 128);
        if (floor == CLIMB_NO_HEIGHT)
            return 0;

        floor -= y + height + 128;
        if (floor < -CLIMB_SHIFT)
            return 0;
        if (floor < 0)
            shift = floor;

        int ceiling = getClimbCeiling(room, x, y, z) - y;
        if (ceiling > CLIMB_SHIFT)
            return 0;
        if (ceiling > 0) {
            if (shift)
                return 0;
            shift = ceiling;
        }

        bool canHang = height + floor >= CLIMB_HANG;

    // the wall itself
        x += dx;
        z += dz;

        int wallFloor = getClimbFloor(room, x, y, z, y);
        if (wallFloor != CLIMB_NO_HEIGHT)
            wallFloor -= y;

        if (wallFloor > CLIMB_SHIFT) { // the wall ends below the hands
            ceiling = getClimbCeiling(room, x, y, z) - y;
            if (ceiling >= CLIMB_HEIGHT)
                return 1;
            if (ceiling > CLIMB_HEIGHT - CLIMB_SHIFT) {
                if (shift > 0)
                    return canHang ? -1 : 0;
                shift = ceiling - CLIMB_HEIGHT;
                return 1;
            }
            if (ceiling > 0)
                return canHang ? -1 : 0;
            if (ceiling > -CLIMB_SHIFT && canHang && shift <= 0) {
                shift = min(shift, ceiling);
                return -1;
            }
            return 0;
        }

        if (wallFloor > 0) {
            if (shift < 0)
                return 0;
            shift = max(shift, wallFloor);
        }

    // a gap in the wall at the feet level
        room = getRoomIndex();
        getClimbCeiling(room, x - dx, y + height, z - dz);
        ceiling = getClimbCeiling(room, x, y + height, z);
        if (ceiling == CLIMB_NO_HEIGHT)
            return 1;
        ceiling -= y;
        if (ceiling <= wallFloor || ceiling >= CLIMB_HEIGHT)
            return 1;
        if (ceiling > CLIMB_HEIGHT - CLIMB_SHIFT) {
            if (shift > 0)
                return canHang ? -1 : 0;
            shift = ceiling - CLIMB_HEIGHT;
            return 1;
        }
        return canHang ? -1 : 0;
    }

    // checks the wall above Lara's hands while climbing up
    // returns 1 if it can be climbed, -1 if there is a ledge to climb out on and 0 if it's blocked
    int testClimbUpPos(int right, int &shift, int &ledge) {
        shift = ledge = 0;

        int x, z, dx, dz;
        getClimbProbe(right, x, z, dx, dz);
        int y = int(pos.y) - CLIMB_HEIGHT - 256;

        int16 room = getRoomIndex();
        int ceiling = getClimbCeiling(room, x, y, z) + 256 - y;
        if (ceiling > CLIMB_SHIFT)
            return 0;
        if (ceiling > 0)
            shift = ceiling;

        x += dx;
        z += dz;

        int floor = getClimbFloor(room, x, y, z, y);
        if (floor == CLIMB_NO_HEIGHT) {
            ledge = CLIMB_NO_HEIGHT;
            return 1;
        }

        floor -= y;
        ledge = floor;

        if (floor > 128) { // the wall ends, check the space on top of it
            ceiling = getClimbCeiling(room, x, y, z) - y;
            if (ceiling >= CLIMB_HEIGHT)
                return 1;
            if (floor - ceiling > LARA_HEIGHT) {
                shift = floor;
                return -1;
            }
            return 0;
        }

        if (floor > 0)
            shift = max(shift, floor);

        room = getRoomIndex();
        getClimbCeiling(room, x - dx, y + CLIMB_HEIGHT, z - dz);
        ceiling = getClimbCeiling(room, x, y + CLIMB_HEIGHT, z) - y;
        return (ceiling <= floor || ceiling >= CLIMB_HEIGHT) ? 1 : 0;
    }

    // corrections of the left and the right hand should point to the same direction, take the biggest one
    static bool mergeClimbShift(int shiftR, int shiftL, int &shift) {
        shift = shiftL;
        if (shiftR) {
            if (shiftL) {
                if ((shiftR < 0) != (shiftL < 0))
                    return false;
                if ((shiftR < 0 && shiftR < shiftL) || (shiftR > 0 && shiftR > shiftL))
                    shift = shiftR;
            } else
                shift = shiftR;
        }
        return true;
    }

    // Lara can put her feet on the wall
    bool testClimbStance() {
        int shiftR, shiftL, shift;
        if (testClimbPos(  int(LARA_RADIUS) + CLIMB_WIDTH_R,  -700, 512, shiftR) != 1) return false;
        if (testClimbPos(-(int(LARA_RADIUS) + CLIMB_WIDTH_L), -700, 512, shiftL) != 1) return false;
        if (!mergeClimbShift(shiftR, shiftL, shift)) return false;
        pos.y += shift;
        return true;
    }

    // Lara can hang on the wall with the hands at "origin" (relative to her position) and the body of "height"
    bool testLadderHang(int origin, int height) {
        if (!getClimbStatus() || velocity.y < 0.0f)
            return false;

        int shift;
        if (!testClimbPos( int(LARA_RADIUS), origin, height, shift)) return false;
        if (!testClimbPos(-int(LARA_RADIUS), origin, height, shift)) return false;

        int res = testClimbPos(0, origin, height, shift);
        if (res == -1)
            pos.y += shift;
        return res != 0;
    }

    // switch from climbing up or down to the climb stance, "yShift" is the height already passed by the climbing animation
    bool stopLadder(int yShift) {
        int index = animation.index;
        animation.setState(STATE_CLIMB_START);
        if (animation.index == index)
            return false; // not the right frame to stop, try it on the next one
        pos.y += yShift;
        return true;
    }

    // the climbing animation can be stopped every half of its cycle
    bool getLadderStep(int dir, int &yShift) {
        int frame = animation.frameIndex;
        if (frame <= 1)
            yShift = 0;
        else if (frame >= 28 && frame <= 30)
            yShift = dir * 256;
        else if (frame >= 57)
            yShift = dir * 512;
        else
            return false;
        return true;
    }

    int getStateLadder() {
        int shift, shiftR, shiftL, ledgeR, ledgeL, resR, resL, yShift;
        int right =   int(LARA_RADIUS) + CLIMB_WIDTH_R;
        int left  = -(int(LARA_RADIUS) + CLIMB_WIDTH_L);

        switch (state) {
            case STATE_CLIMB_START : {
                if (animation.index != ANIM_LADDER_IDLE)
                    return state;

                if (climbGoal != -1) {
                    int goal = climbGoal;
                    climbGoal = -1;
                    return goal;
                }

                if (input & FORTH) {
                    resR = testClimbUpPos(right, shiftR, ledgeR);
                    resL = testClimbUpPos(left,  shiftL, ledgeL);
                    if (!resR || !resL)
                        return state;

                    if (resR < 0 || resL < 0) { // climb out on the ledge
                        if (abs(ledgeL - ledgeR) > 120)
                            return state;
                        pos.y += (ledgeL + ledgeR) / 2 - 256;
                        return STATE_HANG_UP;
                    }

                    if (!mergeClimbShift(shiftR, shiftL, shift))
                        return state;
                    pos.y += shift;
                    return STATE_CLIMB_UP;
                }

                if (input & BACK) {
                    pos.y += 256;
                    resR = testClimbPos(right, -CLIMB_HEIGHT, CLIMB_HEIGHT, shiftR);
                    resL = testClimbPos(left,  -CLIMB_HEIGHT, CLIMB_HEIGHT, shiftL);
                    pos.y -= 256;
                    if (!resR || !resL || !mergeClimbShift(shiftR, shiftL, shift))
                        return state;

                    if (resR == 1 && resL == 1) {
                        pos.y += shift;
                        return STATE_CLIMB_DOWN;
                    }
                    return STATE_HANG; // the wall ends, hang on it
                }

                if (input & LEFT)  return STATE_CLIMB_LEFT;
                if (input & RIGHT) return STATE_CLIMB_RIGHT;
                if (input & JUMP)  return STATE_BACK_JUMP;
                return state;
            }

            case STATE_CLIMB_UP : {
                if (animation.index != ANIM_LADDER_UP || !getLadderStep(-1, yShift))
                    return state;

                pos.y += yShift - 256;
                resR = testClimbUpPos(right, shiftR, ledgeR);
                resL = testClimbUpPos(left,  shiftL, ledgeL);
                pos.y -= yShift - 256;

                if (resR && resL && (input & FORTH)) {
                    if (resR > 0 && resL > 0)
                        return state; // keep climbing
                // the ledge on top, stop and climb out on it
                    if (stopLadder(yShift) && abs(ledgeR - ledgeL) <= 120) {
                        pos.y += (ledgeR + ledgeL) / 2 - 256;
                        climbGoal = STATE_HANG_UP;
                    }
                    return state;
                }

                stopLadder(yShift);
                return state;
            }

            case STATE_CLIMB_DOWN : {
                if (animation.index != ANIM_LADDER_DOWN || !getLadderStep(1, yShift))
                    return state;

                pos.y += yShift + 256;
                resR = testClimbPos(right, -CLIMB_HEIGHT, CLIMB_HEIGHT, shiftR);
                resL = testClimbPos(left,  -CLIMB_HEIGHT, CLIMB_HEIGHT, shiftL);
                pos.y -= yShift + 256;

                if (!resR || !resL || !(input & BACK) || !mergeClimbShift(shiftR, shiftL, shift)) {
                    stopLadder(yShift);
                    return state;
                }

                if (resR < 0 || resL < 0) { // the wall ends, hang on it
                    pos.y += yShift;
                    animation.setAnim(ANIM_LADDER_IDLE);
                    climbGoal = STATE_HANG;
                    return state;
                }

                return state; // keep climbing
            }

            case STATE_CLIMB_LEFT  :
                return (input & LEFT)  ? state : STATE_CLIMB_START;
            case STATE_CLIMB_RIGHT :
                return (input & RIGHT) ? state : STATE_CLIMB_START;
        }

        return state;
    }

    // sideways climbing, the hands should stay on the wall
    void moveLadder() {
        if (state != STATE_CLIMB_LEFT && state != STATE_CLIMB_RIGHT)
            return;

        // as in the original the climbable flag of the sector Lara starts the step in counts,
        // so she can step off the end of the ladder onto the floor beside it (and step back)
        bool climbStatus = getClimbStatus();

        vec3 opos = pos;
        vec3 vel  = velocity * Core::deltaTime * 30.0f;
        pos.x += vel.x;
        pos.z += vel.z;

        climbStatus |= getClimbStatus();

        int shift;
        int right = (state == STATE_CLIMB_LEFT) ? -(int(LARA_RADIUS) + CLIMB_WIDTH_L) : (int(LARA_RADIUS) + CLIMB_WIDTH_R);
        int res   = testClimbPos(right, -CLIMB_HEIGHT, CLIMB_HEIGHT, shift, climbStatus);

        if (res == 1) {
            pos.y += shift;
            return;
        }

        pos.x = opos.x;
        pos.z = opos.z;

        if (res == -1) { // the wall ends, hang on its top
            animation.setAnim(animation.index);
            animation.setState(STATE_HANG);
        } else
            animation.setAnim(ANIM_LADDER_IDLE);
    }

    // shimmy on a climbable wall, as in the original only the wall behind the hands and the body counts, not the ledge height
    // (the hands may be far below its top when the wall is too narrow for the feet)
    void moveLadderHang() {
        vec3 opos = pos;
    // she goes level along the wall: the velocity follows the slope of the floor on top of it, however far over her
    // hands, and going up it testLadderHang took her for rising (the original has no fallspeed while she hangs)
        velocity = vec3(sinf(angleExt), 0.0f, cosf(angleExt)) * speed;
        vec3 vel = velocity * Core::deltaTime * 30.0f;
        pos.x += vel.x;
        pos.z += vel.z;

        Box bounds = animation.getBoundingBox(vec3(0.0f), 0);
        if (testLadderHang(int(bounds.min.y), int(bounds.max.y - bounds.min.y)))
            return;

        pos = opos;
        velocity.x = velocity.z = 0.0f;
        animation.setAnim(ANIM_HANG, -21);
    }

    bool checkClimb() {
        if ((input & (FORTH | ACTION)) == (FORTH | ACTION) && !(input & (LEFT | RIGHT)) && (animation.index == ANIM_STAND || animation.index == ANIM_STAND_NORMAL) && emptyHands() && collision.side == Collision::FRONT) { // TODO: get rid of animation.index
            float floor   = collision.info[Collision::FRONT].floor;
            float ceiling = collision.info[Collision::FRONT].ceiling; 

            float h = pos.y - floor;

            int aIndex = animation.index;
            bool canClimb = (floor - ceiling >= LARA_HEIGHT) && (h >= 256);

            if (canClimb && h <= 2 * 256 + 128) {
                aIndex = ANIM_CLIMB_2;
                pos.y  = floor + 512.0f;
            } else if (canClimb && h <= 3 * 256 + 128) {
                aIndex = ANIM_CLIMB_3;
                pos.y  = floor + 768.0f;
            } else if (h > 3 * 128 + 128 && h <= 7 * 256 + 128)
                aIndex = ANIM_CLIMB_JUMP;

            ladderJump = false;

            if (aIndex == animation.index && getClimbStatus()) { // TR2+ climbable wall
                TR::Level::FloorInfo info;
                getFloorInfo(getRoomIndex(), pos, info);
                float space = pos.y - info.ceiling;

                if (h > 7 * 256 + 128 && space >= 1920.0f && stand != STAND_WADE) { // jump to grab the wall
                    ladderJump = true;
                    aIndex = ANIM_CLIMB_JUMP;
                } else if ((h > 1024 || ceiling - pos.y >= 506 - LARA_HEIGHT) && space >= 1280.0f) { // step on it
                    vec3  opos   = pos;
                    float oangle = angle.y;
                    alignToWall(-LARA_RADIUS);
                    if (testClimbStance()) {
                        animation.setState(STATE_CLIMB_START);
                        return true;
                    }
                    pos     = opos;
                    angle.y = oangle;
                }
            }

            if (aIndex != animation.index) {
                alignToWall(-LARA_RADIUS);
                animation.setAnim(aIndex);
                return true;
            }
        }
        return false;
    }

    // TR3: no room to stand up at her place (the body of the stance is as wide as she is)
    bool testKeepDucked() {
        for (int i = 0; i < 5; i++) {
            vec3 p = pos;
            if (i == 1) p.x -= LARA_RADIUS;
            if (i == 2) p.x += LARA_RADIUS;
            if (i == 3) p.z -= LARA_RADIUS;
            if (i == 4) p.z += LARA_RADIUS;
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), p, info);
            if (info.floor - info.ceiling < LARA_HEIGHT && info.floor - pos.y < 256.0f && info.floor - pos.y > -256.0f)
                return true;
        }
        return false;
    }

    // the way on all fours is free: a step of up to 127 up and 255 down, 400 of height, no steep slope
    bool testCrawl(bool back) {
        vec3 p = pos;
        collision = Collision(this, getRoomIndex(), p, vec3(0.0f), vec3(0.0f), LARA_RADIUS * 1.1f, angle.y + (back ? PI : 0.0f), 0, LARA_HEIGHT_DUCK, LARA_CRAWL_ASCENT, LARA_CRAWL_DESCENT, vec2(0.0f), false, true, Collision::NO_CEILING_LIMIT, true);
        return collision.side != Collision::FRONT;
    }

    // TR3: from the hang she climbs up into a crawlspace (the col of the hang, LS_CLIMB_TO_CRAWL of TRX): the ledge
    // 650..850 above her feet with at least 256 less than her height of room over it ahead and at the both sides
    bool testHangToCrawl() {
        vec3 dir  = getDir();
        vec3 side = vec3(dir.z, 0.0f, -dir.x) * LARA_RADIUS;
        vec3 p    = pos + dir * (LARA_RADIUS + 2.0f);
        for (int i = -1; i <= 1; i++) {
            TR::Level::FloorInfo info;
            getLedgeInfo(p + side * float(i), pos.y - LARA_HANG_OFFSET, info);
            float h = info.floor - pos.y;
            if (h <= -850.0f || h >= -650.0f || info.floor - info.ceiling < LARA_HEIGHT - 256)
                return false;
        }
        return !hitStaticHang();
    }

    // TR3: the end of the way back off a crawlspace, she takes the ledge as from the reach (M_CrawlToClimb of TRX)
    // or swings in under a thin one, without an edge there she falls
    int catchCrawlToHang() {
        velocity = vec3(0.0f);
        float hands = pos.y - LARA_HANG_OFFSET;
        vec3  opos  = pos;
        alignToWall(-LARA_RADIUS);
        TR::Level::FloorInfo info;
        getLedgeInfo(pos + getDir() * (LARA_RADIUS + 2.0f), hands, info);
        if (fabsf(info.floor - hands) < 256.0f && int(info.floor) != int(info.ceiling)
            && !hitStatic(vec3(pos.x, info.floor + LARA_HANG_OFFSET, pos.z), LARA_HEIGHT)) {
            bool swingIn = testHangSwingIn(pos);
            pos.y = info.floor + LARA_HANG_OFFSET;
            if (!swingIn)
                return animation.setAnim(ANIM_HANG);
            animation.setAnim(ANIM_SWING_IN_TR3);
            pos.y = info.floor - animation.getBoundingBox(vec3(0.0f), 0).min.y;
            return state;
        }
        pos = opos;
        pos.y += 128.0f;
        return animation.setAnim(ANIM_FALL_HANG);
    }

    // TR3: on all fours she backs off a ledge into the hang (M_CrawlIdle of TRX): a drop of more than 768 behind,
    // no wall nor static mesh there, then she turns square to the edge and stands 225 off it
    bool testCrawlToHang() {
        vec3 back = pos - getDir() * 300.0f;
        TR::Level::FloorInfo info;
        int16 room = int16(getRoomIndex());
        level->getSector(room, vec3(back.x, pos.y - 128.0f, back.z));
        getFloorInfo(room, vec3(back.x, pos.y - 128.0f, back.z), info);
        if (info.ceiling > pos.y + 128.0f || info.floor - pos.y <= 768.0f)
            return false;
        if (hitStatic(pos - getDir() * 512.0f, 300.0f))
            return false;

        vec3  opos   = pos;
        float oangle = angle.y;
        int   q      = angleQuadrant(angle.y, 0.25f);
        angle.y = q * (PI * 0.5f);
        switch (q) {
            case 0 : pos.z = floorf(pos.z / 1024.0f) * 1024.0f + 225.0f;  break;
            case 1 : pos.x = floorf(pos.x / 1024.0f) * 1024.0f + 225.0f;  break;
            case 2 : pos.z = floorf(pos.z / 1024.0f) * 1024.0f + 1023.0f - 225.0f; break;
            case 3 : pos.x = floorf(pos.x / 1024.0f) * 1024.0f + 1023.0f - 225.0f; break;
        }
        getFloorInfo(getRoomIndex(), pos, info);
        if (fabsf(info.floor - pos.y) < 255.0f && abs(info.slantX) <= 2 && abs(info.slantZ) <= 2) // no big slope
            return true;
        pos     = opos;
        angle.y = oangle;
        return false;
    }

    // TR3: the states of ducking, crawling and the sprint, -1 for the others
    int getStateGroundTR3() {
        bool duck    = (input & DUCK) != 0;
        bool canDuck = (emptyHands() || !wpnIsRifle()) && !inSwamp();

        #define TRY_STATE(s) if (animation.canSetState(s)) return s

        switch (state) {
            case STATE_STOP :
                if (duck && canDuck && animation.canSetState(STATE_DUCK))
                    return STATE_DUCK;
                break;
            case STATE_RUN :
                if (duck && canDuck && animation.canSetState(STATE_DUCK))
                    return STATE_DUCK;
                if ((input & DASH) && (input & FORTH) && !(input & (JUMP | WALK)) && dash >= LARA_DASH_TIME && animation.canSetState(STATE_DASH))
                    return STATE_DASH;
                break;
            case STATE_DASH :
                if (dash <= 0.0f || !(input & DASH))
                    return STATE_RUN;
                if (duck && canDuck) {
                    TRY_STATE(STATE_DUCK);
                    return state;
                }
                if (input & JUMP) {
                    TRY_STATE(STATE_DASH_DIVE);
                    return state;
                }
                if (input & FORTH)
                    return (input & WALK) ? STATE_WALK : STATE_DASH;
                if (!(input & (LEFT | RIGHT)))
                    return STATE_STOP;
                return state;
            case STATE_DASH_DIVE    :
            case STATE_DUCK_ROLL    :
            case STATE_HANG_TO_DUCK :
            case STATE_CRAWL_TO_HANG :
                return state;
            case STATE_DUCK :
                if ((input & (FORTH | BACK)) && (duck || keepDucked)) {
                    if (!emptyHands())
                        wpnHide();
                    else
                        TRY_STATE(STATE_ALL4S);
                    return state;
                }
                if (!duck && !keepDucked)
                    TRY_STATE(STATE_STOP);
                return state;
            case STATE_ALL4S :
                if (!duck && !keepDucked) {
                    TRY_STATE(STATE_DUCK);
                    return state;
                }
                if ((input & FORTH) && !(input & BACK)) {
                    if (testCrawl(false)) TRY_STATE(STATE_CRAWL);
                } else if (input & BACK) {
                    if (!(input & FORTH) && testCrawl(true)) TRY_STATE(STATE_CRAWL_BACK);
                    if (!(input & FORTH) && (input & ACTION) && animation.canSetState(STATE_CRAWL_TO_HANG) && testCrawlToHang())
                        return STATE_CRAWL_TO_HANG;
                } else if ((input & LEFT) && (animation.index == ANIM_ALL4S || animation.index == ANIM_ALL4S2)) {
                    return animation.setAnim(ANIM_ALL4_TURN_LEFT); // tomb3 lara_col_all4s: direct anim switch (no state-change entry)
                } else if ((input & RIGHT) && (animation.index == ANIM_ALL4S || animation.index == ANIM_ALL4S2)) {
                    return animation.setAnim(ANIM_ALL4_TURN_RIGHT);
                }
                return state;
            case STATE_CRAWL :
                if ((input & FORTH) && !(input & BACK) && (duck || keepDucked))
                    return state;
                TRY_STATE(STATE_ALL4S);
                return state;
            case STATE_CRAWL_BACK :
                if ((input & BACK) && !(input & FORTH))
                    return state;
                TRY_STATE(STATE_ALL4S);
                return state;
            case STATE_ALL4_TURN_LEFT :
                if (input & LEFT)
                    return state;
                TRY_STATE(STATE_ALL4S);
                return state;
            case STATE_ALL4_TURN_RIGHT :
                if (input & RIGHT)
                    return state;
                TRY_STATE(STATE_ALL4S);
                return state;
        }

        #undef TRY_STATE
        return -1;
    }

    virtual int getStateGround() {
        int res = STATE_STOP;
        angle.x = 0.0f;

        if (waterDepth > 0.0f && !(animation.frameIndex % 4))
            game->waterDrop(getJoint(jointChest).pos + vec3(randf(), 0.0f, randf()) * 64.0f, 96.0f, 0.02f);

        if ((input == ACTION || input == (ACTION | DUCK)) && (state == STATE_STOP || state == STATE_DUCK || state == STATE_ALL4S) && emptyHands()) {
            if (state == STATE_ALL4S) {
                if (pickupInReach() && animation.canSetState(STATE_DUCK))
                    return STATE_DUCK;
            } else if (doPickUp())
                return state;
        }

        if (level->version & TR::VER_TR3) {
            int s = getStateGroundTR3();
            if (s != -1)
                return s;
        }

        if (checkClimb())
            return state;

        if ( (input & (FORTH | BACK)) == (FORTH | BACK) && (animation.index == ANIM_STAND_NORMAL || state == STATE_RUN) )
            return animation.setAnim(ANIM_STAND_ROLL_BEGIN);

        // ready to jump
        if (state == STATE_COMPRESS) {
            float   ext = angle.y;
            switch (input & (RIGHT | LEFT | FORTH | BACK)) {
                case RIGHT         : res = STATE_RIGHT_JUMP;    ext +=  PI * 0.5f; break;
                case LEFT          : res = STATE_LEFT_JUMP;     ext -=  PI * 0.5f; break;
                case FORTH | LEFT  :
                case FORTH | RIGHT :
                case FORTH         : res = STATE_FORWARD_JUMP;  break;
                case BACK          : res = STATE_BACK_JUMP;     ext +=  PI;        break;
                default            : res = STATE_UP_JUMP;       break;
            }

            if (res != STATE_UP_JUMP) {
                vec3 p = pos;
                collision  = Collision(this, getRoomIndex(), p, vec3(0.0f), vec3(0.0f), LARA_RADIUS * 2.5f, ext, 0, LARA_HEIGHT, 256 + 128, 0xFFFFFF);
                if (collision.side == Collision::FRONT)
                    res = STATE_UP_JUMP;
            }

            return res;
        }

        if (state == STATE_RUN) {
            if (animation.index == ANIM_RUN_START) {
                canJump = false;
            } else if (animation.index == ANIM_RUN) {
                if (animation.frameIndex >= 4 && animation.frameIndex <= 5) {
                    canJump = true;
                }
            } else {
                canJump = true;
            }
        }

        // jump button is pressed
        if (input & JUMP) {
            if ((input & FORTH) && state == STATE_FORWARD_JUMP)
                return STATE_RUN;
            if (state == STATE_RUN && canJump)
                return STATE_FORWARD_JUMP;
            if (animation.index == ANIM_SLIDE_BACK) // TODO: animation index? %)
                return STATE_SLIDE_BACK;
            return STATE_COMPRESS;
        }

        // walk button is pressed
        if ((input & WALK) && animation.index != ANIM_RUN_START) {
            float ext = angle.y;

            if (input & FORTH) { 
                if (state == STATE_BACK)
                    res = STATE_STOP;
                else
                    res = STATE_WALK;
            } else if (input & BACK) {
                res = STATE_BACK;
                ext += PI;
            } else if (input & LEFT) {
                res = STATE_STEP_LEFT;
                ext -= PI * 0.5f;
            } else if (input & RIGHT) {
                res = STATE_STEP_RIGHT;
                ext += PI * 0.5f;
            }

            int maxAscent  = 256 + 128;
            int maxDescent = maxAscent;

            if (state == STATE_STEP_LEFT || state == STATE_STEP_RIGHT)
                maxAscent = maxDescent = 64;

            if (state == STATE_STOP && res != STATE_STOP)
                res = checkMove(res, maxAscent, maxDescent);
            return res;
        }

        if ((input & ACTION) && emptyHands()) {
            if (state == STATE_STOP) {
                Zipline *z = getZipline();
                if (z) {
                    zipline = z;
                    zipline->grab();
                    return animation.setAnim(animZiplineGrab());
                }
            }

            if (state == STATE_PUSH_PULL_READY && (input & (FORTH | BACK))) {
                int pushState = (input & FORTH) ? STATE_PUSH_BLOCK : STATE_PULL_BLOCK;
                Block *block = getBlock();
                if (block && animation.canSetState(pushState) && block->doMove((input & FORTH) != 0))
                    return pushState;
            }

            if (state == STATE_PUSH_PULL_READY || getBlock())
                return STATE_PUSH_PULL_READY;
        }

        // only dpad buttons pressed
        if (input & FORTH)
            res = STATE_RUN;
        else if (input & BACK)
            res = STATE_FAST_BACK;
        else if (input & (LEFT | RIGHT))
            return getTurn();

        if (state == STATE_STOP && res != STATE_STOP) {
            float ext = angle.y + (res == STATE_RUN ? 0.0f : PI);
            vec3 p = pos;
            collision  = Collision(this, getRoomIndex(), p, vec3(0.0f), vec3(0.0f), LARA_RADIUS * 1.1f, ext, 0, LARA_HEIGHT, 256 + 128, 0xFFFFFF);
            if (collision.side == Collision::FRONT)
                res = STATE_STOP;
        }

        return res;
    }

    void slide() {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);

        int sx = abs(info.slantX), sz = abs(info.slantZ);
        // get direction
        float dir;
        if (sx >= sz)
            dir = info.slantX > 0 ? 3.0f : 1.0f;
        else
            dir = info.slantZ > 0 ? 2.0f : 0.0f;
        dir *= PI * 0.5f;

        int aIndex = ANIM_SLIDE_FORTH;
        if (fabsf(shortAngle(dir, angle.y)) > PI * 0.5f) {
            aIndex = ANIM_SLIDE_BACK;
            dir += PI;
        }

        angle.y = dir;
        if (animation.index != aIndex)
            animation.setAnim(aIndex);
    }

    virtual int getStateSlide() {
        if (input & JUMP)
            return state == STATE_SLIDE ? STATE_FORWARD_JUMP : STATE_BACK_JUMP;
        // TODO: update slide direction
        return state;
    }

    // floor info at point p of the ledge (at height "ledge") Lara hangs on
    // --give=ALL: each key, puzzle and quest item (and the lead bar of TR1) as many times as the level holds it or takes it
    // (a hole, the gong, the detonator or the Midas hand takes one), less those she has. Its receivers count the ones
    // brought from another level or given by the script (the Seraph of the Barkhang Monastery, the key of the home)
    void giveLevelItems() {
        static const TR::Entity::Type items[] = {
            TR::Entity::KEY_ITEM_1, TR::Entity::KEY_ITEM_2, TR::Entity::KEY_ITEM_3, TR::Entity::KEY_ITEM_4,
            TR::Entity::PUZZLE_1,   TR::Entity::PUZZLE_2,   TR::Entity::PUZZLE_3,   TR::Entity::PUZZLE_4,
            TR::Entity::QUEST_ITEM_1, TR::Entity::QUEST_ITEM_2, TR::Entity::LEADBAR,
        };
        int lying[COUNT(items)], taken[COUNT(items)];
        memset(lying, 0, sizeof(lying));
        memset(taken, 0, sizeof(taken));

        for (int i = 0; i < level->entitiesBaseCount; i++) {
            TR::Entity::Type type = level->entities[i].type;
            TR::Entity::Type item = TR::Entity::getItemForHole(type);
            for (int j = 0; j < COUNT(items); j++) {
                if (type == items[j]) lying[j]++;
                if (item == items[j]) taken[j]++;
            }
        }

        for (int j = 0; j < COUNT(items); j++) {
            int *have = game->invCount(items[j]);
            int count = max(lying[j], taken[j]) - (have ? *have : 0);
            if (count > 0)
                game->invAdd(items[j], count);
        }
    }

    // a solid static mesh of a room near her overlaps her body (her radius around p, her height up from it): hit_static
    // of the original (Collide_CollideStaticObjects, the rooms found a radius + 50 around her at her feet and her
    // height + 50 above), she neither catches a ledge nor climbs up while it is set (M_CanGrab, the col of the hang).
    // The statue on the pillar in room 17 of the Emperor's Tomb keeps her off its trigger (a flip of the map)
    bool hitStatic(const vec3 &p, float height) {
        int16 rooms[9];
        int   count = getStaticRooms(p, height, rooms);
        Box   box;
        for (int i = 0; i < count; i++) {
            const TR::Room &room = level->rooms[rooms[i]];
            for (int j = 0; j < room.meshesCount; j++)
                if (overlapStatic(room.meshes[j], p, height, box))
                    return true;
        }
        return false;
    }

    // hanging, she is tested a little (4) into the wall (LaraHangTest of the original): the front of a mesh standing
    // right on the edge (the fence of room 86 of Thames Wharf) only touches her where she hangs, but she can't climb up
    bool hitStaticHang() {
        return hitStatic(pos + getDir() * 4.0f, LARA_HEIGHT);
    }

    // the rooms whose static meshes are tested around her: her own one first, then those of the corners of her body
    int getStaticRooms(const vec3 &p, float height, int16 *rooms) {
        int count = 0;
        rooms[count++] = int16(getRoomIndex());

        float r = LARA_RADIUS + 50.0f, h = height + 50.0f;
        const vec3 points[] = {
            vec3(p.x + r, p.y,     p.z + r), vec3(p.x - r, p.y,     p.z + r), vec3(p.x + r, p.y,     p.z - r), vec3(p.x - r, p.y,     p.z - r),
            vec3(p.x + r, p.y - h, p.z + r), vec3(p.x - r, p.y - h, p.z + r), vec3(p.x + r, p.y - h, p.z - r), vec3(p.x - r, p.y - h, p.z - r),
        };
        for (int i = 0; i < COUNT(points); i++) {
            int16 room = int16(getRoomIndex());
            level->getSector(room, points[i]);
            bool known = false;
            for (int j = 0; j < count && !known; j++)
                known = rooms[j] == room;
            if (!known)
                rooms[count++] = room;
        }

        return count;
    }

    bool overlapStatic(const TR::Room::Mesh &m, const vec3 &p, float height, Box &box) {
        TR::StaticMesh &sm = level->staticMeshes[m.meshIndex];
        if (!sm.isCollider())
            return false;
        sm.getBox(true, m.rotation, box);
        box.translate(vec3(float(m.x), float(m.y), float(m.z)));
    // touching sides don't overlap (as in the original)
        return !(p.x + LARA_RADIUS <= box.min.x || p.x - LARA_RADIUS >= box.max.x ||
                 p.y               <= box.min.y || p.y - height      >= box.max.y ||
                 p.z + LARA_RADIUS <= box.min.z || p.z - LARA_RADIUS >= box.max.z);
    }

    // the ledge may belong to a room stacked above Lara's own room, while her own room can have an unrelated sector under the ledge block,
    // so resolve the room at ledge height first (as Collision does)
    void getLedgeInfo(const vec3 &p, float ledge, TR::Level::FloorInfo &info) {
        int room = getRoomIndex();
        // the hands may be up to 128 below the ledge on a climbable wall, its top can be in the room above
        // while the sector under it in Lara's room is closed (a block with a free space beneath)
        Collision::getFloor(level, room, vec3(pos.x, ledge - 128.0f - 32.0f, pos.z));
        getFloorInfo(room, p, info);
        if (info.roomAbove != TR::NO_ROOM && info.floor >= ledge)
            getFloorInfo(info.roomAbove, p, info);
    }

    // TR3 monkey swing (overhead climbable ceiling): grab from jump, swing forward, shimmy sideways, turn in place
    bool testMonkeyGrab() {
        if (!(level->version & TR::VER_TR3))
            return false;

        TR::Level::FloorInfo info;
        int16 room = getRoomIndex();
        level->getSector(room, pos - vec3(0.0f, LARA_HEIGHT * 0.5f, 0.0f));
        getFloorInfo(room, pos, info);
        if (!info.monkey || int(info.ceiling) == TR::NO_FLOOR * 256 || int(info.floor) == TR::NO_FLOOR * 256)
            return false;

        Box bounds = animation.getBoundingBox(pos, 0);
        float hangOffset = getMonkeyHangOffset();
        float dist = bounds.min.y - info.ceiling; // > 0: hands still below ceiling
        if (dist > 100.0f || dist < -256.0f)
            return false;
        if (info.floor - info.ceiling < hangOffset + 200.0f)
            return false;

        vec3 targetPos(pos.x, info.ceiling + hangOffset, pos.z);
        if (hitStatic(targetPos, LARA_HEIGHT))
            return false;

        pos.y        = targetPos.y;
        stand        = STAND_HANG;
        onMonkey     = true;
        velocity     = vec3(0.0f);
        jumpVelocity = vec3(0.0f);

        int grabAnim = ANIM_MONKEY_HANG_TR3;
        if (animation.anims && animation.model &&
            int(animation.model->animation) + ANIM_MONKEY_GRAB_TR3 < level->animsCount &&
            animation.anims[ANIM_MONKEY_GRAB_TR3].state == STATE_MONKEY_HANG)
            grabAnim = ANIM_MONKEY_GRAB_TR3;
        animation.setAnim(grabAnim);
        updateRoom();
        return true;
    }

    // body clearance at a point while hanging under a monkey ceiling (no wall, beam or raised floor)
    bool testMonkeyBody(const vec3 &p, float curCeiling) {
        float hangOffset = getMonkeyHangOffset();
        int16 room = getRoomIndex();
        vec3 probe(p.x, curCeiling + hangOffset * 0.5f, p.z);
        level->getSector(room, probe);
        TR::Level::FloorInfo info;
        getFloorInfo(room, probe, info);
        if (int(info.floor) == TR::NO_FLOOR * 256 || int(info.ceiling) == TR::NO_FLOOR * 256)
            return false;
        if (info.ceiling > curCeiling + 128.0f)
            return false;
        if (info.floor - curCeiling < hangOffset + 200.0f)
            return false;
        return true;
    }

    // center point has climbable monkey bars without a sharp ceiling step or static overlap
    bool testMonkeyPos(const vec3 &p, float curCeiling, float &nextCeiling) {
        float hangOffset = getMonkeyHangOffset();
        int16 room = getRoomIndex();
        vec3 probe(p.x, curCeiling + hangOffset * 0.5f, p.z);
        level->getSector(room, probe);
        TR::Level::FloorInfo info;
        getFloorInfo(room, probe, info);
        if (!info.monkey || int(info.floor) == TR::NO_FLOOR * 256 || int(info.ceiling) == TR::NO_FLOOR * 256)
            return false;
        if (fabsf(info.ceiling - curCeiling) > 50.0f)
            return false;
        if (info.floor - info.ceiling < hangOffset + 200.0f)
            return false;
        if (hitStatic(vec3(p.x, info.ceiling + hangOffset, p.z), LARA_HEIGHT))
            return false;
        nextCeiling = info.ceiling;
        return true;
    }

    bool testMonkeyStep(const vec3 &np, const vec3 &dir, float curCeiling, float &nextCeiling) {
        if (!testMonkeyPos(np, curCeiling, nextCeiling))
            return false;
        float dummy;
        if (!testMonkeyPos(np + dir * LARA_RADIUS, nextCeiling, dummy))
            return false;
        vec3 side(dir.z, 0.0f, -dir.x);
        if (!testMonkeyBody(np + side * LARA_RADIUS, nextCeiling) ||
            !testMonkeyBody(np - side * LARA_RADIUS, nextCeiling))
            return false;
        return true;
    }

    bool testMonkeyMove(float moveAngle) {
        float hangOffset = getMonkeyHangOffset();
        float curCeiling = pos.y - hangOffset;
        vec3  dir(sinf(moveAngle), 0.0f, cosf(moveAngle));
        float nextCeiling;
        return testMonkeyStep(pos + dir * 32.0f, dir, curCeiling, nextCeiling);
    }

    int getStateMonkey() {
        #define TRY_STATE(s) if (animation.canSetState(s)) return s

        switch (state) {
            case STATE_MONKEY_HANG :
                if ((input & (FORTH | BACK)) == (FORTH | BACK)) {
                    TRY_STATE(STATE_MONKEY_180);
                    return state;
                }
                if (input & FORTH) {
                    if (testMonkeyMove(angle.y))
                        TRY_STATE(STATE_MONKEY_SWING);
                    return state;
                }
                if (input & WALK) {
                    if (input & LEFT) {
                        if (testMonkeyMove(angle.y - PI * 0.5f))
                            TRY_STATE(STATE_MONKEY_LEFT);
                        return state;
                    }
                    if (input & RIGHT) {
                        if (testMonkeyMove(angle.y + PI * 0.5f))
                            TRY_STATE(STATE_MONKEY_RIGHT);
                        return state;
                    }
                } else {
                    if (input & LEFT)  { TRY_STATE(STATE_HANG_TURN_LEFT);  return state; }
                    if (input & RIGHT) { TRY_STATE(STATE_HANG_TURN_RIGHT); return state; }
                }
                return state;

            case STATE_MONKEY_SWING :
                if (input & FORTH)
                    return state;
                return STATE_MONKEY_HANG;

            case STATE_MONKEY_LEFT :
                if ((input & WALK) && (input & LEFT))
                    return state;
                return STATE_MONKEY_HANG;

            case STATE_MONKEY_RIGHT :
                if ((input & WALK) && (input & RIGHT))
                    return state;
                return STATE_MONKEY_HANG;

            case STATE_HANG_TURN_LEFT :
                if ((input & LEFT) && !(input & WALK))
                    return state;
                return STATE_MONKEY_HANG;

            case STATE_HANG_TURN_RIGHT :
                if ((input & RIGHT) && !(input & WALK))
                    return state;
                return STATE_MONKEY_HANG;

            case STATE_MONKEY_180 :
                return state;
        }

        #undef TRY_STATE
        return STATE_MONKEY_HANG;
    }

    void moveMonkey() {
        float hangOffset = getMonkeyHangOffset();
        float curCeiling = pos.y - hangOffset;

        if (state != STATE_MONKEY_SWING && state != STATE_MONKEY_LEFT && state != STATE_MONKEY_RIGHT) {
            float ceiling;
            if (testMonkeyPos(pos, curCeiling, ceiling))
                pos.y = ceiling + hangOffset;
            return;
        }

        vec3 opos = pos;
        vec3 vel  = velocity * Core::deltaTime * 30.0f;
        vec3 dir(sinf(angleExt), 0.0f, cosf(angleExt));
        float nextCeiling;

        vec3 np(pos.x + vel.x, pos.y, pos.z + vel.z);
        if (testMonkeyStep(np, dir, curCeiling, nextCeiling)) {
            pos.x = np.x;
            pos.z = np.z;
            pos.y = nextCeiling + hangOffset;
            return;
        }

        // slide along a single axis when approaching the monkey bar border or a wall diagonally
        if (fabsf(vel.x) > EPS) {
            vec3 npX(pos.x + vel.x, pos.y, pos.z);
            vec3 dirX(sign(vel.x), 0.0f, 0.0f);
            if (testMonkeyStep(npX, dirX, curCeiling, nextCeiling)) {
                pos.x = npX.x;
                pos.y = nextCeiling + hangOffset;
                return;
            }
        }
        if (fabsf(vel.z) > EPS) {
            vec3 npZ(pos.x, pos.y, pos.z + vel.z);
            vec3 dirZ(0.0f, 0.0f, sign(vel.z));
            if (testMonkeyStep(npZ, dirZ, curCeiling, nextCeiling)) {
                pos.z = npZ.z;
                pos.y = nextCeiling + hangOffset;
                return;
            }
        }

        pos = opos;
        velocity = vec3(0.0f);
        animation.setAnim(ANIM_MONKEY_HANG_TR3);
    }

    virtual int getStateHang() {
        if (zipline)
            return state;

        if (isLadderState())
            return getStateLadder();

        if (inMonkey())
            return getStateMonkey();

        if (state == STATE_CRAWL_TO_HANG && animation.index == ANIM_CRAWL_TO_HANG_END)
            return catchCrawlToHang();

        if (state == STATE_HANG_TO_DUCK || state == STATE_CRAWL_TO_HANG)
            return state;

        bool hangIdle = (state == STATE_HANG && animation.index == ANIM_HANG && animation.frameIndex >= 21)
                     || (state == STATE_MONKEY_HANG && animation.index == ANIM_MONKEY_HANG_TR3);
        if (hangIdle && getClimbStatus()) {
            if (state == STATE_HANG && testClimbStance())
                return STATE_CLIMB_START;

            Box bounds = animation.getBoundingBox(vec3(0.0f), 0);
            int origin = int(bounds.min.y);
            int height = int(bounds.max.y - bounds.min.y);
            vec3 opos  = pos;

            if (input & FORTH) {
                TR::Level::FloorInfo info;
                getFloorInfo(getRoomIndex(), pos, info);
                pos.y -= 256.0f;
                bool canMove = (info.ceiling <= pos.y - LARA_HEIGHT) && testLadderHang(origin, height);
                pos = opos;
                if (canMove)
                    return animation.setAnim(ANIM_LADDER_UP_HANG);
            } else if ((input & BACK) && state == STATE_HANG) { // from the swing in only up (M_CanClimb)
                pos.y += 256.0f;
                bool canMove = testLadderHang(origin, height);
                pos = opos;
                if (canMove)
                    return animation.setAnim(ANIM_LADDER_DOWN_HANG);
            }
        }

        if (input & LEFT)  return STATE_HANG_LEFT;
        if (input & RIGHT) return STATE_HANG_RIGHT;
        if (input & FORTH) {
            // possibility check
            TR::Level::FloorInfo info;
            getLedgeInfo(pos + getDir() * (LARA_RADIUS + 2.0f), pos.y - LARA_HANG_OFFSET, info);
            // on a climbable wall the hands may be far below its top
            bool onLedge = !getClimbStatus() || fabsf(info.floor - (pos.y - LARA_HANG_OFFSET)) < 128.0f;
            if (onLedge && info.floor - info.ceiling >= LARA_HEIGHT && !hitStaticHang())
                return (input & WALK) ? STATE_HANDSTAND : STATE_HANG_UP;
        }
        // TR3: too low to stand up there (or ducking), she climbs up on all fours (including thin-ledge hang2, tomb3 lara_col_hang2)
        if ((level->version & TR::VER_TR3) && (input & (FORTH | DUCK)) && (state == STATE_HANG || (state == STATE_MONKEY_HANG && !onMonkey)) && testHangToCrawl())
            return STATE_HANG_TO_DUCK;
        return STATE_HANG;
    }

    virtual int getStateUnderwater() {
        if ((input == ACTION) && (state == STATE_TREAD) && emptyHands() && doPickUp())
            return state;

        if (state == STATE_RUN || state == STATE_BACK || state == STATE_FAST_BACK || state == STATE_FORWARD_JUMP || state == STATE_UP_JUMP || state == STATE_BACK_JUMP || state == STATE_LEFT_JUMP || state == STATE_RIGHT_JUMP || state == STATE_FALL || state == STATE_REACH || state == STATE_SLIDE || state == STATE_SLIDE_BACK) {
            game->waterDrop(pos, 256.0f, 0.2f);
            waterSplash();
            if (level->version & TR::VER_TR3)
                game->playSound(TR::SND_WATER_SPLASH, vec3(pos.x, waterLevel, pos.z), Sound::PAN);
            pos.y += 100.0f;
            angle.x = -45.0f * DEG2RAD;
            velocity.y *= 1.5f;
            return animation.setAnim(ANIM_WATER_FALL); // TODO: wronng animation
        }

        if ((level->version & TR::VER_VERSION) > TR::VER_TR1 && state != STATE_ROLL_WATER) {
            if ((input & (FORTH | BACK)) == (FORTH | BACK))
                return animation.setAnim(ANIM_ROLL_WATER);
        }

        if (state == STATE_SWAN_DIVE || state == STATE_FAST_DIVE) {
            angle.x = (state == STATE_SWAN_DIVE ? -45.0f : -85.0f) * DEG2RAD;
            pos.y += 100.0f;
            velocity.y *= 2.0f;
            game->waterDrop(pos, 128.0f, 0.2f);
            waterSplash();
            if (level->version & TR::VER_TR3)
                game->playSound(TR::SND_WATER_SPLASH, vec3(pos.x, waterLevel, pos.z), Sound::PAN);
            return STATE_DIVE;
        }

        if (input & JUMP) return STATE_SWIM;

        if (state == STATE_GLIDE && speed < LARA_SWIM_SPEED * 2.0f / 3.0f)
            return STATE_TREAD;

        return STATE_GLIDE;
    }

    virtual int getStateOnwater() {
        angle.x = 0.0f;

        if (state == STATE_WATER_OUT) return state;

        if (state != STATE_SURF_TREAD && state != STATE_SURF_LEFT && state != STATE_SURF_RIGHT && state != STATE_SURF_SWIM && state != STATE_SURF_BACK && state != STATE_STOP) {
            game->waterDrop(pos, 128.0f, 0.2f);
            specular = LARA_WET_SPECULAR;
            switch (state) {
                case STATE_WADE       : return animation.setAnim(ANIM_ONWATER_SWIM_F);
                case STATE_BACK       : return animation.setAnim(ANIM_ONWATER_SWIM_B);
                case STATE_STEP_LEFT  : return animation.setAnim(ANIM_ONWATER_SWIM_L);
                case STATE_STEP_RIGHT : return animation.setAnim(ANIM_ONWATER_SWIM_R);
                default               : return animation.setAnim(ANIM_TO_ONWATER);
            }
        }

    // swimming on the surface she got under it (a current took her down), she dives (LaraSurfaceCollision of the original)
        if (state != STATE_STOP && getRoom().flags.water && waterDepth > 0.0f && pos.y - waterLevel >= 100.0f)
            return goUnderwater();

        if (state == STATE_SURF_TREAD) {
            if (animation.isFrameActive(0))
                game->waterDrop(getJoint(jointHead).pos, 96.0f, 0.03f);
        } else {
            if (animation.frameIndex % 4 == 0)
                game->waterDrop(getJoint(jointHead).pos, 96.0f, 0.02f);
        }

        if (input & FORTH) {
            if (input & JUMP) 
                return goUnderwater();

            if ((input & ACTION) && waterOut()) {
                game->waterDrop(pos, 128.0f, 0.2f);
                return state;
            }

            return STATE_SURF_SWIM;
        }

        if (input & BACK)  return STATE_SURF_BACK;
        if (input & WALK) {
            if (input & LEFT)  return STATE_SURF_LEFT;
            if (input & RIGHT) return STATE_SURF_RIGHT;
        }
        return STATE_SURF_TREAD;
    }

    bool getLeadingFoot() {
        int rightStart = 0;
        if (state == STATE_RUN)  rightStart = 6;
        if (state == STATE_WALK) rightStart = 13;
        if (state == STATE_BACK) rightStart = 28;
        return animation.frameIndex < rightStart || animation.frameIndex > (rightStart + animation.framesCount / 2);
    }

    int checkMove(int newState, int maxAscent = 256 + 128, int maxDescent = 0xFFFFFF) {
        float ext = angle.y;
        if (newState == STATE_BACK || newState == STATE_FAST_BACK)
            ext += PI;
        else if (newState == STATE_STEP_LEFT)
            ext -= PI * 0.5f;
        else if (newState == STATE_STEP_RIGHT)
            ext += PI * 0.5f;
        vec3 p = pos;
        collision  = Collision(this, getRoomIndex(), p, vec3(0.0f), vec3(0.0f), LARA_RADIUS * 1.1f, ext, 0, LARA_HEIGHT, maxAscent, maxDescent, vec2(0.0f), false, stand == STAND_WADE);
        if (collision.side == Collision::FRONT)
            return STATE_STOP;
        return newState;
    }

    virtual int getStateWade() {
        angle.x = 0.0f;

        if (waterDepth > 0.0f && !(animation.frameIndex % 4))
            game->waterDrop(getJoint(jointChest).pos + vec3(randf(), 0.0f, randf()) * 64.0f, 96.0f, 0.02f);

        if ((input == ACTION) && (state == STATE_STOP) && emptyHands() && doPickUp())
            return state;

        if ((input & FORTH) && (input & BACK))
            input &= ~(FORTH | BACK);

        if (checkClimb())
            return state;

        bool swamp = inSwamp(); // no jumps and no steps aside in the mud

        if ((input & JUMP) && !swamp) {
            return STATE_COMPRESS;
        }

        if (state == STATE_COMPRESS || state == STATE_UP_JUMP)
            return state;

        if (state != STATE_WADE) {
            if (state == STATE_SWIM || state == STATE_GLIDE)
                return animation.setAnim(ANIM_WADE_ASCEND);
            if (state == STATE_COMPRESS)
                return STATE_UP_JUMP;
            if (state == STATE_RUN) {
                waterSplash();
                return animation.setAnim(getLeadingFoot() ? ANIM_WADE_RUN_LEFT : ANIM_WADE_RUN_RIGHT);
            }
            if (state == STATE_SURF_SWIM)
                return animation.setAnim(ANIM_WADE_SWIM);
            if (state == STATE_SURF_BACK)
                return animation.setAnim(ANIM_BACK);
        }

        if (input & FORTH) {
            if (checkMove(STATE_WADE) != STATE_WADE)
                return STATE_STOP;
            if (state == STATE_STOP)
                return animation.setAnim(ANIM_WADE_STAND);
            if (state != STATE_WADE && state != STATE_WATER_OUT)
                return animation.setAnim(ANIM_WADE);
            return STATE_WADE;
        }

        if (input & BACK) {
            if (checkMove(STATE_BACK) != STATE_BACK)
                return STATE_STOP;
            return STATE_BACK;
        }

        // walk button is pressed
        if ((input & WALK) && (input & (LEFT | RIGHT)) && animation.index != ANIM_RUN_START && !swamp) {
            int res;

            float ext = angle.y;

            if (input & LEFT) {
                res = STATE_STEP_LEFT;
                ext -= PI * 0.5f;
            } else if (input & RIGHT) {
                res = STATE_STEP_RIGHT;
                ext += PI * 0.5f;
            }

            int maxAscent  = 256 + 128;
            int maxDescent = maxAscent;

            if (state == STATE_STEP_LEFT || state == STATE_STEP_RIGHT)
                maxAscent = maxDescent = 64;

            if (state == STATE_STOP && res != STATE_STOP)
                res = checkMove(res, maxAscent, maxDescent);
            return res;
        }

        if ((input & (LEFT | RIGHT)) && swamp) // no fast turn in the mud
            return (input & LEFT) ? STATE_TURN_LEFT : STATE_TURN_RIGHT;

        if (input & (LEFT | RIGHT))
            return getTurn();

        return STATE_STOP;
    }

    virtual int getStateDeath() {
        if (stand == STAND_UNDERWATER || stand == STAND_ONWATER)
            return STATE_UNDERWATER_DEATH;
        if (state == STATE_MIDAS_DEATH)
            return STATE_MIDAS_DEATH;
        if (isHangState() || inMonkey() || state == STATE_UP_JUMP || isLadderState())
            return STATE_FALL;
        return STATE_DEATH;
    }

    virtual int getStateDefault() {
        if (isLadderState()) return state;
        if (stand == STAND_GROUND && (isCrouchState() || state == STATE_DASH_DIVE || state == STATE_HANG_TO_DUCK || state == STATE_CRAWL_TO_HANG)) return state;
        if (state == STATE_DIVE || (state == STATE_RUN && (input & JUMP)) ) return state;
        switch (stand) {
            case STAND_GROUND     : return STATE_STOP;
            case STAND_HANG       : return inMonkey() ? STATE_MONKEY_HANG : STATE_HANG;
            case STAND_ONWATER    : return STATE_SURF_TREAD;
            case STAND_UNDERWATER : return STATE_TREAD;
            case STAND_WADE       : return STATE_STOP;
            default : ;
        }
        return STATE_FALL;
    }

    virtual void updateState() {
        Character::updateState();

        if (camera->mode != ICamera::MODE_FOLLOW)
            return;

        camera->centerView = false;

        switch (state) {
            case STATE_WATER_OUT  :
                camera->centerView = true;
                break;
            case STATE_DEATH      :
            case STATE_UNDERWATER_DEATH :
                camera->centerView = true;
                break;
            case STATE_REACH      :
                camera->setAngle(0, 85);
                break;
            case STATE_DEATH_SLIDE :
                camera->setAngle(0, 70);
                break;
            case STATE_BACK_JUMP  :
                camera->setAngle(0, 135);
                break;
            case STATE_SURF_TREAD :
            case STATE_SURF_SWIM  :
            case STATE_SURF_BACK  :
            case STATE_SURF_LEFT  :
            case STATE_SURF_RIGHT :
                camera->setAngle(-22, 0);
                break;
            case STATE_SLIDE      :
            case STATE_SLIDE_BACK :
                camera->setAngle(-45, 0);
                break;
            case STATE_HANG       :
            case STATE_HANG_LEFT  :
            case STATE_HANG_RIGHT :
                camera->setAngle(-60, 0);
                break;
            case STATE_MONKEY_HANG :
                camera->setAngle(onMonkey ? 0 : -60, 0);
                break;
            case STATE_MONKEY_LEFT     :
            case STATE_MONKEY_RIGHT    :
            case STATE_HANG_TURN_LEFT  :
            case STATE_HANG_TURN_RIGHT :
                camera->setAngle(isMonkeyState() ? 10 : 0, 0); // from a little below (as in the original)
                break;
            case STATE_PUSH_BLOCK :
            case STATE_PULL_BLOCK :
                camera->setAngle(-25, 35);
                camera->centerView = true;
                break;
            case STATE_PUSH_PULL_READY :
                camera->setAngle(0, 75);
                break;
            case STATE_PICK_UP :
                camera->setAngle(-15, -130);
                break;
            case STATE_SWITCH_DOWN :
            case STATE_SWITCH_UP   :
                camera->setAngle(-25, 80);
                break;
            case STATE_USE_KEY    :
            case STATE_USE_PUZZLE :
                camera->setAngle(-25, -80);
                break;
            case STATE_SPECIAL    :
                camera->setAngle(-25, 170);
                camera->centerView = true;
                break;
            case STATE_WADE       :
                camera->setAngle(-22, 0);
                break;
            case STATE_CLIMB_START :
                camera->setAngle(-20, 0);
                break;
            case STATE_CLIMB_LEFT  :
                camera->setAngle(-15, -30);
                break;
            case STATE_CLIMB_RIGHT :
                camera->setAngle(-15, 30);
                break;
            case STATE_CLIMB_UP    :
                camera->setAngle(30, 0);
                break;
            case STATE_CLIMB_DOWN  :
                camera->setAngle(-45, 0);
                break;
            default :
                camera->setAngle(0, 0);
        }
    }

    void setDozy(bool enable) {
        if (enable) {
            reset(getRoomIndex(), pos - vec3(0, 512, 0), angle.y, STAND_UNDERWATER);
        } else {
            stand = getRoom().flags.water ? STAND_UNDERWATER : STAND_AIR;
        }
        dozy = enable;
    }

    virtual int getInput() { // TODO: updateInput
        if (level->isCutsceneLevel()) return 0;

        if (networkInput != -1)
            return networkInput;

        input = 0;
        int pid = camera->cameraIndex;

        if (!dozy && ((Input::state[pid][cAction] && Input::state[pid][cJump] && Input::state[pid][cLook] && Input::state[pid][cDash]) || Input::down[ikO])) {
            setDozy(true);
            return input;
        }

        if (dozy && Input::state[pid][cWalk]) {
            setDozy(false);
            return input;
        }

        input = Character::getInput();
        if (input & DEATH) {
            if (stand != STAND_AIR) // Lara can't die in the air
                return input;
            input &= ~DEATH;
        }

        if (Input::state[pid][cUp])        input |= FORTH;
        if (Input::state[pid][cRight])     input |= RIGHT;
        if (Input::state[pid][cDown])      input |= BACK;
        if (Input::state[pid][cLeft])      input |= LEFT;
        if (Input::state[pid][cRoll])      input  = FORTH | BACK;
        if (Input::state[pid][cJump])      input |= JUMP;
        if (Input::state[pid][cWalk])      input |= WALK;
        if (Input::state[pid][cAction])    input |= ACTION;
        if (Input::state[pid][cWeapon])    input |= WEAPON;
        if (level->version & TR::VER_TR3) {
            if (Input::state[pid][cDuck])  input |= DUCK;
            if (Input::state[pid][cDash])  input |= DASH;
        }
        if (Input::state[pid][cLook] && canLookAt()) input = LOOK;
        //if (Input::state[pid][cStepRight]) input  = WALK  | RIGHT;
        //if (Input::state[pid][cStepLeft])  input  = WALK  | LEFT;


        if (Input::down[ikP]) {
            switch (level->id) {
                case TR::LVL_TR1_GYM :
                    reset(14, vec3(40448, 3584, 60928), PI * 0.5f, STAND_ONWATER);  // gym (pool)
                    break;
                case TR::LVL_TR1_1 :
                    reset(33, vec3(48229, 4608, 78420), 270 * DEG2RAD);     // level 1 (end)
                    break;
                case TR::LVL_TR1_2 :
                    reset(61, vec3(21987, -1024, 29144), PI * 3.0f * 0.5f); // level 2 (trap door)
                    break;
                case TR::LVL_TR1_3A :
                    reset(51, vec3(41015, 3584, 34494), -PI);        // level 3a (t-rex)
                    break;
                case TR::LVL_TR1_3B :
                    reset(5, vec3(73394, 3840, 60758), 0); // level 3b (scion)
                    break;
                case TR::LVL_TR1_4 :
                    reset(18, vec3(34914, 11008, 41315), 90 * DEG2RAD); // main hall
                    break;
                case TR::LVL_TR1_5 :
                    reset(74, vec3(52549, -3584, 60871), -150 * DEG2RAD); // main hall
                    break;
                case TR::LVL_TR1_6 :
                    reset(73, vec3(73372, 122, 51687), PI * 0.5f);       // level 6 (midas hand)
                    break;
                case TR::LVL_TR1_7A :
                    reset(99,  vec3(45562, -3328, 63366), 225 * DEG2RAD); // level 7a (flipmap)
                    break;
                case TR::LVL_TR1_7B :
//                    reset(77, vec3(36943, -4096, 62821), 270 * DEG2RAD); // level 7b (heavy trigger)
                    reset(49, vec3(45596, -6144, 71579), 0); // level 7b (water trigger)
                    break;
                case TR::LVL_TR2_WALL :
                    //reset(44, vec3(62976, 1536, 23040), 0);
                    //reset(44, vec3(62976, 1536, 23040), 0);
                    break;
                case TR::LVL_TR2_PLATFORM :
                    reset(16, vec3(53029, -5120, 77359), 0);
                    break;
                case TR::LVL_TR3_TEMPLE :
                    reset(204, vec3(40562, 3584, 58694), 0);
                    break;
                default : game->playSound(TR::SND_NO, pos, Sound::PAN);
            }
        }

    // analog control
        rotFactor = vec2(1.0f);

        if (input & LOOK)
            return input;

        if (camera->spectator)
            return input;

        Input::Joystick &joy = Input::joy[Core::settings.controls[pid].joyIndex];

        vec2 L = joy.L;

        if (!((state == STATE_STOP || state == STATE_SURF_TREAD || state == STATE_HANG || state == STATE_MONKEY_HANG) && fabsf(L.x) < 0.5f && fabsf(L.y) < 0.5f)) {
            bool moving = state == STATE_RUN || state == STATE_WALK || state == STATE_BACK || state == STATE_FAST_BACK || state == STATE_SURF_SWIM || state == STATE_SURF_BACK || state == STATE_FORWARD_JUMP || state == STATE_MONKEY_SWING;

            if (!moving) {
                if (fabsf(L.x) < fabsf(L.y))
                    L.x = 0.0f;
                else
                    L.y = 0.0f;
            }

            if (fabsf(L.x) > INPUT_JOY_DZ_STICK) {
                input |= (L.x < 0.0f) ? LEFT : RIGHT;
                if (moving || stand == STAND_UNDERWATER || stand == STAND_ONWATER)
                    rotFactor.y = min(fabsf(L.x) / 0.9f, 1.0f);
            }

            if (fabsf(L.y) > INPUT_JOY_DZ_STICK) {
                input |= (L.y < 0.0f) ? FORTH : BACK;
                if (stand == STAND_UNDERWATER)
                    rotFactor.x = min(fabsf(L.y) / 0.9f, 1.0f);
            }
        }

    // VR control
        if (Core::settings.detail.stereo == Core::Settings::STEREO_VR && camera->firstPerson && canFreeRotate()) {

            if (!(input & WALK)) {
                input &= ~(LEFT | RIGHT);
            }

            vec3 ang = getAngleAbs(Input::hmd.head.dir().xyz());
            angle.y = ang.y;
            if (stand == STAND_UNDERWATER) {
                input &= ~(FORTH | BACK);
                angle.x = ang.x;
            }
        }
        return input;
    }

    virtual bool useHeadAnimation() {
        return state == STATE_WATER_OUT
            || state == STATE_DEATH
            || state == STATE_UNDERWATER_DEATH
            || state == STATE_HANG
            || state == STATE_HANG_UP
            || state == STATE_HANG_LEFT
            || state == STATE_HANG_RIGHT
            || state == STATE_MONKEY_HANG
            || isMonkeyState()
            || state == STATE_PUSH_BLOCK
            || state == STATE_PULL_BLOCK
            || state == STATE_PUSH_PULL_READY
            || state == STATE_PICK_UP
            || state == STATE_SWITCH_DOWN
            || state == STATE_SWITCH_UP
            || state == STATE_USE_KEY
            || state == STATE_USE_PUZZLE
            || state == STATE_SPECIAL
            || state == STATE_REACH
            || state == STATE_SWAN_DIVE
            || state == STATE_FAST_DIVE
            || state == STATE_HANDSTAND
            || state == STATE_ROLL_START
            || state == STATE_ROLL_END
            || state == STATE_MIDAS_USE
            || state == STATE_MIDAS_DEATH
            || animation.index == ANIM_CLIMB_2
            || animation.index == ANIM_CLIMB_3
            || animation.index == ANIM_CLIMB_JUMP;
    }

    bool canFreeRotate() {
        return !(useHeadAnimation() || state == STATE_SLIDE || state == STATE_SLIDE_BACK);
    }

    virtual void doCustomCommand(int curFrame, int prevFrame) {
        switch (state) {
            case STATE_PICKUP_FLARE : {
                int pickupFrame = stand == STAND_UNDERWATER ? PICKUP_FRAME_FLARE_UW : PICKUP_FRAME_FLARE;
                if (animation.isFrameActive(pickupFrame)) {
                    if (pickupListCount > 0 && pickupList[0]->getEntity().type == TR::Entity::FLARE)
                        flarePickUp((FlareItem*)pickupList[0]);
                    pickupListCount = 0;
                }
                break;
            }
            case STATE_PICK_UP : {
                int pickupFrame = stand == STAND_UNDERWATER ? PICKUP_FRAME_UNDERWATER : PICKUP_FRAME_GROUND;
                if ((level->version & TR::VER_TR3) && (animation.index == ANIM_CROUCH_PICKUP || animation.index == ANIM_CRAWL_PICKUP))
                    pickupFrame = PICKUP_FRAME_CROUCH;
                if (animation.isFrameActive(pickupFrame)) {
                    camera->setup(true);

                    for (int i = 0; i < pickupListCount; i++) {
                        Controller *item = pickupList[i];

                        if (item->getEntity().type == TR::Entity::SCION_PICKUP_HOLDER)
                            continue;
                        if (item->flags.invisible) // already taken (e.g. by a TR3 monkey during pickup anim), as in PickupCollision
                            continue;
                        item->deactivate();
                        item->flags.invisible = true;

                        TR::Entity::Type type = item->getEntity().type;
                        if (type >= TR::Entity::SECRET_1 && type <= TR::Entity::SECRET_3) { // TR2 secrets are counted, not kept in the inventory
                            bool found = (saveStats.secrets & 7) == 7;
                            saveStats.secrets |= 1 << (type - TR::Entity::SECRET_1);
                            game->playTrack(TR::TRACK_TR2_SECRET, true);
                            if (!found && (saveStats.secrets & 7) == 7)
                                giveSecretReward();
                        } else
                            game->invAdd(type, 1);

                        vec4 p = game->projectPoint(vec4(item->pos, 1.0f));

                        #ifdef _OS_WP8
                            swap(p.x, p.y);
                        #endif

                        if (p.w != 0.0f) {
                            p.x = ( p.x / p.w * 0.5f + 0.5f) * UI::width;
                            p.y = (-p.y / p.w * 0.5f + 0.5f) * UI::height;
                            if (game->getLara(1)) {
                                p.x *= 0.5f;
                            }
                        } else
                            p = vec4(UI::width * 0.5f, UI::height * 0.5f, 0.0f, 0.0f);

                        UI::addPickup(item->getEntity().type, camera->cameraIndex, vec2(p.x, p.y));
                        saveStats.pickups++;

                        // TR3 boss artifacts end their level upon collection (as in the original)
                        if ((level->version & TR::VER_TR3) &&
                            ((type == TR::Entity::STONE_ITEM_1 && level->id == TR::LVL_TR3_TONYBOSS) ||
                             (type == TR::Entity::STONE_ITEM_2 && level->id == TR::LVL_TR3_AREA51)   ||
                             (type == TR::Entity::STONE_ITEM_3 && level->id == TR::LVL_TR3_OFFICE)   ||
                             (type == TR::Entity::STONE_ITEM_4 && level->id == TR::LVL_TR3_TRIBOSS)))
                            game->loadNextLevel();
                    }
                    pickupListCount = 0;
                }
                break;
            }
            case STATE_USE_KEY    :
            case STATE_USE_PUZZLE : {
                if (keyHole) {
                    if (animation.isFrameActive(state == STATE_USE_PUZZLE ? PUZZLE_FRAME : KEY_FRAME)) {
                        keyHole->activate();
                        if (keyItem) {
                            if (state == STATE_USE_KEY) {
                                keyItem->lockMatrix = false;
                                keyItem->flags.invisible = false; // TR2 shows it from here, posed by KeyItemInv
                            }
                            else
                                game->removeEntity(keyItem);
                        }

                        keyItem = NULL;
                        keyHole = NULL;
                    }
                }
                break;
            }
        }
    }

    virtual void update() {
        if (startAnim) { // not for a saved game
            startAnim = false;
            if (!laraStartPos.set && extraStart(level->id == TR::LVL_TR2_HOUSE ? LARA_EXTRA_START_HOUSE : LARA_EXTRA_START) && level->cameraFramesCount)
                camera->doCutscene(pos, angle.y); // the cinematic of the level shows it from its first frame (as in the original)
        }

        if (laraStartPos.set && camera->cameraIndex == 0) {
            laraStartPos.set = false;
            reset(laraStartPos.room, laraStartPos.pos, laraStartPos.angle * DEG2RAD);
            updateRoom(); // the given room may not contain the position
            updateZone();
        }

        for (int i = 0; i < COUNT(laraStartPos.give) && laraStartPos.give[i] != TR::Entity::NONE; i++) {
            TR::Entity::Type type = TR::Entity::Type(laraStartPos.give[i]);
            int n = laraStartPos.giveCount[i];
            if (n > 0) { // NAME:N, the count as it is in the inventory (the F11 info of a run)
                // if an ammo item is given with :N while its weapon is already owned, top up the weapon's rounds directly
                TR::Entity::Type wpn = TR::Entity::NONE;
                switch (type) {
                    case TR::Entity::AMMO_SHOTGUN      : wpn = TR::Entity::SHOTGUN;      break;
                    case TR::Entity::AMMO_MAGNUMS      : wpn = TR::Entity::MAGNUMS;      break;
                    case TR::Entity::AMMO_UZIS         : wpn = TR::Entity::UZIS;         break;
                    case TR::Entity::AMMO_AUTOPISTOLS  : wpn = TR::Entity::AUTOPISTOLS;  break;
                    case TR::Entity::AMMO_DESERT_EAGLE : wpn = TR::Entity::DESERT_EAGLE; break;
                    case TR::Entity::AMMO_HARPOON      : wpn = TR::Entity::HARPOON;      break;
                    case TR::Entity::AMMO_M16          : wpn = TR::Entity::M16;          break;
                    case TR::Entity::AMMO_MP5          : wpn = TR::Entity::MP5;          break;
                    case TR::Entity::AMMO_GRENADE      : wpn = TR::Entity::GRENADE;      break;
                    case TR::Entity::AMMO_ROCKET       : wpn = TR::Entity::ROCKET;       break;
                    default : ;
                }
                if (wpn != TR::Entity::NONE && game->invCount(wpn))
                    type = wpn;

                int *have = game->invCount(type);
                if (n > (have ? *have : 0))
                    game->invAdd(type, n - (have ? *have : 0), false);
            } else
                game->invAdd(type, 1);
            laraStartPos.give[i]      = TR::Entity::NONE;
            laraStartPos.giveCount[i] = 0;
        }

        if (laraStartPos.giveAll) {
            laraStartPos.giveAll = false;
            giveLevelItems();
        }

        if (laraStartPos.activate[0] >= 0 && laraStartPos.wait < 1.0f)
            laraStartPos.wait += Core::deltaTime;

        for (int i = 0; i < COUNT(laraStartPos.activate) && laraStartPos.activate[i] >= 0 && laraStartPos.wait >= 1.0f; i++) {
            int index = laraStartPos.activate[i];
            laraStartPos.activate[i] = -1;
            if (index < level->entitiesBaseCount && level->entities[index].controller) {
                Controller *c = (Controller*)level->entities[index].controller;
                c->flags.active = TR::ACTIVE;
                c->activate();
            }
        }

        if (Input::state[camera->cameraIndex][cLook] && Input::lastState[camera->cameraIndex] == cAction)
            camera->changeView(!camera->firstPerson);

        if (level->isCutsceneLevel()) {
            updateAnimation(true);

            updateLights();

            if (fixRoomIndex()) {
                for (int i = 0; i < COUNT(braid); i++) {
                    if (braid[i]) {
                        braid[i]->update();
                    }
                }
            }
        } else {
            switch (usedItem) {
                case TR::Entity::INV_MEDIKIT_SMALL :
                case TR::Entity::INV_MEDIKIT_BIG   :
                    if (health < LARA_MAX_HEALTH || poison > 0.0f) {
                        damageTime = LARA_DAMAGE_TIME;
                        health = min(LARA_MAX_HEALTH, health + (usedItem == TR::Entity::INV_MEDIKIT_SMALL ? LARA_MAX_HEALTH / 2 : LARA_MAX_HEALTH));
                        poison = 0.0f;
                        game->playSound(TR::SND_HEALTH, pos, Sound::PAN);
                        inventory->remove(usedItem);
                    }
                    usedItem = TR::Entity::NONE;
                default : ;
            }

            if (boat)
                updateBoat();
            else if (skidoo)
                updateSkidoo();
            else if (quad)
                updateQuad();
            else if (bigGun)
                updateBigGun();
            else if (kayak)
                updateKayak();
            else if (ride)
                updateRide();
            else if (extraAnim)
                updateExtra();
            else
                Character::update();

            if (health > 0.0f && level->isAbyss(int(pos.y))) // fallen below the floor of the level (as in the original)
                hit(health);
            for (int i = 0; i < COUNT(braid); i++) {
                if (braid[i]) {
                    braid[i]->update();
                }
            }
        }
        
        camera->update();

        if (hitTimer > 0.0f) {
            hitTimer -= Core::deltaTime;
            if (hitTimer > 0.0f)
                Input::setJoyVibration(camera->cameraIndex, 0.5f, 0.5f);
            else
                Input::setJoyVibration(camera->cameraIndex, 0, 0);
        }

        if (level->isCutsceneLevel())
            return;

        updateElectric();

        if (damageTime > 0.0f)
            damageTime = max(0.0f, damageTime - Core::deltaTime);

        if (stand == STAND_UNDERWATER && !dozy) {
            if (oxygen > 0.0f)
                oxygen -= Core::deltaTime;
            else
                hit(Core::deltaTime * 150.0f);
        } else if (stand == STAND_WADE && inSwamp() && pos.y - getSwampLevel() > LARA_SWAMP_HEAD) { // the head is under the mud
            if (health > 0.0f) {
                if (oxygen > 0.0f)
                    oxygen = max(0.0f, oxygen - Core::deltaTime * LARA_SWAMP_AIR);
                else
                    hit(Core::deltaTime * LARA_SWAMP_DAMAGE);
            }
        } else if (!(ride && ride->getEntity().type == TR::Entity::HYDRO_PROPELLER))
            if (oxygen < LARA_MAX_OXYGEN && health > 0.0f)
                oxygen = min(LARA_MAX_OXYGEN, oxygen + Core::deltaTime * 10.0f);

        if (level->version & TR::VER_TR3) {
            if (poison > 0.0f) {
                if (health <= 0.0f || dozy) {
                    poison = 0.0f;
                } else {
                    // tomb3 control.cpp:252-259: capped at 256, does not auto-grow, deals (poison/16) every 64 frames (~7.5 HP/s max)
                    poison = min(LARA_POISON_MAX, poison);
                    float drain = (poison / 16.0f) * (30.0f / 64.0f) * Core::deltaTime;
                    health = max(0.0f, health - drain);
                    if (health <= 0.0f) {
                        poison = 0.0f;
                        hit(1.0f);
                    }
                }
            }
            // tomb3 laramisc.cpp:731-796: cold water exposure meter (Antarctica / RX-Tech Mines)
            if ((level->id == TR::LVL_TR3_ANTARC || level->id == TR::LVL_TR3_MINES) && !dozy && health > 0.0f) {
                float ticks = Core::deltaTime * 30.0f;
                if (stand == STAND_UNDERWATER)
                    exposure = max(0.0f, exposure - 2.0f * ticks);
                else if (stand == STAND_ONWATER || (stand == STAND_WADE && !inSwamp()))
                    exposure = max(0.0f, exposure - 1.0f * ticks);
                else
                    exposure = min(LARA_MAX_EXPOSURE, exposure + 1.0f * ticks);
                if (exposure <= 0.0f)
                    hit(10.0f * ticks);
            }
            // the sprint runs out in 4 seconds and comes back as fast, it starts with all of it only (as in the original)
            if (state == STATE_DASH)
                dash = max(0.0f, dash - Core::deltaTime);
            else
                dash = min(LARA_DASH_TIME, dash + Core::deltaTime);
            // out of the climb into a crawlspace she is ducked still on the stand of the hang
            keepDucked = state == STATE_HANG_TO_DUCK
                      || ((stand == STAND_GROUND || stand == STAND_HANG) && isCrouchState() && testKeepDucked());
        }

        usedItem = TR::Entity::NONE;

        // a static or heavy trigger camera goes back to her when its time is up (by the camera itself)
        if (camera->mode != Camera::MODE_CUTSCENE && camera->mode != Camera::MODE_STATIC && camera->mode != Camera::MODE_HEAVY) {
            camera->mode = (emptyHands() || health <= 0.0f) ? Camera::MODE_FOLLOW : Camera::MODE_COMBAT;
            if (input & LOOK)
                camera->mode = Camera::MODE_LOOK;
        }

        if (keyItem && !(level->version & TR::VER_TR1)) {
            // the hand of TR2 holds nothing (as in the original), the alignment below is for
            // the models of TR1; the key shows in its hole from KEY_FRAME on
            keyItem->flags.invisible = true;
        } else if (keyItem) {
            keyItem->flags.invisible = animation.frameIndex < (state == STATE_USE_KEY ? 70 : 30);
            keyItem->lockMatrix = true;
            mat4 &m = keyItem->matrix;
            Basis b;

            if (state == STATE_USE_KEY) {
                b = getJoint(10);
                b.rot = b.rot * quat(vec3(0, 1, 0), PI * 0.5f);
                b.translate(vec3(0, 120, 0));
            } else {
                vec3 rot(0.0f);
                
                // TODO: hardcode item-hand alignment 8)
                rot.x = -PI * 0.5f;

                if (animation.frameIndex < 55)
                    b = getJoint(13);
                else
                    b = getJoint(10);

                b.translate(vec3(0, 48, 0));

                if (rot.x != 0.0f) b.rot = b.rot * quat(vec3(1, 0, 0), rot.x);
                if (rot.y != 0.0f) b.rot = b.rot * quat(vec3(0, 1, 0), rot.y);
                if (rot.z != 0.0f) b.rot = b.rot * quat(vec3(0, 0, 1), rot.z);
            }

            keyItem->joints[0] = b;

            m.identity();
            m.setRot(b.rot);
            m.setPos(b.pos);
            //m = getMatrix();
        }
    }

    virtual void updateAnimation(bool commands) {
        Controller::updateAnimation(commands);
        updateWeapon();

        if (stand == STAND_UNDERWATER)
            specular = LARA_MIN_SPECULAR;
        else
            if (specular > LARA_MIN_SPECULAR)
                specular = max(LARA_MIN_SPECULAR, specular - LARA_WET_TIMER * Core::deltaTime);

        if (state == STATE_MIDAS_DEATH || state == STATE_MIDAS_USE) {
            uint32 sparklesMask = getMidasMask();

            if (state == STATE_MIDAS_DEATH)
                visibleMask = sparklesMask ^ 0xFFFFFFFF;

            timer += Core::deltaTime;
            if (timer >= 1.0f / 30.0f) {
                timer -= 1.0f / 30.0f;
                addSparks(sparklesMask);
            }
        }
    }

    virtual void updateVelocity() {
        if (level->version & TR::VER_TR3) {
        // the current of TR3 lets her go slowly, a sixteenth of its speed a frame
            if (stand != STAND_UNDERWATER && stand != STAND_ONWATER) {
                flowVelocity = vec3(0);
                flowActive   = false;
            } else if (flowActive) {
                flowActive = false;
            } else {
                float decay = powf(15.0f / 16.0f, Core::deltaTime * 30.0f);
                flowVelocity.x *= decay;
                flowVelocity.y  = 0.0f; // tomb3 LaraWaterCurrent: vertical sink pull stops immediately when leaving sink
                flowVelocity.z *= decay;
                if (flowVelocity.length2() < SQR(4.0f / 256.0f))
                    flowVelocity = vec3(0);
            }
        } else
            flowVelocity = vec3(0);

        if (zipline) {
            velocity = vec3(0.0f);
            return;
        }

        if (!(input & DEATH) && !level->isCutsceneLevel()) {
            checkTrigger(this, false);
            checkGong();
        }

    // get turning angle
        float w = ((input & WALK) && state != STATE_WALK) ? 0.0f : ((input & LEFT) ? -1.0f : ((input & RIGHT) ? 1.0f : 0.0f));

        if (state == STATE_SWIM || state == STATE_GLIDE)
            w *= TURN_WATER_FAST;
        else if (state == STATE_TREAD || state == STATE_SURF_TREAD || state == STATE_SURF_SWIM || state == STATE_SURF_BACK)
            w *= TURN_WATER_FAST;
        else if (state == STATE_CRAWL || state == STATE_CRAWL_BACK || state == STATE_ALL4_TURN_LEFT || state == STATE_ALL4_TURN_RIGHT)
            w *= (state == STATE_CRAWL_BACK) ? -LARA_TURN_CRAWL : LARA_TURN_CRAWL;
        else if (state == STATE_RUN || state == STATE_DASH) {
            float turnFast = (state == STATE_DASH) ? (TURN_FAST * 0.5f) : TURN_FAST; // tomb3 lara_as_dash: half run turn rate
            if (Core::settings.detail.stereo == Core::Settings::STEREO_VR)
                w *= turnFast;
            else
                w *= sign(w) != sign(tilt) ? 0.0f : w * turnFast * tilt / LARA_TILT_MAX;
        } else if (state == STATE_FAST_TURN)
            w *= TURN_FAST;
        else if (state == STATE_FAST_BACK)
            w *= TURN_FAST_BACK;
        else if (state == STATE_TURN_LEFT || state == STATE_TURN_RIGHT || state == STATE_WALK || (state == STATE_STOP && animation.index == ANIM_LANDING))
            w *= TURN_NORMAL;
        else if (state == STATE_FORWARD_JUMP)
            w *= TURN_JUMP;
        else if (state == STATE_BACK || state == STATE_WADE || state == STATE_MONKEY_SWING)
            w *= TURN_SLOW;
        else if (state == STATE_HANG_TURN_LEFT)
            w = -TURN_SLOW;
        else if (state == STATE_HANG_TURN_RIGHT)
            w =  TURN_SLOW;
        else
            w = 0.0f;

        if (w != 0.0f)
            rotateY(w * rotFactor.y * Core::deltaTime); // turns her velocity too: a turn in the jump bends its path (as move_angle of the original)
    // pitch (underwater only)
        if (stand == STAND_UNDERWATER && (((input & FORTH) != 0) ^ ((input & BACK) != 0)))
            rotateX(((input & FORTH) ? -TURN_WATER_SLOW : TURN_WATER_SLOW) * rotFactor.x * Core::deltaTime);

    // get animation direction
        angleExt = angle.y;
        switch (state) {
            case STATE_BACK :
            case STATE_SURF_BACK  :
            case STATE_BACK_JUMP  :
            case STATE_FAST_BACK  :
            case STATE_SLIDE_BACK :
            case STATE_ROLL_END   :
            case STATE_CRAWL_BACK :
                angleExt += PI;
                break;
            case STATE_LEFT_JUMP  :
            case STATE_STEP_LEFT  :
            case STATE_SURF_LEFT  :
            case STATE_HANG_LEFT  :
            case STATE_CLIMB_LEFT :
            case STATE_MONKEY_LEFT :
                angleExt -= PI * 0.5f;
                break;
            case STATE_RIGHT_JUMP :
            case STATE_STEP_RIGHT :
            case STATE_SURF_RIGHT :
            case STATE_HANG_RIGHT  :
            case STATE_CLIMB_RIGHT :
            case STATE_MONKEY_RIGHT :
                angleExt +=  PI * 0.5f;
                break;
        }

        switch (stand) {
            case STAND_AIR :
                applyGravity(velocity.y);
                if (velocity.y >= 154.0f && state == STATE_FALL)
                    game->playSound(TR::SND_SCREAM, pos, Sound::PAN | Sound::UNIQUE);
                /*
                if (state == STATE_FALL || state == STATE_FAST_DIVE) {
                    velocity.x *= 0.95 * Core::deltaTime;
                    velocity.z *= 0.95 * Core::deltaTime;
                }
                */
                break;
            case STAND_GROUND  :
            case STAND_WADE    :
            case STAND_SLIDE   :
            case STAND_HANG    :
            case STAND_ONWATER : {

                switch (state) {
                    case STATE_SURF_SWIM  :
                    case STATE_SURF_BACK  :
                    case STATE_SURF_LEFT  :
                    case STATE_SURF_RIGHT :
                        speed = min(speed + 30.0f * LARA_WATER_ACCEL * Core::deltaTime, LARA_SURF_SPEED);
                        break;
                    default :
                        speed = animation.getSpeed();
                        if (state == STATE_CRAWL_BACK)
                            speed = fabsf(speed); // these animations go back by their speed, the others by their direction
                        if (stand == STAND_WADE && inSwamp())
                            speed *= 0.5f;
                }

                if (stand == STAND_ONWATER || isLadderState() || inMonkey()) {
                    velocity.x = sinf(angleExt) * speed;
                    velocity.z = cosf(angleExt) * speed;
                    velocity.y = 0.0f;
                } else {
                    TR::Level::FloorInfo info;
                    if (stand == STAND_HANG)
                        getLedgeInfo(pos + getDir() * (LARA_RADIUS + 2.0f), pos.y - LARA_HANG_OFFSET, info);
                    else
                        getFloorInfo(getRoomIndex(), pos, info);

                    vec3 v(sinf(angleExt), 0.0f, cosf(angleExt));
                    velocity = info.getSlant(v) * speed;

                // a slide goes its speed on the level and down the slope with it (the original moves her by it on the
                // level and drops her onto the floor): along the slope she went 28 to 40 a frame on the steep ones and
                // the rolling ball behind her (60) caught her up 2 to 3 times as fast (Temple of Xian)
                    if (stand == STAND_SLIDE) {
                        float h = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
                        if (h > EPS)
                            velocity *= fabsf(speed) / h;
                    }

                // the take-off of a jump down a slope keeps its height and goes on at the speed of its animation: the
                // original moves her by it on the level and turns the gravity on with the jump command only. Along the
                // slope she slid down before the jump (125 and more on a steep one) and missed the ledge it reaches
                    if (velocity.y > 0.0f && stand != STAND_HANG && isTakeOff())
                        velocity = v * speed;

                // the run of the landing goes on the level, as long as it lasts
                    if (landRun > 0.0f && stand == STAND_GROUND && state == STATE_RUN) {
                        float step = speed * Core::deltaTime * 30.0f;
                        velocity = v * (step > landRun ? speed * landRun / step : speed);
                        landRun  = step > EPS ? landRun - step : 0.0f;
                    }
                }
                break;
            }
            case STAND_UNDERWATER : {
                if (animation.index == ANIM_TO_UNDERWATER)
                    speed = 15.0f;
                if (state == STATE_SWIM)
                    speed = min(speed + 30.0f * LARA_WATER_ACCEL * Core::deltaTime, LARA_SWIM_SPEED);
                if (state == STATE_TREAD || state == STATE_GLIDE)
                    speed = max(speed - 30.0f * LARA_SWIM_FRICTION * Core::deltaTime, 0.0f);
                velocity = vec3(angle.x, angle.y) * speed;
                // TODO: apply flow velocity
                break;
            }
        }

        if (state == STATE_DEATH || state == STATE_UNDERWATER_DEATH)
            velocity.x = velocity.z = 0.0f;
    }

    virtual void updatePosition() { // TODO: sphere / bbox collision
        if (level->isCutsceneLevel())
            return;

        if (zipline) {
            if (state == STATE_DEATH_SLIDE && zipline->state != Zipline::STATE_GRAB) {
                pos       = zipline->pos;
                roomIndex = zipline->getRoomIndex();
            }
            return;
        }

        if (extraAnim) // she plays a special animation in place, without collisions (as in the original)
            return;

        // tilt control
        vec2 vTilt(LARA_TILT_SPEED * Core::deltaTime, LARA_TILT_MAX);
        if (stand == STAND_UNDERWATER)
            vTilt *= 2.0f;
        vTilt *= rotFactor.y;
        bool VR = (Core::settings.detail.stereo == Core::Settings::STEREO_VR) && camera->firstPerson;
        updateTilt((input & WALK) == 0 && (state == STATE_RUN || state == STATE_DASH || (state == STATE_STOP && animation.index == ANIM_LANDING) || stand == STAND_UNDERWATER) && !VR, vTilt.x, vTilt.y);

        collisionOffset = vec3(0.0f);

        bool hitWall = checkCollisions();
        if (boat || skidoo || quad || bigGun || kayak || ride)
            return;

        if (hitWall || (velocity + flowVelocity + collisionOffset).length2() >= 1.0f) { // TODO: stop & smash anim
            vec3 oldPos = pos;

            move();

            statsDistDelta += (pos - oldPos).length();
            while (statsDistDelta >= UNITS_PER_METER) {
                statsDistDelta -= UNITS_PER_METER;
                saveStats.distance++;
            }
        }
    }

    virtual vec3 getPos() {
        return level->isCutsceneLevel() ? getViewPoint() : pos;
    }

    // the original takes a push back when it runs her into a wall, up a step or under a low ceiling (ItemPushLara),
    // a push out of a creature may be long enough to take her past the edge of a sector in one go
    bool canPushTo(const vec3 &offset) {
        float len = offset.length();
        if ((stand != STAND_GROUND && stand != STAND_AIR) || len < EPS)
            return true;

        vec3 dir = offset * (1.0f / len);
        vec3 points[] = { pos + offset, pos + offset + dir * LARA_RADIUS };
        for (int i = 0; i < COUNT(points); i++) {
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), points[i], info);
            if (pos.y - info.floor > 256 + 128 || info.floor - info.ceiling < LARA_HEIGHT || info.ceiling > pos.y - LARA_HEIGHT)
                return false;
        }
        return true;
    }

    // ObjectCollision of TR3: the glass over a button keeps her away from it, open it's above her head
    void pushOutOf(Controller *controller) {
        if (stand == STAND_HANG)
            return;

        vec3 d    = pos + collisionOffset - controller->pos;
        Box  box  = controller->getBoundingBoxLocal();
        Box  body = getBoundingBoxLocal();
        if (d.y + body.max.y <= box.min.y || d.y + body.min.y >= box.max.y)
            return;

        vec3 p = d.rotateY(controller->angle.y);
        box.expand(vec3(LARA_RADIUS, 0.0f, LARA_RADIUS));
        if (p.x <= box.min.x || p.x >= box.max.x || p.z <= box.min.z || p.z >= box.max.z || !collide(controller, false))
            return;

        p += box.pushOut2D(p);
        p  = (p.rotateY(-controller->angle.y) + controller->pos) - pos;
        p.y = 0.0f;
        if (canPushTo(p))
            collisionOffset = vec3(p.x, collisionOffset.y, p.z);
    }

    // the original turns the push of a static mesh round where it takes her into a wall or up a high step (the end of
    // GetCollisionInfo): down on a crate next to a fence (Antarctica, room 47) she was pushed at the fence every frame,
    // the wall took all her moves back with the push and she was stuck in the crate for good
    bool canPushOutTo(const vec3 &p, float height) {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        return info.floor >= p.y - 512.0f && info.ceiling <= p.y - height;
    }

    bool checkCollisions() {
    // check static objects, those of the rooms around her too: on a ledge she may be in the room above the one its fence
    // belongs to
        vec3  p      = pos;
        float height = LARA_HEIGHT;
        if (stand == STAND_UNDERWATER) {
            height = LARA_HEIGHT_WATER;
            p.y   += height * 0.5f;
        } else if (stand == STAND_GROUND && isCrouchState())
            height = LARA_HEIGHT_DUCK;
        Box box(p - vec3(LARA_RADIUS, height, LARA_RADIUS), p + vec3(LARA_RADIUS, 0.0f, LARA_RADIUS));

        int16 rooms[9];
        int   count = isLadderState() ? 0 : getStaticRooms(p, height, rooms); // on a ladder they don't push her (as in the original)
        for (int i = 0; i < count; i++) {
            const TR::Room &room = level->rooms[rooms[i]];
            for (int j = 0; j < room.meshesCount; j++) {
                Box meshBox;
                if (!overlapStatic(room.meshes[j], p, height, meshBox)) continue;
            // the next one is tested from where this one leaves her, two at the same place don't push her twice as far
                vec3 push = meshBox.pushOut2D(box);
                if (!canPushOutTo(p + push, height))
                    push = -push;
                p += push;
                box.translate(push);
                collisionOffset += push;
            }
        }

    // check enemies & doors
        for (int i = 0; i < level->entitiesCount; i++) {
            const TR::Entity &e = level->entities[i];

            Controller *controller = (Controller*)e.controller;

            if (!controller || controller->flags.invisible || !controller->isCollider()) continue;

            if (e.type == TR::Entity::TRAP_DOOR_1 || e.type == TR::Entity::TRAP_DOOR_2) continue;
            if (e.type == TR::Entity::TRAP_FLOOR || e.type == TR::Entity::TRAP_BOARDS) continue; // a floor to stand on, it has no sides to push her with (as in the original)

            Dragon *dragon = dragonOf(e, controller);
            if (dragon && (!dragon->isDown() && dragon->health <= 0.0f)) continue; // melted away

            if (e.isEnemy()) { // enemies block Lara even before they are triggered
                if (e.type != TR::Entity::ENEMY_REX && ((Character*)controller)->health <= 0 && !dragon) continue;
                float maxRange = (e.type == TR::Entity::ENEMY_REX || dragon) ? (COLLIDE_MAX_RANGE * 2.0f) : COLLIDE_MAX_RANGE;
                if (fabsf(pos.x - controller->pos.x) > maxRange ||
                    fabsf(pos.z - controller->pos.z) > maxRange ||
                    fabsf(pos.y - controller->pos.y) > maxRange) continue;
            } else {
            // fast distance check for object
                if (e.type != TR::Entity::HAMMER_HANDLE && e.type != TR::Entity::HAMMER_BLOCK && e.type != TR::Entity::SCION_HOLDER)
                    if (fabsf(pos.x - controller->pos.x) > COLLIDE_MAX_RANGE || 
                        fabsf(pos.z - controller->pos.z) > COLLIDE_MAX_RANGE || 
                        fabsf(pos.y - controller->pos.y) > COLLIDE_MAX_RANGE) continue;
            }

            if (e.isBoulder() && !controller->flags.unused &&
                (controller->flags.active || !(level->version & TR::VER_TR2)))
                continue; // a rolling boulder doesn't push, it crushes (a TR2 one blocks before it rolls, as in the original)

            if (e.type == TR::Entity::WINDOW_1 && fabsf(speed * cosf(angle.y - controller->angle.y)) >= WINDOW_SMASH_SPEED) {
                vec3 dir = pos - vec3(0.0f, 128.0f, 0.0f) - controller->pos;
                Box box = controller->getBoundingBoxLocal();
                box.expand(vec3(LARA_RADIUS + 50.0f, 0.0f, LARA_RADIUS + 50.0f));
                box.max.y += LARA_HEIGHT;
                if (box.contains(dir.rotateY(controller->angle.y))) {
                    ((BreakableWindow*)controller)->smash();
                    continue;
                }
            }

            if (e.isAnimating()) {
                pushOutOf(controller);
                continue;
            }

            vec3 dir = pos - vec3(0.0f, 128.0f, 0.0f) - controller->pos;
            vec3 p   = dir.rotateY(controller->angle.y);

            Box box = controller->getBoundingBoxLocal();
            box.expand(vec3(LARA_RADIUS + 50.0f, 0.0f, LARA_RADIUS + 50.0f));
            box.max.y += LARA_HEIGHT;

            if (!box.contains(p)) // TODO: Box vs Box or check Lara's head point? (check thor hammer handle)
                continue;

            // ducking or on all fours she passes under what is over her: a door raised over a low passage pushed her out of it
            if (stand == STAND_GROUND && isCrouchState() && pos.y - LARA_HEIGHT_DUCK >= controller->pos.y + box.max.y - LARA_HEIGHT)
                continue;

            // the dragon lying down reaches as far as its bounds, its spheres lie up off the floor (as the original
            // the halves lie at the same place, either offers the dagger)
            if (dragon && dragon->isDown()) {
                int touched = touchDragonDown(dragon, controller);
                if (touched == 2)
                    return false;
                if (touched == 1)
                    continue;
            }

            if (!collide(controller, false))
                continue;

            if (e.isEnemy() && controller->walledFrom(this))
                continue; // an enemy behind a closed door neither touches nor pushes her

            controller->touchedBy(controller->collide(this, false));


            if ((e.type == TR::Entity::VEHICLE_SNOWMOBILE_RED || e.type == TR::Entity::VEHICLE_SNOWMOBILE_BLACK) && !inVehicle()) {
                int anim = skidooGetOn((Snowmobile*)controller);
                if (anim) {
                    mountSkidoo((Snowmobile*)controller, anim);
                    return false;
                }
            }

            if (e.type == TR::Entity::VEHICLE_QUADBIKE && !inVehicle()) {
                int anim = quadGetOn((Quadbike*)controller);
                if (anim) {
                    mountQuad((Quadbike*)controller, anim);
                    return false;
                }
            }

            if (e.type == TR::Entity::BIG_GUN && !inVehicle()) {
                BigGun *bg = (BigGun*)controller;
                if ((input & ACTION) && emptyHands() && bg->canMount(this)) {
                    mountBigGun(bg);
                    return false;
                }
            }

            if (e.type == TR::Entity::VEHICLE_KAYAK && !inVehicle()) {
                Kayak *ky = (Kayak*)controller;
                int side = ((input & ACTION) && emptyHands()) ? ky->canMount(this) : 0;
                if (side) {
                    mountKayak(ky, side);
                    return false;
                }
            }

            if ((e.type == TR::Entity::VEHICLE_MINECART || e.type == TR::Entity::HYDRO_PROPELLER) && !inVehicle()) {
                int anim = ((input & ACTION) && emptyHands() && health > 0.0f) ? ((Ride*)controller)->getOn(this) : -1;
                if (anim >= 0) {
                    mountRide((Ride*)controller, anim);
                    return false;
                }
            }

            if (e.type == TR::Entity::VEHICLE_BOAT && !boat) {
                int getOn = boatGetOn((SpeedBoat*)controller);
                if (getOn) {
                    mountBoat((SpeedBoat*)controller, getOn);
                    return false;
                }
                // falling down onto it (from a dock), let her drop in to get on
                if (stand == STAND_AIR && velocity.y > 0.0f && pos.y <= controller->pos.y)
                    continue;
            }

        // push Lara out of objects and walking enemies (flying ones and the dead don't block, except the huge T-Rex body as in the original),
        // but not while she hangs, shimmies, climbs or pulls up (enable_baddie_push is off there in the original): a closed door
        // under the ledge would push her off the wall, out of reach of the ledge to climb onto
            if (stand != STAND_HANG && (!e.isEnemy() || (!((Character*)controller)->flying && (((Character*)controller)->health > 0.0f || e.type == TR::Entity::ENEMY_REX || dragon)))) {
                Box pushBox = box;
                if (e.isEnemy() && (level->version & (TR::VER_TR2 | TR::VER_TR3))) { // out of the bounds of the creature alone (no big push), she may stand at its jaws
                    pushBox = controller->getBoundingBoxLocal();
                    pushBox.max.y += LARA_HEIGHT;
                }
                if (pushBox.contains(p)) {
                    p += pushBox.pushOut2D(p);
                    p = (p.rotateY(-controller->angle.y) + controller->pos) - pos;
                    if (canPushTo(vec3(p.x, 0.0f, p.z)))
                        collisionOffset += vec3(p.x, 0.0f, p.z);
                }
            }

            if (e.type == TR::Entity::ENEMY_REX && ((Character*)controller)->health <= 0)
                return true;
            if (!e.isEnemy() || e.type == TR::Entity::ENEMY_BAT || controller->flags.active != TR::ACTIVE)
                return true;

            if (canHitAnim()) { // TODO: check enemy type and health here
            // a creature no taller than a step doesn't make her flinch (as in the original)
                if (level->version & TR::VER_TR3) {
                    Box b = controller->getBoundingBoxLocal();
                    if (b.max.y - b.min.y <= 256.0f)
                        return true;
                }
            // get hit dir, the sound comes once for as long as they touch (the direction is kept in TR1 only)
                if (hitDir == -1 && !hitTouch) {
                    if (health > 0)
                        game->playSound(TR::SND_HIT, pos, Sound::PAN);
                    hitTime = 0.0f;
                }
                hitTouch = true;

                if (level->version & TR::VER_TR1) // TODO: check hit animation indices for TR2 and TR3
                    hitDir = angleQuadrant(dir.rotateY(angle.y + PI * 0.5f).angleY(), 0.25f);
                return true;
            }
        };

        hitTouch = false;

        if (lightning && lightning->flash && !lightning->armed) {
            if (hitDir == -1)
                hitTime = 0.0f;
            hitDir = rand() % 4;
        } else {
            hitDir = -1;
            lightning = NULL;
        }
        return false;
    }

    #ifdef _OS_3DS // for some reason move() math works incorrect on 3DS
        #pragma GCC push_options
        #pragma GCC optimize ("O0")
    #endif

    // on the ground and in the air she belongs to the room of her middle, as in the original: on a floor opening (a
    // trapdoor) she stays in the room above, jumping up to a ledge over a lower opening she meets it from the room above
    virtual void updateRoom() {
        // climbing up onto a ledge on the room border ends with the feet right on it, the body tells the room above
        if (stand == STAND_GROUND || stand == STAND_AIR || inMonkey() || state == STATE_HANG_UP || state == STATE_HANDSTAND || state == STATE_HANG_TO_DUCK) {
            level->getSector(roomIndex, pos - vec3(0.0f, LARA_HEIGHT * 0.5f, 0.0f));
            level->getWaterInfo(getRoomIndex(), pos, waterLevel, waterDepth);
        } else
            Controller::updateRoom();
    }

    void move() {
        if (stand == STAND_HANG && isLadderState()) {
            moveLadder();
            updateRoom();
            return;
        }

        if (stand == STAND_HANG && inMonkey()) {
            moveMonkey();
            updateRoom();
            return;
        }

        if (stand == STAND_HANG && (state == STATE_HANG_LEFT || state == STATE_HANG_RIGHT) && getClimbStatus()) {
            moveLadderHang();
            updateRoom();
            return;
        }

        if (stand != STAND_AIR)
            jumpVelocity = vec3(0.0f);

        vec3 vel = (velocity + flowVelocity) * Core::deltaTime * 30.0f + collisionOffset;

    // the original adds the gravity of a whole frame (1/30 s) before it moves, so a jump rises 954 from a start at
    // -110, where the fall integrated over shorter frames rises up to 1008 (and reaches ledges out of reach in the
    // original, as the roof of Bartoli's Hideout before the blast). The step is corrected to the path of the
    // original at any frame rate: none at 30 FPS, half the gravity of a frame less at high ones
        if (stand == STAND_AIR) {
            float h = Core::deltaTime * 30.0f;
            float g = (velocity.y < 128.0f) ? GRAVITY : 1.0f;
            vel.y += g * (1.0f - h) * 0.5f * h;
        }

        vec3 opos(pos), offset(0.0f);

        float radius   = stand == STAND_UNDERWATER ? LARA_RADIUS_WATER : LARA_RADIUS;
        int maxHeight  = stand == STAND_UNDERWATER ? LARA_HEIGHT_WATER : LARA_HEIGHT;
        int minHeight  = 0;
        int maxAscent  = 256 + 128;
        int maxDescent = 0xFFFFFF;

        int room = getRoomIndex();

        if (state == STATE_WALK || state == STATE_BACK)
            maxDescent = maxAscent;
    // a slide goes up to 2 clicks (bad_neg = -STEP_L * 2 in the original), so it takes Lara out of a pit at the foot
    // of a slope onto the ledge around it (as the corner of room 84 of The Deck, 394 above its lowest point)
        if (stand == STAND_SLIDE)
            maxAscent = 256 * 2;
        if (stand == STAND_GROUND && isCrouchState()) {
            maxHeight = LARA_HEIGHT_DUCK;
            if (isCrawlState()) {
                maxAscent  = LARA_CRAWL_ASCENT;
                maxDescent = LARA_CRAWL_DESCENT;
            }
        }
        if (state == STATE_STEP_LEFT || state == STATE_STEP_RIGHT)
            maxAscent = maxDescent = 64;
        if (stand == STAND_ONWATER) {
            maxAscent = -int(LARA_SURF_FLOOR);
            maxHeight =  0;
            offset.y  = -1;
        }

        bool standHang = stand == STAND_HANG && state != STATE_HANG_UP && state != STATE_HANDSTAND && state != STATE_HANG_TO_DUCK && state != STATE_CRAWL_TO_HANG;

        if (standHang) {
            maxHeight = 0;
            maxAscent = maxDescent = 64;
            offset    = getDir() * (LARA_RADIUS + 32.0f);
            offset.y  -= LARA_HANG_OFFSET + 32;
        }
        if (stand == STAND_UNDERWATER) {
            offset.y += LARA_HEIGHT_WATER * 0.5f;
        }

    // while hanging only the slope along the wall matters (as in the original), a ledge may be steep towards/away from Lara
        vec2 slantAxis = standHang ? vec2(cosf(angle.y), -sinf(angle.y)) : vec2(0.0f);
    // wading, a steep slope going up ahead is a wall (as in the original): she does not walk up it out of the water
    // to slide back into it over and over
    // on all fours it is a wall too, and one going down a pit: she would slide, as high as she stands, and under a low
    // ceiling she was stuck there for good (Area 51, room 132)
        bool crawls = stand == STAND_GROUND && isCrawlState();
    // jumping up she drifts ahead, a ceiling ahead lower than her head stops her (bad_ceiling of the original). Under a wall
    // open at its foot she went on into the wall and came out on the floor of the room at its top (The Great Wall, room 83)
        int maxCeiling = (stand == STAND_AIR && state == STATE_UP_JUMP) ? LARA_JUMP_CEILING : int(Collision::NO_CEILING_LIMIT);
        collision = Collision(this, room, pos, offset, vel, radius, angleExt, minHeight, maxHeight, maxAscent, maxDescent, slantAxis, standHang, stand == STAND_WADE || crawls, maxCeiling, crawls);

        if (stand == STAND_UNDERWATER)
            keepOverFloor(opos);

        if (!standHang && (collision.side == Collision::LEFT || collision.side == Collision::RIGHT)) {
            float rot = TURN_WALL_Y * Core::deltaTime;
            rotateY((collision.side == Collision::LEFT) ? rot : -rot);
        }

        if (standHang && collision.side != Collision::FRONT) {
            offset.x = offset.z = 0.0f;
            minHeight  = LARA_HANG_OFFSET;
            maxDescent = 0xFFFFFF;
            maxAscent  = -LARA_HANG_OFFSET;
            vec3 p = pos;
            collision  = Collision(this, room, p, offset, vec3(0.0f), radius, angleExt, minHeight, maxHeight, maxAscent, maxDescent);
            if (collision.side == Collision::FRONT)
                pos = opos;
        }

        bool isLeftFoot = getLeadingFoot();

        if (stand == STAND_UNDERWATER) {
            if (collision.side == Collision::TOP)
                rotateX(-TURN_WALL_X * Core::deltaTime);
            if (collision.side == Collision::BOTTOM)
                rotateX( TURN_WALL_X * Core::deltaTime);
        }

        // the ceiling only stops the rise, the fall starts slowly (as in the original)
        if (stand == STAND_AIR && collision.side == Collision::TOP && velocity.y < 1.0f)
            velocity.y = 1.0f;

        if (collision.side == Collision::FRONT) {
            float floor = collision.info[Collision::FRONT].floor;
/*
            switch (angleQuadrant(angleExt - angle.y), 0.25f) {
                case 0 : collision.side = Collision::FRONT; LOG("FRONT\n"); break;
                case 1 : collision.side = Collision::RIGHT; LOG("RIGHT\n"); break;
                case 2 : collision.side = Collision::BACK;  LOG("BACK\n");  break;
                case 3 : collision.side = Collision::LEFT;  LOG("LEFT\n");  break;
            }
*/
        // a shimmy goes across her facing, yet a ledge too steep along the wall (or a wall at its end) stops it
            bool shimmy = standHang && (state == STATE_HANG_LEFT || state == STATE_HANG_RIGHT);
            if (velocity.dot(getDir()) <= EPS && !shimmy)
                collision.side = Collision::NONE;

        // hit the wall
            switch (stand) {
                case STAND_AIR :
                    if (state == STATE_UP_JUMP || state == STATE_REACH || state == STATE_FALL_BACK) {
                        if (velocity.x != 0.0f || velocity.z != 0.0f)
                            jumpVelocity = vec3(velocity.x, 0.0f, velocity.z);
                        velocity.x = velocity.z = 0.0f;
                    }

                    if (velocity.x != 0.0f || velocity.z != 0.0f) {
                        animation.setAnim(ANIM_SMASH_JUMP);
                        velocity.x = -velocity.x * 0.25f;
                        velocity.z = -velocity.z * 0.25f;
                        if (velocity.y < 1.0f)
                            velocity.y = 1.0f;
                    }
                    break;
                case STAND_GROUND :
                case STAND_HANG   :
                case STAND_WADE   :
                    if (opos.y - floor > (256 * 3 - 128) && (state == STATE_RUN || state == STATE_DASH)) {
                        if (input & ACTION) {
                            animation.setAnim(isLeftFoot ? ANIM_STAND_LEFT : ANIM_STAND_RIGHT);
                        } else {
                            animation.setAnim(isLeftFoot ? ANIM_SMASH_RUN_LEFT : ANIM_SMASH_RUN_RIGHT);
                        }
                    } else if (standHang) {
                    // she stays where she hangs, height too (as the original, old_pos): Collision moves her up or down the
                    // slope of the ledge and may keep the sideways step when the blocking sector is the one she hangs on
                        pos = opos;
                        velocity = vec3(0.0f);
                        animation.setAnim(ANIM_HANG, -21);
                    } else if (stand == STAND_HANG) {
                    // climbing up onto the ledge goes on as in the original, the room may be still the one below it
                    // (a ledge on the room border), so the sector under the ledge is taken for a low ceiling
                    } else if (isCrouchState()) {
                        if (state == STATE_CRAWL || state == STATE_CRAWL_BACK)
                            animation.setAnim(ANIM_ALL4S);
                    } else if (state != STATE_ROLL_START && state != STATE_ROLL_END)
                        animation.setAnim((state == STATE_RUN || state == STATE_WALK) ? (isLeftFoot ? ANIM_STAND_LEFT : ANIM_STAND_RIGHT) : ANIM_STAND);
                    velocity.x = velocity.z = 0.0f;
                    break;
                case STAND_UNDERWATER :
                    if (fabsf(angle.x) > TURN_WALL_X_CLAMP)
                        rotateX(TURN_WALL_X * Core::deltaTime * sign(angle.x));
                    else
                        pos.y = opos.y;
                    break;
                default : ;// no smash animation
            }
        } else {
            if (stand == STAND_GROUND && !isTakeOff()) { // the take-off keeps its height past an edge (as in the original)
                float floor = collision.info[Collision::NONE].floor;
                float h = floor - opos.y;

                if (h >= 128 && (state == STATE_WALK || state == STATE_BACK)) { // descend
                    if (state == STATE_WALK) animation.setAnim(isLeftFoot ? ANIM_WALK_DESCEND_LEFT : ANIM_WALK_DESCEND_RIGHT);
                    if (state == STATE_BACK) animation.setAnim(isLeftFoot ? ANIM_BACK_DESCEND_LEFT : ANIM_BACK_DESCEND_RIGHT);
                    pos.y = float(floor);
                } else if (h > -1.0f) {
                    pos.y = min(float(floor), pos.y + DESCENT_SPEED * Core::deltaTime);
                } else if (h > -128) {
                    pos.y = float(floor);
                } else if (h >= -(256 + 128) && (state == STATE_RUN || state == STATE_WALK) && !isCrouchState()) { // ascend
                    if (state == STATE_RUN)  animation.setAnim(isLeftFoot ? ANIM_RUN_ASCEND_LEFT  : ANIM_RUN_ASCEND_RIGHT);
                    if (state == STATE_WALK) animation.setAnim(isLeftFoot ? ANIM_WALK_ASCEND_LEFT : ANIM_WALK_ASCEND_RIGHT);
                    pos.y = float(floor);
                } else
                    pos.y = float(floor);
            }
            collision.side = Collision::NONE;
        }

        if (dozy) stand = STAND_GROUND;
        updateRoom();
        if (stand == STAND_UNDERWATER && !(waterLevel == 0.0f && waterDepth == 0.0f) && pos.y <= waterLevel) {
            if (waterLevel - pos.y < 256.0f) {
                pos.y = waterLevel;
                updateRoom();
                stand = STAND_ONWATER;
            } else
                stand = STAND_AIR;
        } else if (stand == STAND_UNDERWATER && !getRoom().flags.water && waterLevel == 0.0f && waterDepth == 0.0f) {
        // she swam out of the water sideways into a room with no water above or below her (over the edge of a
        // waterfall): she falls, forward at the speed she swam (as in the original, LaraControl LARA_UNDERWATER: speed =
        // fallspeed / 4, the step a frame of the swim)
            animation.setAnim(ANIM_FALL_FORTH);
            velocity = vec3(sinf(angle.y) * speed, 0.0f, cosf(angle.y) * speed);
            angle.x = angle.z = 0.0f;
            stand = STAND_AIR;
        }
        if (dozy) stand = STAND_UNDERWATER;
    }

    #ifdef _OS_3DS
        #pragma GCC pop_options
    #endif

    virtual void applyFlow(TR::Camera &sink) {
        if (stand != STAND_UNDERWATER && stand != STAND_ONWATER) return;

        if (level->version & TR::VER_TR3) {
        // the current of TR3 runs straight for its sink at four times its strength a frame, it takes her up by a
        // sixteenth of the difference a frame and brings her to the height of the sink the same way
            if (dozy)
                return;
            vec3  d   = vec3(float(sink.x) - pos.x, 0.0f, float(sink.z) - pos.z);
            float len = d.length();
            vec3  v   = len > 1.0f ? d * (float(sink.speed) * 4.0f / len) : vec3(0.0f);
            float k   = 1.0f - powf(15.0f / 16.0f, Core::deltaTime * 30.0f);
            flowVelocity.x += (v.x - flowVelocity.x) * k;
            flowVelocity.z += (v.z - flowVelocity.z) * k;
            flowVelocity.y  = (float(sink.y) - pos.y) / 16.0f;
            flowActive = true;
            return;
        }

        vec3 target = vec3(float(sink.x), float(sink.y), float(sink.z));

    #ifdef _DEBUG
        //delete[] dbgBoxes;
        //dbgBoxes = NULL;
    #endif

        if (box != sink.flags.boxIndex) {
            uint16 *boxes;
            uint16 count = game->findPath(0xFFFFFF, -0xFFFFFF, false, box, sink.flags.boxIndex, getZones(), &boxes);
        // the boxes of the path Lara is in already are passed (boxes overlap, the center of the next one may be
        // where she is and the flow held her there), she goes to the nearest point inside the first one she is not in
            int next = 1;
            while (next < count && level->boxes[boxes[next]].contains(int(pos.x), int(pos.z)))
                next++;

            if (next < count) {
            #ifdef _DEBUG
                //dbgBoxesCount = count;
                //dbgBoxes = new uint16[dbgBoxesCount];
                //memcpy(dbgBoxes, boxes, sizeof(uint16) * dbgBoxesCount);
            #endif
                TR::Box &b = level->boxes[boxes[next]];
                int insetX = min(256, (b.maxX - b.minX) / 2);
                int insetZ = min(256, (b.maxZ - b.minZ) / 2);
                target.x = float(clamp(int(pos.x), b.minX + insetX, b.maxX - insetX));
                if (target.y > b.floor)
                    target.y = float(b.floor);
                target.z = float(clamp(int(pos.z), b.minZ + insetZ, b.maxZ - insetZ));
            }
        }

        flowVelocity = vec3(0);
        if (!dozy) {
            float speed = sink.speed * 6.0f;
            flowVelocity.x = clamp(target.x - pos.x, -speed, +speed);
            flowVelocity.y = clamp(target.y - pos.y, -speed, +speed);
            flowVelocity.z = clamp(target.z - pos.z, -speed, +speed);

            if (stand == STAND_ONWATER)
                goUnderwater();
        }
    }

    uint32 getMidasMask() {
        if (state == STATE_MIDAS_USE)
            return JOINT_MASK_ARM_L3 | JOINT_MASK_ARM_R3;

        uint32 mask = 0;
        int frame = animation.frameIndex;
        if (frame > 4  ) mask |= JOINT_MASK_LEG_L3 | JOINT_MASK_LEG_R3;
        if (frame > 69 ) mask |= JOINT_MASK_LEG_L2;
        if (frame > 79 ) mask |= JOINT_MASK_LEG_L1;
        if (frame > 99 ) mask |= JOINT_MASK_LEG_R2;
        if (frame > 119) mask |= JOINT_MASK_LEG_R1 | JOINT_MASK_HIPS;
        if (frame > 134) mask |= JOINT_MASK_CHEST;
        if (frame > 149) mask |= JOINT_MASK_ARM_L1;
        if (frame > 162) mask |= JOINT_MASK_ARM_L2;
        if (frame > 173) mask |= JOINT_MASK_ARM_L3;
        if (frame > 185) mask |= JOINT_MASK_ARM_R1;
        if (frame > 194) mask |= JOINT_MASK_ARM_R2;
        if (frame > 217) mask |= JOINT_MASK_ARM_R3;
        if (frame > 224) mask |= JOINT_MASK_HEAD;
        return mask;
    }

    // the right hand with the paddle is a part of the model of the ride, her legs are in the hull
    const TR::Model* getRideHand() {
        return ((kayak && kayak->paddle) || (ride && ride->hand)) ? getLaraModel(TR::Entity::LARA_UPV) : NULL;
    }

    // TR3: back-mounted two-handed weapon is stored in slot JOINT_HEAD (14) of the weapon model, -1 for none
    int getBackModel() {
        if (!(level->version & TR::VER_TR3))
            return -1;
        TR::Entity::Type back = getItemBack();
        int index = back != TR::Entity::NONE ? level->extra.weapons[back] : -1;
        if (index < 0 || level->models[index].mCount <= JOINT_HEAD || !level->meshOffsets[level->models[index].mStart + JOINT_HEAD])
            return -1;
        return index;
    }

    virtual bool hasGeometry(MeshBuilder *mesh) {
        if (Character::hasGeometry(mesh))
            return true;
        const TR::Model *hand = getRideHand();
        int back = getBackModel();
        return (hand && mesh->hasGeometry(hand->index)) || (back > -1 && mesh->hasGeometry(back));
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (Core::pass != Core::passShadow && camera->eyeAtHead && game->getCamera() == camera) { // looking about from her eyes, held off a wall they may be in her chest
            flags.rendered = true;
            return;
        }

        uint32 visMask = visibleMask;
        if (Core::pass != Core::passShadow && camera->firstPerson && camera->viewIndex == -1 && game->getCamera() == camera) // hide head in first person view // TODO: fix for firstPerson with viewIndex always == -1
            visibleMask &= ~JOINT_MASK_HEAD;

        const TR::Model *paddle = getRideHand();
        if (paddle)
            visibleMask &= ~((kayak ? JOINT_MASK_LOWER : 0) | JOINT_MASK_ARM_R3);

        bool rendered = flags.rendered;
        flags.rendered = false;
        Controller::render(frustum, mesh, type, caustics);
        bool visible   = flags.rendered; // not culled in this pass
        flags.rendered |= rendered;

        if (paddle && visible) {
            for (int i = 0; i < paddle->mCount; i++)
                joints[i].w = (i == JOINT_ARM_R3) ? 1.0f : 0.0f;
            Core::setBasis(joints, paddle->mCount);
            mesh->renderModel(int(paddle - level->models), caustics);
        }

        if (level->extra.laraJoints > -1) {
            const TR::Model *model = getModel();
            for (int i = 0; i < model->mCount; i++) {
                joints[i].w = 1.0f;
            }
            Core::setBasis(joints, model->mCount);
            mesh->renderModel(level->extra.laraJoints, caustics); 
        }

        if (visibleMask & JOINT_MASK_CHEST) {
            int backModel = getBackModel();
            if (backModel > -1) {
                Basis backJoints[JOINT_MAX];
                memset(backJoints, 0, sizeof(backJoints));
                backJoints[JOINT_HEAD].rot = joints[JOINT_CHEST].rot;
                backJoints[JOINT_HEAD].pos = joints[JOINT_HEAD].pos;
                backJoints[JOINT_HEAD].w   = 1.0f;
                Core::setBasis(backJoints, JOINT_MAX);
                mesh->renderModel(backModel, caustics);
            }
        }

        visibleMask = visMask;

        for (int i = 0; i < COUNT(braid); i++) {
            if (braid[i] && visibleMask) { // no hair when she's blown to pieces
                braid[i]->render(mesh);
            }
        }

        if (state == STATE_MIDAS_DEATH /* && Core::pass == Core::passCompose */) {
            game->setRoomParams(getRoomIndex(), Shader::MIRROR, 1.2f, 1.0f, 0.2f, 1.0f, false);
        /* catsuit test
            game->setRoomParams(getRoomIndex(), Shader::MIRROR, 0.3f, 0.3f, 0.3f, 1.0f, false);
            Core::updateLights();
        */
            GAPI::Texture *dtex = Core::active.textures[sDiffuse];

            environment->bind(sDiffuse);
            visibleMask ^= 0xFFFFFFFF;
            Controller::render(frustum, mesh, type, caustics);
            visibleMask ^= 0xFFFFFFFF;

            if (dtex) dtex->bind(sDiffuse);
        }
    }
};

#endif
