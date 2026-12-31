#ifndef H_ELECTRIC_FX
#define H_ELECTRIC_FX

#include "core.h"
#include "mesh.h"

// The arcs of electricity over Lara as it kills her in TR3 (UpdateElectricityPoints, LaraElectricDeath): two lines along
// each of her limbs, bent by points that fly apart ever faster from tick to tick (1/30 s). The mask of Puna has them too.

#define ELECTRIC_POINTS     32
#define ELECTRIC_RAMP       16      // ticks, the flash at the start gets weaker for that long

struct ElectricFX {
    struct Point {
        int pos[3], vel[3];
    } points[ELECTRIC_POINTS];

    int   ticks; // 0 - off
    float timer;

    ElectricFX() {
        reset();
    }

    void reset() {
        memset(points, 0, sizeof(points));
        ticks = 0;
        timer = 0.0f;
    }

    void start() {
        if (!ticks) {
            ticks = 1;
            for (int i = 0; i < 24; i++) // the first arcs show at once
                movePoints();
        }
    }

    bool isActive() const {
        return ticks > 0;
    }

    void movePoints() {
        for (int i = 0; i < ELECTRIC_POINTS; i++) {
            Point &p = points[i];

            bool out = true, away = false;
            for (int j = 0; j < 3; j++) {
                out &= abs(p.pos[j]) > 256;
                away |= p.pos[j] > 384 || p.pos[j] < -128;
            }
            if (out || away)
                memset(&p, 0, sizeof(p));

            for (int j = 0; j < 3; j++) {
                int &v = p.vel[j];
                int  a = j == 2 ? 1 : 2;
                if (v)
                    v += v > 0 ? a : -a;
                else
                    v = ((rand() & 3) + 1) * ((rand() & 1) ? 1 : -1);
                p.pos[j] += v;
            }
        }
    }

    // returns true if the light changes
    bool update() {
        if (!ticks) return false;

        timer += Core::deltaTime;
        if (timer < 1.0f / 30.0f) return false;
        timer = min(timer - 1.0f / 30.0f, 1.0f / 30.0f);

        ticks = min(ticks + 1, ELECTRIC_RAMP);
        movePoints();
        return true;
    }

    void getLight(vec3 &color, float &radius) const {
        if (ticks < 12) {
            color  = vec3(float(((rand() & 7) - ticks + 16) << 3), float((32 - ticks) << 3), 255.0f) * (1.0f / 255.0f);
            radius = float((rand() & 1) - 2 * ticks + 25) * 256.0f;
        } else {
            color  = vec3(0.0f, float((rand() & 63) + 64), float((rand() & 63) + 128)) * (1.0f / 255.0f);
            radius = float((rand() & 3) + 8) * 256.0f;
        }
    }

    static float getBright(const Point &p) {
        int d = max(abs(p.pos[0]), max(abs(p.pos[1]), abs(p.pos[2])));
        return float(clamp(d > 255 ? 511 - d : d, 0, 255));
    }

    static void addLine(MeshBuilder *mesh, const vec3 &a, const vec3 &b, float ca, float cb) { // relative to the view position
        if (max(ca, cb) < 2.0f || fabsf(a.x) > 30000.0f || fabsf(a.y) > 30000.0f || fabsf(a.z) > 30000.0f)
            return;

        vec3 n = (b - a).cross(a);
        if (n.length2() < 1.0f) return;
        n = n.normal() * (2.0f + a.length() * 0.001f); // it stays about as thin on the screen far away

        vec3    v[4] = { a - n, a + n, b + n, b - n };
        short3  q[4];
        for (int i = 0; i < 4; i++)
            q[i] = short3(int16(v[i].x), int16(v[i].y), int16(v[i].z));

        uint8   A = uint8(ca * 0.5f), B = uint8(cb * 0.5f); // the shader doubles it
        Color32 c[4] = { Color32(0, A, A, 255), Color32(0, A, A, 255), Color32(0, B, B, 255), Color32(0, B, B, 255) };
        mesh->addDynQuadFX(q, c);
    }

// an arc of four lines from a to b (relative to the view position), bent by the three points from the first one on
    void addArc(MeshBuilder *mesh, const vec3 &a, const vec3 &b, int first, bool copy, float bright = 1.0f) const {
        vec3  prev  = a;
        float cPrev = 0.0f;
        for (int j = 1; j <= 4; j++) {
            vec3  p = a.lerp(b, float(j) * 0.25f);
            float c = 0.0f;
            if (j < 4) {
                const Point &e = points[(first + j - 1) % ELECTRIC_POINTS];
                p += vec3(float(e.pos[0]), float(e.pos[1]), float(e.pos[2])) * (copy ? -0.125f : 0.125f);
                c  = min(255.0f, getBright(e) * bright * (copy ? 0.5f : 1.0f));
            }
            addLine(mesh, prev, p, cPrev, c);
            prev  = p;
            cPrev = c;
        }
    }

// joints - of the 15 meshes of Lara
    void render(MeshBuilder *mesh, const Basis *joints, const vec3 &viewPos) const {
        static const uint8 bones[14][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 0, 4 }, { 4, 5 }, { 5, 6 }, { 0, 7 }, { 7, 8 }, { 8, 9 }, { 9, 10 }, { 7, 11 }, { 11, 12 }, { 12, 13 }, { 7, 14 } };

        for (int copy = 0; copy < 2; copy++) {
            float side = copy ? -48.0f : 48.0f;

            for (int i = 0; i < COUNT(bones); i++) {
                bool tip  = bones[i][1] == 3 || bones[i][1] == 6 || bones[i][1] == 10 || bones[i][1] == 13; // the feet and the hands
                bool head = bones[i][1] == 14;

                Basis from = joints[bones[i][0]], to = joints[bones[i][1]];
                vec3  a = from * vec3(side, 0.0f, side) - viewPos;
                vec3  b = to * (tip ? vec3(0.0f) : vec3(side, head ? -64.0f : 0.0f, side)) - viewPos;

                addArc(mesh, a, b, (5 * i) & 15, copy != 0);
            }
        }
    }
};

#endif
