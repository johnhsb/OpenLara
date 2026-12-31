#ifndef H_RAPIDS_MIST
#define H_RAPIDS_MIST

#include "core.h"
#include "format.h"
#include "frustum.h"
#include "mesh.h"

// The white water and the mist of the rapids of TR3 (Madubu Gorge), an addition of OpenLara at the high water quality. The
// rapids are flat animated faces with a texture that repeats on each of them: one running surface is drawn over them, some
// layers of a drifting mist lie over it and puffs of spray rise between them. The mist covers what's under it and isn't
// added as the one of the waterfalls (WaterFX), nothing can be added to white water. All take the color of the room.

#define RAPIDS_WATER_LIFT   12.0f       // of the drawn water over the faces of the level
#define RAPIDS_WATER_RANGE  28672.0f    // the coordinates are shorts
#define RAPIDS_CREST_WIDTH  190.0f      // half of the band of spray
#define RAPIDS_MIST_LAYERS  4
#define RAPIDS_MIST_BOTTOM  24.0f       // over the water, of the lowest layer
#define RAPIDS_MIST_HEIGHT  260.0f      // from the lowest layer to the top one
#define RAPIDS_MIST_RANGE   16384.0f    // of two of the layers
#define RAPIDS_MIST_NEAR    8192.0f     // of the other two and the puffs
#define RAPIDS_MIST_FADE    3072.0f
#define RAPIDS_MIST_SPEED   0.6f        // sectors a second
#define RAPIDS_MIST_RELAX   48
#define RAPIDS_FALL_RELAX   200
#define RAPIDS_POOL_LIGHT   84          // at least, of the spray at a pool: it catches the light, a dark room would hide it
#define RAPIDS_POOL_FALL    60          // the same, at the foot of a see-through fall
#define RAPIDS_POOL_WIDTH   120.0f      // as RAPIDS_CREST_WIDTH, at a pool
#define RAPIDS_POOL_CREST   0.5f        // opacity of the band there, a full one is a white wall on the clear water
#define RAPIDS_DROP_TICK    (1.0f / 30.0f)
#define RAPIDS_DROP_RANGE   10240.0f    // of the falls that make waves on a pool
#define RAPIDS_DROP_COUNT   4           // at most, a tick: each one is a pass over the surface
#define RAPIDS_DROP_RATE    0.35f       // for a fall, a tick

struct RapidsMist {

    enum Edge { // what is over an edge (or at a corner) of a face
        EDGE_WATER = 0,     // more water
        EDGE_CREST = 1,     // water too, but it turns there: the lip or the foot of a fall
        EDGE_SHORE = 3,
    };

    struct Point { // a corner of the faces, shared by them
        vec3  pos;
        vec3  flow;     // where the water runs, y - a slope gives it
        vec3  sum;
        float turn;     // the angle of the faces around it, less than a full turn is a shore
        bool  shore;
        float across;   // of a fall: the place along it, the pattern of the water goes on over all its faces
        ubyte4 light;
    };

    struct Face {
        int   room;
        int   count;
        int   points[4];
        vec3  center;
        float radius;
        vec3  normal;
        bool  additive; // a fall that is see-through
        bool  pool;     // a fall that ends at a pool
        uint8 clear[4]; // at the corners: 255 - it runs into a pool, 0 - muddy, of the rapids
        uint8 edges[4];   // from the corner to the next one
        uint8 corners[4];
        vec3  fall;     // where a fall faces, y is 0; zero for the level water
    };

    struct Crest {
        int    room;
        vec3   a, b;
        ubyte4 light;
        bool   foot;    // no water under it
        float  width;   // half of the band
        bool   ends[2]; // at a pool it turns there, two bands would show as a wedge
        int    face, edge;
    };

    Array<Point> points;
    Array<Face>  faces;
    Array<Crest> crests;
    Array<uint8> additive;  // for each texture: of a see-through fall
    float dropTimer;
    float dropCount;        // the part of a drop left from the tick before

    RapidsMist() : dropTimer(0.0f), dropCount(0.0f) {}

