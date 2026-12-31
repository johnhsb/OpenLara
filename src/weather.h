#ifndef H_WEATHER
#define H_WEATHER

#include "core.h"
#include "format.h"
#include "mesh.h"

// The rain and the snow of the TR3 levels, as in the original (DoRain, DoSnow; FX_Weather of TRX): they fall only
// out in the open, in the rooms of the wind flag, and stop at the floor, under a ceiling and in water. The rain of
// the jungle, Madubu Gorge, Thames Wharf and Lud's Gate, the snow of Antarctica and the Meteorite Cavern.
// The drops are streaks in the world turned to the camera (thicker near it), the flakes small squares; the original
// draws them as lines and dots of the screen. They move a tick at a time, drawn in between.
// The rain falls in the view of the camera and goes along with it (follow): the camera circles Lara as she turns, the
// drops left where they are would cross the screen aslant, the more the farther they are.

// The rain falls twice as fast as in the original: there are a few drops only, drawn in between the ticks, so the eye
// follows each of them, and at the speed of the original they look like snow
#define WEATHER_RAIN_TICK   (1.0f / 60.0f)
#define WEATHER_SNOW_TICK   (1.0f / 30.0f)  // a tick of the game
#define WEATHER_RAIN_MAX    60      // a drizzle, that many all around
#define WEATHER_RAIN_VIEW   30      // of them in the view of a camera looking level
#define WEATHER_SNOW_MAX    40      // about as thin as the rain
#define WEATHER_SPLASH_MAX  128
#define WEATHER_RAIN_SPAWN  4       // new drops a tick at most (16 of 256 in the original, a few are enough to see it rain)
#define WEATHER_SNOW_SPAWN  2
#define WEATHER_RAIN_RADIUS 4096.0f // how far from the camera it rains
#define WEATHER_RAIN_NEAR   512.0f
#define WEATHER_SNOW_RADIUS 4096.0f // the circle around Lara it snows in, evenly whichever way the camera looks
#define WEATHER_RAIN_BRIGHT 50.0f   // of the drops added to the scene, more reads as white lines
#define WEATHER_HEIGHT      2048.0f // spawn up to that above a block over Lara

struct Weather {
    enum Type { NONE, RAIN, SNOW };
    enum Status { BLOCKED, INDOORS, OUTSIDE };

    struct Particle {
        vec3  pos, prev, vel;
        float life;     // ticks, 0 - a free slot
        int16 room;
        bool  stopped;  // a flake on the floor, it melts
    };

    struct Splash {
        vec3  pos;
        float age;      // ticks, < 0 - a free slot
    };

    TR::Level *level;
    Type      type;

    Particle  particles[WEATHER_RAIN_MAX > WEATHER_SNOW_MAX ? WEATHER_RAIN_MAX : WEATHER_SNOW_MAX];
    Splash    splashes[WEATHER_SPLASH_MAX];
    int       nextSplash;

    // the camera the rain goes along with
    struct View {
        vec3  eye, dir;     // dir - where it looks, normalized
        vec2  tan;          // of the half of its field of view, across and up
        bool  all;          // it rains all around and stays where it is: more than one view (co-op, VR)
    };

    vec3      center;   // of the circle it falls in
    float     yaw;      // the middle of the view and the half of it, the rain falls in between
    float     yawRange;
    bool      hasView;  // center and yaw are those of the last frame
    vec2      wind, windTarget;
    float     timer;    // the part of the tick passed

// the rooms over each block of the level (the outside table of the original), the alternate rooms left out
    int       gridX, gridZ, gridW, gridH;
    int       *cells;   // the first room of each cell in cellRooms, gridW * gridH + 1 of them
    int16     *cellRooms;

    Texture   *flakeTex; // a round soft dot, the original has no sprite of a flake

    Weather() : level(NULL), type(NONE), cells(NULL), cellRooms(NULL), flakeTex(NULL) {
        clear();
    }

    ~Weather() {
        freeGrid();
        delete flakeTex;
    }

