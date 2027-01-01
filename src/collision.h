#ifndef H_COLLISION
#define H_COLLISION

#include "core.h"
#include "utils.h"
#include "format.h"
#include "controller.h"

struct Collision {
    enum { NO_CEILING_LIMIT = 0xFFFFFF };
    enum Side { NONE, LEFT, RIGHT, FRONT, BACK, TOP, BOTTOM } side;

    struct Info {
        int room, roomAbove, roomBelow;
        int climb;
        float floor, ceiling;
    } info[4];

    vec2 slantAxis; // when set, only the slant along this axis counts as steep (e.g. along the wall while hanging)
    bool ledge;     // the hands on a ledge: its floor only counts, not the ceiling over it (as in the original)
    bool slopesAreWalls; // a steep slope going up ahead is a wall (slopes_are_walls of the original, while wading and on all fours)
    bool slopesArePits;  // a steep slope going down ahead is a pit, she stops before it (slopes_are_pits, on all fours)
    float ceilingLimit;  // a ceiling ahead lower than this height is a wall (bad_ceiling of the original, while jumping up)

    Collision() : side(NONE), ledge(false), slopesAreWalls(false), slopesArePits(false), ceilingLimit(NO_CEILING_LIMIT) {}

    Collision(Controller *controller, int roomIndex, vec3 &pos, const vec3 &offset, const vec3 &velocity, float radius, float angle, int minHeight, int maxHeight, int maxAscent, int maxDescent, const vec2 &slantAxis = vec2(0.0f), bool ledge = false, bool slopesAreWalls = false, int maxCeiling = NO_CEILING_LIMIT, bool slopesArePits = false) : slantAxis(slantAxis), ledge(ledge), slopesAreWalls(slopesAreWalls), slopesArePits(slopesArePits), ceilingLimit(NO_CEILING_LIMIT) {
        if (velocity.x != 0.0f || velocity.z != 0.0f) // the way it moves, whichever, or is pushed (the facing of a standing one)
            angle = normalizeAngle(PI2 + vec2(velocity.z, velocity.x).angle());
        pos += velocity;

        int q = angleQuadrant(angle, 0.25f);

        const vec2 v[] = {
            vec2( -radius,  radius ),
            vec2(  radius,  radius ),
            vec2(  radius, -radius ),
            vec2( -radius, -radius ),
        };

        const vec2 &l = v[q], &r = v[(q + 1) % 4];

        vec2 f = (q %= 2) ? vec2(l.x, radius * cosf(angle)) : vec2(radius * sinf(angle), l.y),
                p(pos.x, pos.z),
                d(0.0F);

        vec3 hpos = pos + offset;

        int height = maxHeight - minHeight;

        getFloor(controller->level, roomIndex, vec3(pos.x, hpos.y, pos.z));

        if (checkHeight(controller, roomIndex, hpos, vec2(0.0f), height, 0xFFFFFF, 0xFFFFFF, side = NONE)) {
            pos.x -= velocity.x;
            pos.z -= velocity.z;
            side = FRONT;
            return;
        }

        float hCell = ledge ? 0.0f : info[NONE].ceiling - (hpos.y - maxHeight);
        if (hCell > 0) {
            if (hCell > 128) {
                pos.x -= velocity.x;
                pos.z -= velocity.z;
                side = FRONT;
            } else {
                pos.y = info[NONE].ceiling + maxHeight - offset.y;
                side  = TOP;
            }
        }

        float hFloor = info[NONE].floor - (hpos.y + minHeight);
        if (hFloor < 0 && hFloor > -256) {
            pos.y = info[NONE].floor - minHeight - offset.y;
            side  = BOTTOM;
        }

        if (maxCeiling != NO_CEILING_LIMIT) // how far the ceiling ahead may come down past the top of the head
            ceilingLimit = pos.y + offset.y - maxHeight + maxCeiling;

        if (checkHeight(controller, roomIndex, hpos, f, height, maxAscent, maxDescent, FRONT)) {
            d = vec2(-velocity.x, -velocity.z);
            q ^= 1;
            d[q] = getOffset(p[q] + f[q], p[q]);
        } else if (checkHeight(controller, roomIndex, hpos, l, height, maxAscent, maxDescent, LEFT)) {
            d[q] = getOffset(p[q] + l[q], p[q] + f[q]);
        } else if (checkHeight(controller, roomIndex, hpos, r, height, maxAscent, maxDescent, RIGHT)) {
            d[q] = getOffset(p[q] + r[q], p[q] + f[q]);
        } else
            return;

        pos += vec3(d.x, 0.0f, d.y);
    }

    inline bool checkHeight(Controller *controller, int roomIndex, const vec3 &pos, const vec2 &offset, int height, int maxAscent, int maxDescent, Side side) {
        TR::Level::FloorInfo info;
        controller->getFloorInfo(roomIndex, pos + vec3(offset.x, 0.0f, offset.y), info);

        Info &inf = this->info[side];
        inf.room      = info.roomNext != TR::NO_ROOM ? info.roomNext : roomIndex;
        inf.roomAbove = info.roomAbove;
        inf.roomBelow = info.roomBelow;
        inf.floor     = info.floor;
        inf.ceiling   = info.ceiling;
        inf.climb     = info.climb;

        bool steep = (slantAxis.x == 0.0f && slantAxis.y == 0.0f) ? (abs(info.slantX) > 2 || abs(info.slantZ) > 2) : (fabsf(info.slantX * slantAxis.x + info.slantZ * slantAxis.y) > 1.5f); // hanging, the original stops a shimmy where the hands are 60 apart in height (200 apart along the wall): a slope of 1 is 50, of 2 is 100 (the limit is between them, the axis is not exact)

        // a ledge under a low ceiling (slanting down to it) is held all the same
        bool lowCeiling = !ledge && ((info.ceiling == info.floor) || (info.floor - info.ceiling < height) || (info.ceiling > pos.y));

        if (side == FRONT && info.ceiling > ceilingLimit)
            lowCeiling = true;

        if (lowCeiling || (pos.y - info.floor > maxAscent) || (info.floor - pos.y > maxDescent) ||
            (maxAscent == maxDescent && (maxAscent <= 256 + 128) && steep) ||
            (slopesAreWalls && side != NONE && steep && info.floor < pos.y) ||
            (slopesArePits  && side != NONE && steep && info.floor > pos.y)) {
            this->side = side;
            return true;
        }
        return false;
    }

    inline float getOffset(float from, float to) {
        int a = int(from) / 1024;
        int b = int(to)   / 1024;

        from -= float(a * 1024.0f);

        if (b == a)
            return 0.0f;
        else if (b > a)
            return -from + 1025.0f;
        return -from - 1.0f;
    }

    static int getFloor(TR::Level *level, int &roomIndex, const vec3 &pos) {
        int dx, dz, x = int(pos.x), z = int(pos.z);

        TR::Room::Sector *s = &level->getSector(roomIndex, x, z, dx, dz);
        while (s->ceiling * 256 > pos.y && s->roomAbove != TR::NO_ROOM) {
            roomIndex = s->roomAbove;
            s = &level->getSector(roomIndex, x, z, dx, dz);
        }

        return s->floor * 256;
    }
};

#endif