    // the water that falls into a pool beats on it, the waves run out from there: drops for the simulation of the surface
    void updateDrops(IGame *game, const vec3 &viewPos) {
        dropTimer += Core::deltaTime;
        if (dropTimer < RAPIDS_DROP_TICK) return;
        dropTimer = min(dropTimer - RAPIDS_DROP_TICK, RAPIDS_DROP_TICK); // no more than that after a slow frame

        int list[64], count = 0;
        for (int i = 0; i < crests.length && count < COUNT(list); i++) {
            const Crest &crest = crests[i];
            if (faces[crest.face].pool && ((crest.a + crest.b) * 0.5f - viewPos).length2() < SQR(RAPIDS_DROP_RANGE))
                list[count++] = i;
        }
        if (!count) return;

        dropCount += min(count * RAPIDS_DROP_RATE, float(RAPIDS_DROP_COUNT));
        for (; dropCount >= 1.0f; dropCount -= 1.0f) {
            const Crest &crest = crests[list[rand() % count]];
            vec3 pos = crest.a + (crest.b - crest.a) * randf();
            game->waterDrop(pos, 96.0f + randf() * 96.0f, 0.06f + randf() * 0.08f);
        }
    }

    int addPoint(const vec3 &pos, const Color32 &color, Array<int> &table) {
        uint32 h = uint32(int(pos.x)) * 73856093u ^ uint32(int(pos.y)) * 19349663u ^ uint32(int(pos.z)) * 83492791u;
        for (;; h++) {
            int &slot = table.items[h & (table.length - 1)];
            if (slot == -1) {
                Point p;
                p.pos   = pos;
                p.flow  = p.sum = vec3(0.0f);
                p.turn  = 0.0f;
                p.across = 0.0f;
                p.light = ubyte4(color.r, color.g, color.b, 255);
                return slot = points.push(p);
            }
            if ((points[slot].pos - pos).length2() < 1.0f)
                return slot;
        }
    }

    static int getFrames(const uint16 *animTexNext, int texture) {
        if (animTexNext[texture] == 0xFFFF)
            return 0;
        int frames = 1;
        for (int i = animTexNext[texture]; i != texture && i != 0xFFFF && frames < 64; i = animTexNext[i])
            frames++;
        return frames;
    }

    static vec3 getNormal(const TR::Room &room, const TR::Face &f) {
        const short3 &a = room.data.vertices[f.vertices[0]].pos;
        const short3 &b = room.data.vertices[f.vertices[1]].pos;
        const short3 &c = room.data.vertices[f.vertices[2]].pos;
        return vec3(float(b.x - a.x), float(b.y - a.y), float(b.z - a.z)).cross(vec3(float(c.x - a.x), float(c.y - a.y), float(c.z - a.z))).normal();
    }

    // the water has 4 or 8 frames; the animated banks (rock with foam at its foot) have 3
    bool isWater(const TR::Level &level, const uint16 *animTexNext, int texture) const {
        if (level.objectTextures[texture].attribute != 0)
            return additive.items[texture] != 0;
        return getFrames(animTexNext, texture) > 3;
    }

    // the additive textures are the light on the water, but the ones with 8 frames on a steep face are falls
    void initAdditive(const TR::Level &level, const uint16 *animTexNext) {
        additive.resize(level.objectTexturesCount);
        memset(additive.items, 0, level.objectTexturesCount);
        for (int r = 0; r < level.roomsCount; r++) {
            const TR::Room &room = level.rooms[r];
            if (room.flags.water) continue;
            for (int i = 0; i < room.data.fCount; i++) {
                const TR::Face &f = room.data.faces[i];
                if (level.objectTextures[f.flags.texture].attribute == 2 && getFrames(animTexNext, f.flags.texture) == 8 && fabsf(getNormal(room, f).y) < 0.6f)
                    additive[f.flags.texture] = 1;
            }
        }
    }