    void initFlakeTex() {
        if (flakeTex) return;
        const int size = 32;
        uint8 *data = new uint8[size * size * 4];
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                float dx = (x + 0.5f) / (size * 0.5f) - 1.0f;
                float dy = (y + 0.5f) / (size * 0.5f) - 1.0f;
                float a = clamp(1.0f - sqrtf(dx * dx + dy * dy), 0.0f, 1.0f);
                a = a * a * (3.0f - 2.0f * a); // smooth to the edge
                uint8 v = uint8(a * 255.0f);
                uint8 *c = data + (y * size + x) * 4;
                c[0] = c[1] = c[2] = v; // added, the color is the brightness
                c[3] = 255;             // opaque, the sprites are alpha tested (half transparent would be cut out)
            }
        flakeTex = new Texture(size, size, 1, FMT_RGBA, OPT_MIPMAPS, data);
        delete[] data;
    }

    static Type getType(TR::LevelID id) {
        switch (id) {
            case TR::LVL_TR3_JUNGLE   :
            case TR::LVL_TR3_QUADCHAS :
            case TR::LVL_TR3_RAPIDS   :
            case TR::LVL_TR3_ROOFS    :
            case TR::LVL_TR3_OFFICE   : return RAIN;
            case TR::LVL_TR3_ANTARC   :
            case TR::LVL_TR3_CHAMBER  : return SNOW;
            default                   : return NONE;
        }
    }

    void clear() {
        memset(particles, 0, sizeof(particles));
        for (int i = 0; i < WEATHER_SPLASH_MAX; i++)
            splashes[i].age = -1.0f;
        nextSplash = 0;
        wind = windTarget = vec2(0.0f);
        center = vec3(0.0f);
        yaw = 0.0f;
        yawRange = PI;
        hasView = false;
        timer = 0.0f;
    }

    void freeGrid() {
        delete[] cells;
        delete[] cellRooms;
        cells     = NULL;
        cellRooms = NULL;
    }

    void init(TR::Level *level) {
        this->level = level;
        freeGrid();
        clear();

        type = getType(level->id);
        if (type == NONE)
            return;

        initFlakeTex();

        bool *alternate = new bool[level->roomsCount];
        memset(alternate, 0, sizeof(bool) * level->roomsCount);
        for (int i = 0; i < level->roomsCount; i++)
            if (level->rooms[i].alternateRoom > -1 && level->rooms[i].alternateRoom < level->roomsCount)
                alternate[level->rooms[i].alternateRoom] = true;

        int x0 = 0x7FFFFFFF, z0 = 0x7FFFFFFF, x1 = -0x7FFFFFFF, z1 = -0x7FFFFFFF;
        for (int i = 0; i < level->roomsCount; i++) {
            const TR::Room &r = level->rooms[i];
            x0 = min(x0, r.info.x / 1024);
            z0 = min(z0, r.info.z / 1024);
            x1 = max(x1, r.info.x / 1024 + r.xSectors);
            z1 = max(z1, r.info.z / 1024 + r.zSectors);
        }
        if (x1 <= x0 || z1 <= z0) {
            delete[] alternate;
            type = NONE;
            return;
        }
        gridX = x0;
        gridZ = z0;
        gridW = x1 - x0;
        gridH = z1 - z0;

        cells = new int[gridW * gridH + 1];
        memset(cells, 0, sizeof(int) * (gridW * gridH + 1));

    // count, then place the rooms of each cell (the blocks inside the walls of a room)
        for (int pass = 0; pass < 2; pass++) {
            int *fill = NULL;
            if (pass == 1) {
                for (int i = 0; i < gridW * gridH; i++)
                    cells[i + 1] += cells[i];
                cellRooms = new int16[max(1, cells[gridW * gridH])];
                fill = new int[gridW * gridH];
                memcpy(fill, cells, sizeof(int) * gridW * gridH);
            }

            for (int i = 0; i < level->roomsCount; i++) {
                if (alternate[i]) continue;
                const TR::Room &r = level->rooms[i];
                for (int sx = 1; sx < r.xSectors - 1; sx++)
                    for (int sz = 1; sz < r.zSectors - 1; sz++) {
                        int cell = (r.info.z / 1024 + sz - gridZ) * gridW + (r.info.x / 1024 + sx - gridX);
                        if (pass == 0)
                            cells[cell + 1]++;
                        else
                            cellRooms[fill[cell]++] = int16(i);
                    }
            }

            delete[] fill;
        }

        delete[] alternate;
    }

    bool isActive() const {
        return type != NONE && cells && Core::settings.effects.weather;
    }

// out in the open: in a room of the wind flag (or in water) between its floor and ceiling (IsRoomOutside)
    Status getStatus(const vec3 &pos, int16 &room) const {
        room = TR::NO_ROOM;

        int cx = int(floorf(pos.x / 1024.0f)) - gridX;
        int cz = int(floorf(pos.z / 1024.0f)) - gridZ;
        if (cx < 0 || cz < 0 || cx >= gridW || cz >= gridH)
            return BLOCKED;

        int cell = cz * gridW + cx;
        for (int i = cells[cell]; i < cells[cell + 1]; i++) {
            int16 r = cellRooms[i];
            const TR::Room &R = level->rooms[r];
            if (pos.y <= R.info.yTop || pos.y >= R.info.yBottom)
                continue;

            int16 rn = r;
            TR::Room::Sector *sector = level->getSector(rn, pos);
            if (pos.y > level->getFloor(sector, pos) || pos.y < level->getCeiling(sector, pos))
                return BLOCKED;

            if (!R.flags.wind && !R.flags.water)
                return INDOORS;

            room = rn;
            return OUTSIDE;
        }
        return BLOCKED;
    }

    void addSplash(const vec3 &pos) {
        Splash &s = splashes[nextSplash];
        nextSplash = (nextSplash + 1) % WEATHER_SPLASH_MAX;
        s.pos = pos;
        s.age = 0.0f;
    }

    float getTick() const {
        return type == RAIN ? WEATHER_RAIN_TICK : WEATHER_SNOW_TICK;
    }

    float getRadius() const {
        return type == RAIN ? WEATHER_RAIN_RADIUS : WEATHER_SNOW_RADIUS;
    }

    // how far it is from the middle of the circle across
    float getDistance(const vec3 &pos) const {
        return sqrtf(SQR(pos.x - center.x) + SQR(pos.z - center.z));
    }

    vec3 getSpawnPos() const { // even in the circle, in the part of it in view for the rain
        float dist, angle;
        if (type == RAIN) {
            float k = SQR(WEATHER_RAIN_NEAR / WEATHER_RAIN_RADIUS);
            dist  = WEATHER_RAIN_RADIUS * sqrtf(k + (1.0f - k) * randf());
            angle = yaw + (randf() * 2.0f - 1.0f) * yawRange;
        } else {
            dist  = WEATHER_SNOW_RADIUS * sqrtf(randf());
            angle = randf() * PI * 2.0f;
        }
        return center + vec3(sinf(angle) * dist, -randf() * WEATHER_HEIGHT, cosf(angle) * dist);
    }

    void spawn(Particle &p) {
        vec3 pos = getSpawnPos();
        int16 room;
        if (getStatus(pos, room) != OUTSIDE || level->rooms[room].flags.water)
            return;

        p.pos  = p.prev = pos;
        p.room = room;
        p.stopped = false;
        p.vel.x = float((rand() & 7) - 4);
        p.vel.z = float((rand() & 7) - 4);
        if (type == RAIN) {
            p.vel.y = float((rand() & 7) + 16);         // * 8 a tick
            p.life  = 88.0f - p.vel.y * 2.0f;
        } else {
            p.vel.y = float((rand() % 24 + 8) * 2);     // a tick
            p.life  = 100.0f + float(rand() % 24);
        }
    }

    // a tick of the fall of a drop: nearly straight down, it drifts a little only (the original drifts up to 16 a tick
    // with the wind, the slanted streaks then look as if they went up aslant while the camera turns)
    vec3 getRainStep(const Particle &p) const {
        return vec3(p.vel.x * 0.5f + wind.x * 1.5f, p.vel.y * 8.0f, p.vel.z * 0.5f + wind.y * 1.5f); // 8 a tick as in the original
    }

    void tickRain(Particle &p, const vec3 &cam, WaterCache *waterCache) {
        int16 room;
        if (getStatus(p.pos, room) != OUTSIDE) { // the camera took it into a wall or under a roof
            p.life = 0.0f;
            return;
        }
        p.room = room;

        p.prev = p.pos;
        p.pos += getRainStep(p);

        int r = rand();
        if ((r & 3) != 3) p.vel.x = clamp(p.vel.x + float((r & 3) - 1), -4.0f, 4.0f);
        r = (r >> 2) & 3;
        if (r != 3) p.vel.z = clamp(p.vel.z + float(r - 1), -4.0f, 4.0f);

        p.life -= 2.0f;

        Status st = getStatus(p.pos, room);
        bool nearCamera = fabsf(p.pos.x - cam.x) < 6144.0f && fabsf(p.pos.z - cam.z) < 6144.0f;

        if (st == OUTSIDE && level->rooms[room].flags.water) { // into the water, a splash on its surface
            if (nearCamera) {
                float waterLevel, depth;
                level->getWaterInfo(room, p.pos, waterLevel, depth);
                if (waterLevel != 0.0f || depth > 0.0f) {
                    vec3 hitPos(p.pos.x, waterLevel, p.pos.z);
                    addSplash(hitPos);
                    if (waterCache)
                        waterCache->addDrop(hitPos, 64.0f, 0.012f);
                }
            }
            p.life = 0.0f;
            return;
        }

        if (st == BLOCKED) { // on the floor, a splash there
            if (nearCamera) {
                int16 rn = p.room;
                TR::Room::Sector *sector = level->getSector(rn, p.prev);
                float floor = level->getFloor(sector, p.prev);
                if (p.prev.y <= floor && p.pos.y >= floor)
                    addSplash(vec3(p.prev.x, floor, p.prev.z));
            }
            p.life = 0.0f;
            return;
        }

        if (st != OUTSIDE || getDistance(p.pos) > WEATHER_RAIN_RADIUS + 1024.0f) {
            p.life = 0.0f;
            return;
        }

        p.room = room;
    }

    void tickSnow(Particle &p, const vec3 &cam) {
        p.prev = p.pos;

        if (!p.stopped) {
            vec3 old = p.pos;
            p.pos += vec3(p.vel.x, p.vel.y, p.vel.z);

            int16 room;
            Status st = getStatus(p.pos, room);
            if (st == INDOORS) {
                p.life = 0.0f;
                return;
            }
            if (st == BLOCKED || level->rooms[room].flags.water) { // it lies on the floor a moment
                p.stopped = true;
                p.pos = p.prev = old;
                p.life = min(p.life, 16.0f);
            } else
                p.room = room;
        }

        if (getDistance(p.pos) > WEATHER_SNOW_RADIUS + 1024.0f)
            p.life = min(p.life, 16.0f);

        // it drifts with the wind
        float wx = wind.x * 2.0f, wz = wind.y * 2.0f;
        p.vel.x += p.vel.x < wx ? 1.0f : (p.vel.x > wx ? -1.0f : 0.0f);
        p.vel.z += p.vel.z < wz ? 1.0f : (p.vel.z > wz ? -1.0f : 0.0f);

        p.life -= 2.0f;
    }

    void tick(const vec3 &cam, WaterCache *waterCache) {
    // the wind changes slowly
        if ((rand() & 63) == 0)
            windTarget = vec2(float(rand() % 7 - 3), float(rand() % 7 - 3));
        wind.x += clamp(windTarget.x - wind.x, -0.05f, 0.05f);
        wind.y += clamp(windTarget.y - wind.y, -0.05f, 0.05f);

        int maxCount = type == RAIN ? getRainCount() : WEATHER_SNOW_MAX;
        int spawnMax = type == RAIN ? WEATHER_RAIN_SPAWN : WEATHER_SNOW_SPAWN;
        int spawned  = 0;

        for (int i = 0; i < COUNT(particles); i++) {
            Particle &p = particles[i];
            if (p.life <= 0.0f) {
                if (i >= maxCount || spawned >= spawnMax)
                    continue;
                spawned++;
                spawn(p);
                continue; // it moves from the next tick
            }

            if (type == RAIN)
                tickRain(p, cam, waterCache);
            else
                tickSnow(p, cam);
        }

        for (int i = 0; i < WEATHER_SPLASH_MAX; i++)
            if (splashes[i].age >= 0.0f) {
                splashes[i].age += 1.0f;
                if (splashes[i].age > 6.0f)
                    splashes[i].age = -1.0f;
            }
    }

    // as dense in a wide view (looking up or down) as in a level one
    int getRainCount() const {
        return min(WEATHER_RAIN_MAX, int(WEATHER_RAIN_VIEW * yawRange / (50.0f * DEG2RAD) + 0.5f));
    }

    // takes the rain along with the camera, so it falls straight down on the screen. The height is left out, the camera
    // goes past the drops up and down
    void follow(const View &view) {
        float across = sqrtf(SQR(view.dir.x) + SQR(view.dir.z));
        bool  steep  = across < 0.2f; // nearly straight up or down, there is no telling where to
        float angle  = steep ? yaw : atan2f(view.dir.x, view.dir.z);

        if (view.all) {
            yawRange = PI;
        } else {
        // the upper (lower) corners of the view reach farther to the sides as it looks up (down)
            float depth = across - view.tan.y * fabsf(view.dir.y);
            yawRange = (steep || depth < 0.1f) ? PI : (atan2f(view.tan.x, depth) + 5.0f * DEG2RAD);

            if (hasView) {
                float s = sinf(angle - yaw), c = cosf(angle - yaw);
                for (int i = 0; i < WEATHER_RAIN_MAX; i++) {
                    Particle &p = particles[i];
                    if (p.life <= 0.0f) continue;
                    vec3 d = p.pos - center;
                    vec3 v = p.prev - center;
                    p.pos.x  = view.eye.x + d.x * c + d.z * s;
                    p.pos.z  = view.eye.z + d.z * c - d.x * s;
                    p.prev.x = view.eye.x + v.x * c + v.z * s;
                    p.prev.z = view.eye.z + v.z * c - v.x * s;
                }
            }
        }

        yaw     = angle;
        center  = view.eye - vec3(0.0f, 1024.0f, 0.0f);
        hasView = true;
    }