    void init(TR::Level &level, const uint16 *animTexNext) {
        points.clear();
        faces.clear();
        crests.clear();

        if (!(level.version & TR::VER_TR3) || level.getDeathTile() != TR::HIT_RAPIDS || !animTexNext)
            return;

        initAdditive(level, animTexNext);

        int count = 0;
        for (int r = 0; r < level.roomsCount; r++)
            for (int i = 0; i < level.rooms[r].data.fCount; i++)
                if (animTexNext[level.rooms[r].data.faces[i].flags.texture] != 0xFFFF)
                    count++;

        int size = 64;
        while (size < count * 8) size *= 2;
        Array<int> table;
        table.resize(size);
        for (int i = 0; i < size; i++) table.items[i] = -1;

        Array<int> fallTable; // the falls have points of their own, they don't turn the flow of the level water
        fallTable.resize(size);
        for (int i = 0; i < size; i++) fallTable.items[i] = -1;

        for (int r = 0; r < level.roomsCount; r++) {
            const TR::Room &room = level.rooms[r];
            if (room.flags.water) continue;
            for (int i = 0; i < room.data.fCount; i++) {
                const TR::Face &f = room.data.faces[i];
                if (!isWater(level, animTexNext, f.flags.texture))
                    continue;

                Face face;
                face.room   = r;
                face.count  = f.triangle ? 3 : 4;
                face.center = vec3(0.0f);
                vec3 p[4];
                for (int j = 0; j < face.count; j++) {
                    const short3 &v = room.data.vertices[f.vertices[j]].pos;
                    p[j] = room.getOffset() + vec3(float(v.x), float(v.y), float(v.z));
                    face.center += p[j];
                }
                face.center *= 1.0f / face.count;

                vec3 n = getNormal(room, f);
                face.fall   = vec3(0.0f);
                face.normal = n;
                face.additive = level.objectTextures[f.flags.texture].attribute != 0;
                face.pool   = false;
                face.radius = 0.0f;
                for (int j = 0; j < face.count; j++)
                    face.radius = max(face.radius, (p[j] - face.center).length());

                if (fabsf(n.y) < 0.6f || face.additive) { // a fall
                    vec3 dir = vec3(-n.x, 0.0f, -n.z);
                    if (dir.length2() < 0.01f) continue;
                    dir = dir.normal();
                    face.fall = dir;
                    for (int j = 0; j < face.count; j++) {
                        face.points[j] = addPoint(p[j], room.data.vertices[f.vertices[j]].color, fallTable);
                        Point &point = points[face.points[j]];
                        point.flow  += dir;
                        point.flow.y = 1.0f;
                        point.turn   = PI2;
                    }
                    faces.push(face);
                    continue;
                }

                vec3  slope(-n.x / n.y, 0.0f, -n.z / n.y); // y goes down
                float steep = slope.length();

                for (int j = 0; j < face.count; j++) {
                    int index = face.points[j] = addPoint(p[j], room.data.vertices[f.vertices[j]].color, table);

                    vec3 a = p[(j + 1) % face.count] - p[j];
                    vec3 b = p[(j + face.count - 1) % face.count] - p[j];
                    a.y = b.y = 0.0f;

                    Point &point = points[index];
                    point.turn += acosf(clamp(a.normal().dot(b.normal()), -1.0f, 1.0f));
                    if (steep > 0.02f) {
                        point.flow  += slope * (min(1.0f, steep * 4.0f) / steep);
                        point.flow.y = 1.0f;
                    }
                }
                faces.push(face);
            }
        }

    // the level water between the slopes runs as the water around it
        for (int k = 0; k < RAPIDS_MIST_RELAX; k++) {
            for (int i = 0; i < faces.length; i++) {
                const Face &face = faces[i];
                vec3 s(0.0f);
                for (int j = 0; j < face.count; j++) {
                    const vec3 &flow = points[face.points[j]].flow;
                    s += vec3(flow.x, 0.0f, flow.z);
                }
                for (int j = 0; j < face.count; j++)
                    points[face.points[j]].sum += vec3(s.x, float(face.count), s.z);
            }
            for (int i = 0; i < points.length; i++) {
                Point &p = points[i];
                if (p.flow.y == 0.0f && p.sum.y > 0.0f)
                    p.flow = vec3(p.sum.x / p.sum.y, 0.0f, p.sum.z / p.sum.y);
                p.sum = vec3(0.0f);
            }
        }

        for (int i = 0; i < points.length; i++) {
            Point &p = points[i];
            p.shore  = p.turn <= PI2 - 0.2f;
            p.flow.y = 0.0f;
            float len = p.flow.length();
            p.flow = len > 1e-3f ? p.flow * (RAPIDS_MIST_SPEED / len) : vec3(0.0f);
        }

        initAcross();
        initClear(level);
        initEdges(level);
    }

    static bool isSame(const vec3 &a, const vec3 &b) {
        return (a - b).length2() < 4.0f;
    }

    static bool isNear(const Face &a, const Face &b) {
        return (b.center - a.center).length2() < SQR(a.radius + b.radius + 8.0f);
    }

    const vec3& corner(const Face &face, int index) const {
        return points.items[face.points[index % face.count]].pos;
    }

    // the place along a fall. On each face it has to grow along the horizontal and stay the same down the fall, the faces
    // turn from each other, so it's the best fit for all the edges
    void initAcross() {
        Array<int> known;
        known.resize(points.length);
        memset(known.items, 0, points.length * sizeof(int));

        int falls = 0;
        for (int i = 0; i < faces.length; i++) {
            if (faces[i].fall.length2() == 0.0f || known[faces[i].points[0]]) continue;
            int fall = known[faces[i].points[0]] = ++falls;
            for (bool found = true; found; ) { // spread over the faces that touch it
                found = false;
                for (int k = 0; k < faces.length; k++) {
                    const Face &face = faces[k];
                    if (face.fall.length2() == 0.0f) continue;
                    for (int j = 0; j < face.count; j++) {
                        int a = face.points[j], b = face.points[(j + 1) % face.count];
                        if (known[a] == known[b]) continue;
                        float d = getAcross(face, a, b);
                        if (known[a])
                            points[b].across = points[a].across + d;
                        else
                            points[a].across = points[b].across - d;
                        known[a] = known[b] = fall;
                        found = true;
                    }
                }
            }
        }

        for (int i = 0; i < points.length; i++)
            points[i].sum = vec3(0.0f);
        for (int n = 0; n < RAPIDS_FALL_RELAX; n++) {
            for (int k = 0; k < faces.length; k++) {
                const Face &face = faces[k];
                if (face.fall.length2() == 0.0f) continue;
                for (int j = 0; j < face.count; j++) {
                    int a = face.points[j], b = face.points[(j + 1) % face.count];
                    float d = getAcross(face, a, b);
                    points[b].sum += vec3(points[a].across + d, 1.0f, 0.0f);
                    points[a].sum += vec3(points[b].across - d, 1.0f, 0.0f);
                }
            }
            for (int i = 0; i < points.length; i++) {
                Point &p = points[i];
                if (p.sum.y > 0.0f)
                    p.across = p.sum.x / p.sum.y;
                p.sum = vec3(0.0f);
            }
        }

    // the faces of a fall that goes all the way around (a column of water) pull each point both ways, the place along it comes
    // out the same everywhere and the threads are lost. A slanted projection meets itself there, none of the usual sides is flat
        Array<vec2> fit;
        Array<vec3> origin;
        fit.resize(falls + 1);
        origin.resize(falls + 1);
        for (int i = 0; i <= falls; i++) fit.items[i] = vec2(0.0f);
        for (int i = 0; i < points.length; i++) origin.items[known[i]] = points[i].pos;
        for (int i = 0; i < faces.length; i++) {
            const Face &face = faces[i];
            if (face.fall.length2() == 0.0f) continue;
            for (int j = 0; j < face.count; j++) {
                int a = face.points[j], b = face.points[(j + 1) % face.count];
                float d = getAcross(face, a, b);
                fit.items[known[a]] += vec2((points[b].across - points[a].across) * d, d * d);
            }
        }
        for (int i = 0; i < points.length; i++) {
            Point &p = points[i];
            const vec2 &f = fit.items[known.items[i]];
            if (known.items[i] && f.x < f.y * 0.5f) {
                vec3 d = p.pos - origin.items[known.items[i]];
                p.across = d.x + d.z * 0.75f;
            }
        }
    }

    float getAcross(const Face &face, int a, int b) const {
        vec3 d = points.items[b].pos - points.items[a].pos;
        return d.x * face.fall.z - d.z * face.fall.x;
    }

    // muddy over the rapids, clear over a pool, with a slow change from one to the other
    void initClear(TR::Level &level) {
        Array<uint8> clear;
        clear.resize(faces.length);
        for (int i = 0; i < faces.length; i++) {
            vec3 p = faces[i].center + faces[i].fall * 512.0f;
            clear[i] = level.isDeadlyFloor(faces[i].room, int(p.x), int(p.z)) ? 0 : 255;
        }

        for (int i = 0; i < faces.length; i++) {
            Face &a = faces[i];
            int sum[4] = { 0 }, count[4] = { 0 };
            for (int k = 0; k < faces.length; k++) {
                const Face &b = faces[k];
                if (!isNear(a, b)) continue;
                for (int j = 0; j < a.count; j++)
                    for (int m = 0; m < b.count; m++)
                        if (isSame(corner(a, j), corner(b, m))) {
                            sum[j] += clear[k];
                            count[j]++;
                        }
            }
            for (int j = 0; j < 4; j++)
                a.clear[j] = count[j] ? sum[j] / count[j] : clear[i];
        }
    }