// base - where the snow falls around (a block over Lara, the camera where it's fixed), view - the camera
    void update(const vec3 &base, const View &view, WaterCache *waterCache = NULL) {
        if (!isActive()) {
            if (timer != 0.0f || particles[0].life > 0.0f)
                clear();
            return;
        }

        if (type == RAIN)
            follow(view);
        else
            center = base;

        float step = getTick();
        timer += Core::deltaTime;
        int ticks = 0;
        while (timer >= step && ticks < 4) {
            timer -= step;
            tick(view.eye, waterCache);
            ticks++;
        }
        if (timer >= step)
            timer = 0.0f;
    }

    static inline short3 toShort(const vec3 &v) {
        return short3(int16(clamp(v.x, -32767.0f, 32767.0f)), int16(clamp(v.y, -32767.0f, 32767.0f)), int16(clamp(v.z, -32767.0f, 32767.0f)));
    }

    // it fades out towards the edge of the circle
    float getFade(const vec3 &pos) const {
        float range = getRadius();
        return clamp((range - getDistance(pos)) / (range * 0.3f), 0.0f, 1.0f);
    }

// added to the scene (the additive pass), relative to the view position as the other sprites
// the streaks of the rain, flat (a texture soft at the sides goes too dim in the mipmaps of a streak a few pixels wide)
    void renderStreaks(MeshBuilder *mesh, const vec3 &viewPos) {
        if (!isActive() || type != RAIN)
            return;

        float t = clamp(timer / getTick(), 0.0f, 1.0f);
        float pixel = 1.0f / (Core::mProj.e11 * max(1, int(Core::viewportDef.w))); // half a pixel at the distance of 1, thinner the streak breaks up

        {
            for (int i = 0; i < WEATHER_RAIN_MAX; i++) {
                const Particle &p = particles[i];
                if (p.life <= 0.0f) continue;

                vec3 head = p.prev.lerp(p.pos, t);
                vec3 tail = head - getRainStep(p); // the streak of a tick of its fall

                vec3 b = head - viewPos;
                vec3 a = tail - viewPos;

                float fade = getFade(head);
                if (fade <= 0.0f) continue;

                vec3  mid  = (a + b) * 0.5f;
                float dist = mid.length();
                if (dist < 300.0f) continue; // right before the camera it would be a bar

                vec3 side = (b - a).cross(mid);
                float len = side.length();
                if (len < 1e-3f) continue;
                side = side * (max(0.7f, dist * max(0.0006f, pixel)) / len);

                uint8 c0 = uint8(clamp(fade * WEATHER_RAIN_BRIGHT, 0.0f, 255.0f));
                Color32 top(0, 0, 0, 255); // the tail fades out, the drop at the bottom is a dim grey blue (added to the scene)
                Color32 bottom(uint8(c0 * 0.6f), uint8(c0 * 0.75f), uint8(c0 * 0.9f), 255);

                short3  v[4] = { toShort(a - side), toShort(a + side), toShort(b + side), toShort(b - side) };
                Color32 c[4] = { top, top, bottom, bottom };
                mesh->addDynQuadFX(v, c);
            }
        }
    }