    float fallHeight(const Face &face) const {
        if (face.fall.length2() == 0.0f)
            return 1e6f;
        float a = corner(face, 0).y, b = a;
        for (int i = 1; i < face.count; i++) {
            a = min(a, corner(face, i).y);
            b = max(b, corner(face, i).y);
        }
        return b - a;
    }

    float getBottom(const Face &face) const {
        float y = corner(face, 0).y;
        for (int i = 1; i < face.count; i++)
            y = max(y, corner(face, i).y);
        return y;
    }

    bool isFoot(const Face &face) const { // of a fall, it runs into the level water there
        for (int i = 0; i < face.count; i++)
            if (face.edges[i] == EDGE_CREST && corner(face, i).y > face.center.y && corner(face, i + 1).y > face.center.y)
                return true;
        return false;
    }

    // the surface of a pool lies at the edge, on either side of it. Its own faces are the light on the water, they aren't here
    static bool isOverPool(const TR::Level &level, const vec3 &a, const vec3 &b, const vec3 &dir) {
        vec3 c = (a + b) * 0.5f;
        for (int i = 0; i < level.roomsCount; i++) {
            const TR::Room &room = level.rooms[i];
            if (!room.flags.water || fabsf(float(room.info.yTop) - c.y) > 64.0f) continue;
            for (int side = -1; side <= 1; side += 2) {
                int x = (int(c.x + dir.x * 64.0f * side) - room.info.x) / 1024;
                int z = (int(c.z + dir.z * 64.0f * side) - room.info.z) / 1024;
                if (x > 0 && z > 0 && x < room.xSectors - 1 && z < room.zSectors - 1 && room.sectors[x * room.zSectors + z].roomAbove != TR::NO_ROOM)
                    return true;
            }
        }
        return false;
    }

    static ubyte4 getPoolLight(const ubyte4 &light, int least = RAPIDS_POOL_LIGHT) {
        int k = max(int(light.x), max(int(light.y), int(light.z)));
        int d = max(0, least - k); // it goes up by as much for all, so it gets less of the color of the room
        return ubyte4(light.x + d, light.y + d, light.z + d, light.w);
    }

    // a fall that ends at a pool throws up the spray as one that ends at the rapids
    void addPoolCrests(const TR::Level &level, int index) {
        Face &face = faces[index];
        for (int i = 0; i < index; i++)
            if (faces[i].count == face.count && isSame(faces[i].center, face.center)) // the back of it
                return;

        for (int i = 0; i < face.count; i++) {
            const vec3 &a = corner(face, i), &b = corner(face, i + 1);
            if (face.edges[i] != EDGE_SHORE || min(a.y, b.y) <= face.center.y || fabsf(a.y - b.y) > 64.0f || !isOverPool(level, a, b, face.fall))
                continue;
            Crest crest;
            crest.room  = face.room;
            crest.a     = a;
            crest.b     = b;
            crest.light = getPoolLight(points[face.points[i]].light);
            crest.foot  = true;
            crest.width = min(RAPIDS_POOL_WIDTH, fallHeight(face) * 0.22f);
            crest.face  = index;
            crest.edge  = i;
            crest.ends[0] = crest.ends[1] = false;
            crests.push(crest);
            face.edges[i] = EDGE_CREST;
            face.pool     = true;
        }
    }