// the flakes of the snow and the droplets of the splashes of the rain, round soft dots (flakeTex)
    void renderFlakes(MeshBuilder *mesh, const vec3 &viewPos) {
        if (!isActive())
            return;

        float t = clamp(timer / getTick(), 0.0f, 1.0f);

        if (type == RAIN) {
            for (int i = 0; i < WEATHER_SPLASH_MAX; i++) {
                const Splash &s = splashes[i];
                if (s.age < 0.0f) continue;
                float age = s.age + t;
                vec3 p = s.pos - viewPos;
                uint8 c0 = uint8(clamp((1.0f - age / 7.0f) * WEATHER_RAIN_BRIGHT, 0.0f, 255.0f));
                Color32 color(uint8(c0 * 0.6f), uint8(c0 * 0.75f), uint8(c0 * 0.9f), 255);
                for (int j = 0; j < 3; j++) { // a few droplets thrown up around
                    float angle = float(j) * (PI * 2.0f / 3.0f) + float(i) * 1.7f;
                    float r = age * 6.0f;
                    vec3 q = p + vec3(sinf(angle) * r, -age * (7.0f - age) * 3.0f, cosf(angle) * r);
                    mesh->addDynSpriteTex(toShort(q), 5, color);
                }
            }
        } else {
            for (int i = 0; i < WEATHER_SNOW_MAX; i++) {
                const Particle &p = particles[i];
                if (p.life <= 0.0f) continue;

                vec3 v = p.prev.lerp(p.pos, t) - viewPos;
                if (v.length2() < SQR(128.0f)) continue;

                float fade = getFade(v + viewPos);
                float born = 100.0f + 24.0f;
                float k = min(1.0f, min(p.life / 16.0f, 1.0f));
                if (!p.stopped && p.life > 100.0f) // it shows up
                    k = min(k, (born - p.life) / 14.0f + 0.3f);
                uint8 c0 = uint8(clamp(k * fade * 180.0f, 0.0f, 255.0f));
                if (!c0) continue;
                mesh->addDynSpriteTex(toShort(v), 9, Color32(c0, c0, c0, 255));
            }
        }
    }
};

#endif