    void initEdges(const TR::Level &level) {
        for (int i = 0; i < faces.length; i++) {
            Face &a = faces[i];
            for (int j = 0; j < 4; j++) {
                a.edges[j]   = j < a.count ? EDGE_SHORE : EDGE_WATER;
                a.corners[j] = EDGE_WATER;
            }

            for (int k = 0; k < faces.length; k++) {
                const Face &b = faces[k];
                if (k == i || !isNear(a, b) || (a.count == b.count && isSame(a.center, b.center))) // the back of it
                    continue;
                for (int j = 0; j < a.count; j++) {
                    const vec3 &p = corner(a, j), &q = corner(a, j + 1);
                    for (int m = 0; m < b.count; m++) {
                        const vec3 &s = corner(b, m), &t = corner(b, m + 1);
                        if (!(isSame(p, s) && isSame(q, t)) && !(isSame(p, t) && isSame(q, s)))
                            continue;
                        uint8 kind = (a.fall.length2() > 0.0f) != (b.fall.length2() > 0.0f) ? EDGE_CREST : EDGE_WATER;
                        float height = min(fallHeight(a), fallHeight(b));
                        if (kind == EDGE_CREST && k > i && height < 1e6f && fabsf(p.y - q.y) < 0.7f * (p - q).length()) {
                            Crest crest;
                            crest.room  = a.room;
                            crest.a     = p;
                            crest.b     = q;
                            crest.light = points[a.points[j]].light;
                            crest.foot  = max(a.center.y, b.center.y) < (p.y + q.y) * 0.5f + 64.0f;
                            crest.width = min(RAPIDS_CREST_WIDTH, height * 0.22f);
                            crest.face  = i;
                            crest.edge  = j;
                            crest.ends[0] = crest.ends[1] = false;
                            crests.push(crest);
                        }
                        a.edges[j] = min(a.edges[j], kind);
                    }
                }
            }

            if (a.fall.length2() > 0.0f)
                addPoolCrests(level, i);
        }

        for (int i = 0; i < crests.length; i++) {
            Crest &a = crests[i];
            if (!faces[a.face].pool) continue;
            for (int k = 0; k < crests.length; k++) {
                const Crest &b = crests[k];
                if (k == i || !faces[b.face].pool || fabsf((a.b - a.a).normal().dot((b.b - b.a).normal())) > 0.7f) continue;
                a.ends[0] |= isSame(a.a, b.a) || isSame(a.a, b.b);
                a.ends[1] |= isSame(a.b, b.a) || isSame(a.b, b.b);
            }
        }

    // a face that has only the corner at a shore or a crest has to go on with the one beside it
        for (int i = 0; i < faces.length; i++) {
            const Face &a = faces[i];
            for (int k = 0; k < faces.length; k++) {
                Face &b = faces[k];
                if (!isNear(a, b)) continue;
                for (int j = 0; j < a.count; j++) {
                    if (a.edges[j] == EDGE_WATER) continue;
                    for (int m = 0; m < b.count; m++)
                        if (isSame(corner(b, m), corner(a, j)) || isSame(corner(b, m), corner(a, j + 1)))
                            b.corners[m] = max(b.corners[m], a.edges[j]);
                }
            }
        }
    }

    static float fade(float dist, float range) {
        return clamp((range - dist) / RAPIDS_MIST_FADE, 0.0f, 1.0f);
    }

    static void flush(MeshBuilder *mesh, int &iCount, int &vCount) {
        mesh->renderBuffer(mesh->dynIndices, iCount, mesh->dynVertices, vCount);
        iCount = vCount = 0;
    }

    static void addFace(MeshBuilder *mesh, int count, int &iCount, int &vCount) {
        for (int i = 2; i < count; i++) {
            mesh->dynIndices[iCount++] = vCount;
            mesh->dynIndices[iCount++] = vCount + i - 1;
            mesh->dynIndices[iCount++] = vCount + i;
        }
        vCount += count;
    }

// the shader is set, origin - of the coordinates in it, whole numbers
    void render(MeshBuilder *mesh, const TR::Level &level, Frustum *frustum, const vec3 &viewPos, const vec3 &origin, float time) {
        int iCount = 0, vCount = 0;

    // the water itself, it hides the tiles of the animated texture
        for (int i = 0; i < faces.length; i++) {
            const Face &face = faces[i];
            if (!isVisible(level, frustum, viewPos, face, RAPIDS_WATER_RANGE)) continue;

            if (iCount + 6 > COUNT(mesh->dynIndices))
                flush(mesh, iCount, vCount);

            for (int j = 0; j < face.count; j++) {
                const Point &p = points[face.points[j]];
                vec3 lift  = vec3(0.0f, -1.0f, 0.0f);
                if (face.fall.length2() > 0.0f) // the same for all the faces of the point, or there are gaps between them
                    lift += p.flow * (1.0f / RAPIDS_MIST_SPEED);
                vec3 pos   = p.pos + lift * RAPIDS_WATER_LIFT - origin;

                Vertex &v  = mesh->dynVertices[vCount + j];
                v.coord    = short4(int16(pos.x), int16(pos.y), int16(pos.z), 0);
                v.coord.w  = (face.count == 3 ? 256 : 0) | (face.additive ? 512 : 0) | face.corners[0] | (face.corners[1] << 2) | (face.corners[2] << 4) | (face.corners[3] << 6);
                v.normal   = short4(int16(clamp(p.across * 0.5f, -32767.0f, 32767.0f)), face.clear[j] * 128, face.fall.length2() > 0.0f ? 32767 : 0, -32767);
                v.texCoord = short4(int16(p.flow.x * 32767.0f), int16(p.flow.z * 32767.0f), (j == 1 || j == 2) ? 32767 : 0, j >= 2 ? 32767 : 0);
                v.color    = ubyte4(face.edges[0] * 85, face.edges[1] * 85, face.edges[2] * 85, face.edges[3] * 85);
                v.light    = face.pool && face.additive && p.pos.y > face.center.y ? getPoolLight(p.light, RAPIDS_POOL_FALL) : p.light; // as the water over it at the top
                v.light.w  = uint8(255.0f * fade((p.pos - viewPos).length(), RAPIDS_WATER_RANGE));
            }
            addFace(mesh, face.count, iCount, vCount);
        }

        for (int l = 0; l < RAPIDS_MIST_LAYERS; l++) { // from the bottom to the top
            float h     = float(l) / float(RAPIDS_MIST_LAYERS - 1);
            float range = (l & 1) ? RAPIDS_MIST_NEAR : RAPIDS_MIST_RANGE;

            for (int i = 0; i < faces.length; i++) {
                const Face &face = faces[i];
                if (face.fall.length2() > 0.0f || !isVisible(level, frustum, viewPos, face, range)) continue;

                if (iCount + 6 > COUNT(mesh->dynIndices))
                    flush(mesh, iCount, vCount);

                for (int j = 0; j < face.count; j++) {
                    const Point &p = points[face.points[j]];
                    float edge = p.shore ? 0.0f : 1.0f; // no mist there
                    vec3  pos  = p.pos - vec3(0.0f, edge * (RAPIDS_MIST_BOTTOM + h * RAPIDS_MIST_HEIGHT), 0.0f) - origin;
                    float a    = edge * fade((p.pos - viewPos).length(), range);

                    Vertex &v  = mesh->dynVertices[vCount + j];
                    v.coord    = short4(int16(pos.x), int16(pos.y), int16(pos.z), 0);
                    v.normal   = short4(0, 0, 0, 0);
                    v.texCoord = short4(int16(p.flow.x * 32767.0f), int16(p.flow.z * 32767.0f), int16(h * 32767.0f), 0);
                    v.color    = ubyte4(255, 255, 255, 255);
                    v.light    = p.light;
                    v.light.w  = uint8(a * 255.0f);
                }
                addFace(mesh, face.count, iCount, vCount);
            }
        }

    // a band of spray along the crests, it hides the sharp line there
        for (int i = 0; i < crests.length; i++) {
            const Crest &crest = crests[i];
            vec3 center = (crest.a + crest.b) * 0.5f;
            if (!level.rooms[crest.room].flags.visible || (center - viewPos).length2() > SQR(RAPIDS_MIST_RANGE)) continue;
            if (frustum && !frustum->isVisible(center, (crest.b - crest.a).length() * 0.5f + RAPIDS_CREST_WIDTH * 2.0f)) continue;

            vec3 side = (crest.b - crest.a).cross(center - viewPos);
            float len = side.length();
            if (len < 1.0f) continue;
            side *= (side.y > 0.0f ? -crest.width : crest.width) / len; // up

            if (iCount + 6 > COUNT(mesh->dynIndices))
                flush(mesh, iCount, vCount);

            const uint8 *corners = faces[crest.face].corners;
            bool shoreA = crest.ends[0] || corners[crest.edge] == EDGE_SHORE;
            bool shoreB = crest.ends[1] || corners[(crest.edge + 1) % faces[crest.face].count] == EDGE_SHORE;

            for (int j = 0; j < 4; j++) {
                bool first = j == 0 || j == 3;
                const vec3 &p = first ? crest.a : crest.b;
                float y    = j < 2 ? 1.0f : -1.0f;
                float dist = (p - viewPos).length();
                vec3  c    = p + (viewPos - p) * (min(64.0f, dist * 0.5f) / max(dist, 1.0f)) + side * (crest.foot ? y + 0.7f : y) - origin;

                Vertex &v  = mesh->dynVertices[vCount + j];
                v.coord    = short4(int16(c.x), int16(c.y), int16(c.z), 0);
                v.normal   = short4(0, faces[crest.face].clear[first ? crest.edge : (crest.edge + 1) % faces[crest.face].count] * 128, 0, 16384);
                v.texCoord = short4(first ? (shoreA ? -32767 : 0) : (shoreB ? 32767 : 0), int16(y * 32767.0f), 0, 0); // it ends at the shore
                v.color    = ubyte4(255, 255, 255, 255);
                v.light    = crest.light;
                v.light.w  = uint8((faces[crest.face].pool ? 255.0f * RAPIDS_POOL_CREST : 255.0f) * fade(dist, RAPIDS_MIST_RANGE));
            }
            addFace(mesh, 4, iCount, vCount);
        }

    // the spray, it goes up, spreads and fades, each face at a time of its own
        for (int i = 0; i < faces.length; i++) {
            const Face &face = faces[i];
            bool fall = face.fall.length2() > 0.0f;
            if (fall && !isFoot(face)) continue;
            if ((!fall && (i % 3) == 0) || !isVisible(level, frustum, viewPos, face, RAPIDS_MIST_NEAR)) continue;

            bool shore = false;
            for (int j = 0; j < face.count; j++)
                shore |= points[face.points[j]].shore;
            if (shore) continue;

            const Point &p = points[face.points[0]];
            ubyte4 light = face.pool ? getPoolLight(p.light) : p.light;
            int count = face.pool ? 4 : 1;
            for (int k = 0; k < count; k++) {
                float t     = time * 0.45f + float(i) * 0.618f + float(k) * 0.27f;
                t -= floorf(t);
                float size  = (260.0f + 420.0f * t) * (fall ? 1.4f : 1.0f);
                vec3  pos   = face.center + vec3(sinf(i * 3.1f + k * 2.3f) * 300.0f, -size * 0.45f - t * 160.0f, cosf(i * 5.3f + k * 1.7f) * 300.0f);
                pos += p.flow * (face.additive && (k & 1) ? t * -900.0f : t * 900.0f); // a see-through one falls in the open, the spray goes to both sides of it
                if (face.pool) // low over the water
                    pos.y += getBottom(face) - face.center.y + t * 80.0f;
                else if (fall) // at the foot of it
                    pos.y += face.radius * 0.5f;
                float a     = sinf(t * PI) * (face.pool ? 0.75f : 0.55f) * fade((pos - viewPos).length(), RAPIDS_MIST_NEAR);
                vec3  right = vec3(viewPos.z - pos.z, 0.0f, pos.x - viewPos.x);
                float len   = right.length();
                if (a < 0.01f || len < 1.0f) continue;
                right *= size * 1.25f / len;
                vec3  up(0.0f, -size * 0.75f, 0.0f);
                // the wall of the fall would cut it with a line: closer to the eye, in the same place on the screen
                float scale = face.pool ? 1.0f - min(size * 1.25f / (pos - viewPos).length(), 0.5f) : 1.0f;
                int16 seed  = int16(((i + k * 13) * 7919) & 0x7FFF);

                if (iCount + 6 > COUNT(mesh->dynIndices))
                    flush(mesh, iCount, vCount);

                for (int j = 0; j < 4; j++) {
                    float x = (j == 0 || j == 3) ? -1.0f : 1.0f;
                    float y = j < 2 ? 1.0f : -1.0f;
                    vec3  c = viewPos + (pos + right * x + up * y - viewPos) * scale - origin;

                    Vertex &v  = mesh->dynVertices[vCount + j];
                    v.coord    = short4(int16(c.x), int16(c.y), int16(c.z), 0);
                    v.normal   = short4(0, 0, 0, 32767);
                    v.texCoord = short4(int16(x * 32767.0f), int16(y * 32767.0f), seed, 0);
                    v.color    = ubyte4(255, 255, 255, 255);
                    v.light    = light;
                    v.light.w  = uint8(a * 255.0f);
                }
                addFace(mesh, 4, iCount, vCount);
            }
        }

        flush(mesh, iCount, vCount);
    }

    bool isVisible(const TR::Level &level, Frustum *frustum, const vec3 &viewPos, const Face &face, float range) const {
        return level.rooms[face.room].flags.visible
            && (face.center - viewPos).length2() < SQR(range)
            && (!frustum || frustum->isVisible(face.center, face.radius + RAPIDS_MIST_BOTTOM + RAPIDS_MIST_HEIGHT));
    }
};

#endif
