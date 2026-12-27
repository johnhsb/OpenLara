#ifndef H_SAVEGAME
#define H_SAVEGAME

#include "utils.h"

#define MAX_FLIPMAP_COUNT     32
#define MAX_TRACKS_COUNT      256

#define SAVE_FILENAME       "savegame.dat"
#define SAVE_USER_SLOTS     16   // the slots the player saves to, each in a file of its own (savegame_01.dat...)
#define SAVE_MAGIC          FOURCC("OLS2")

enum SaveResult {
    SAVE_RESULT_SUCCESS,
    SAVE_RESULT_ERROR,
    SAVE_RESULT_WAIT,
};

struct SaveItem {
    uint16 type;
    uint16 count;
};

struct SaveStats {
    uint32 level:31;
    uint32 checkpoint:1;
    uint32 time;
    uint32 distance;
    uint32 secrets;
    uint32 pickups;
    uint32 mediUsed;
    uint32 ammoUsed;
    uint32 kills;
};

struct SaveEntity {
// base
    int32  x, y, z;
    uint16 rotation;
    uint16 type;
    uint16 flags;
    int16  timer;
// animation
    uint16 animIndex;
    uint16 animFrame;
// common
    uint16 room;
    uint16 extraSize;
    union Extra {
        struct {
            float  velX, velY, velZ;
            float  angleX;
            float  health;
            float  oxygen;
            float  stamina;
            float  poison;
            float  freeze;
            uint16 stand;   // her stand + 1 (in the water, wading or on the surface), 0 in a save made before it was kept
            uint16 itemWeapon;
            uint16 itemHands;
            uint16 itemBack;
            uint16 itemHolster;
            union {
                struct { uint16 wet:1, burn:1, kayak:10; }; // the entity of the kayak she rides + 1
                uint16 value;
            } spec;
        } lara;
        struct {
            float  health;
            uint16 targetBox;
            union {
                struct { uint16 mood:3; };
                uint16 value;
            } spec;
        } enemy;
        struct { // the mine cart and the propeller of TR3 with Lara on
            int32  value[10];
        } ride;
        struct { // an enemy with more to keep, the head is the one of an enemy
            float  health;
            uint16 targetBox;
            uint16 spec;
            uint16 held;    // the pickup it carries, its entity + 1
            uint16 ai;
        } monkey;
    } extra;
};

struct SaveState {
    struct ByteFlags {
        uint8 once:1, active:5, :2;
    };

    ByteFlags flipmaps[MAX_FLIPMAP_COUNT];
    ByteFlags tracks[MAX_TRACKS_COUNT];

    union {
        struct { uint32 track:8, flipped:1, alliesHostile:1; }; // the monks of Tibet turned on Lara
        uint32 value;
    } flags;
};

struct SaveSlot {
    uint32 size;
    uint8  *data;
    int    user; // 0: savegame.dat (the current position and the level starts), 1..SAVE_USER_SLOTS: a slot of the player

    SaveSlot() : size(0), data(NULL), user(0) {}

    TR::LevelID getLevelID() const {
        return TR::LevelID(((SaveStats*)data)->level);
    }

    bool isCheckpoint() const {
        return ((SaveStats*)data)->checkpoint;
    }

    static int cmp(const SaveSlot &a, const SaveSlot &b) {
        if (a.user != b.user) return a.user < b.user ? -1 : +1;
        uint32 ia = *(uint32*)a.data; // level + checkpoint flag
        uint32 ib = *(uint32*)b.data;
        if (ia < ib) return -1;
        if (ia > ib) return +1;
        return 0;
    }
};

Array<SaveSlot> saveSlots;
SaveResult      saveResult;
int             loadSlot;
SaveStats       saveStats;
int             saveUserLast = 1; // the slot of the player saved to or loaded last, the save list starts on it

void freeSaveSlots() {
    for (int i = 0; i < saveSlots.length; i++)
        delete[] saveSlots[i].data;
    saveSlots.clear();
}

// the slots of savegame.dat only (the slots of the player come from their own files)
void freeBaseSaveSlots() {
    for (int i = 0; i < saveSlots.length; i++)
        if (!saveSlots[i].user) {
            delete[] saveSlots[i].data;
            saveSlots.remove(i);
            i--;
        }
}

void getUserSlotName(char *name, int user) {
    sprintf(name, "savegame_%02d.dat", user);
}

int getUserSlot(int user) {
    for (int i = 0; i < saveSlots.length; i++)
        if (saveSlots[i].user == user)
            return i;
    return -1;
}

void removeUserSlot(int user) {
    int i = getUserSlot(user);
    if (i > -1) {
        delete[] saveSlots[i].data;
        saveSlots.remove(i);
    }
}

// a file of a slot of the player is savegame.dat with that one slot in it
void readUserSlot(Stream *stream, int user) {
    uint32 magic;
    if (stream->size < 8 || stream->read(magic) != SAVE_MAGIC)
        return;
    SaveSlot slot;
    stream->read(slot.size);
    if (slot.size < sizeof(SaveStats) || stream->pos + int(slot.size) > stream->size)
        return;
    stream->read(slot.data, slot.size);
    slot.user = user;
    removeUserSlot(user);
    saveSlots.push(slot);
    saveSlots.sort();
}

uint8* writeUserSlot(const SaveSlot &slot, int &size) {
    size = 4 + 4 + slot.size;
    uint8 *data = new uint8[size];
    uint32 magic = SAVE_MAGIC;
    memcpy(data + 0, &magic, 4);
    memcpy(data + 4, &slot.size, 4);
    memcpy(data + 8, slot.data, slot.size);
    return data;
}

void readSaveSlots(Stream *stream) {
    uint32 magic;
    if (stream->size < 4 || stream->read(magic) != SAVE_MAGIC)
        return;

    freeBaseSaveSlots();

    SaveSlot slot;
    while (stream->pos < stream->size) {
        stream->read(slot.size);
        stream->read(slot.data, slot.size);
        saveSlots.push(slot);
    }
}

uint8* writeSaveSlots(int &size) {
    size = 4;
    for (int i = 0; i < saveSlots.length; i++)
        if (!saveSlots[i].user)
            size += 4 + saveSlots[i].size;

    uint8 *data = new uint8[size];
    uint8 *ptr  = data;

    uint32 *magic = (uint32*)ptr;
    ptr += sizeof(*magic);
    *magic = SAVE_MAGIC;

    for (int i = 0; i < saveSlots.length; i++) {
        SaveSlot &s = saveSlots[i];
        if (s.user) continue;
        memcpy(ptr + 0, &s.size,  4);
        memcpy(ptr + 4, s.data,   s.size);
        ptr += 4 + s.size;
    }

    return data;
}

void removeSaveSlot(TR::LevelID levelID, bool checkpoint) {
    TR::Version version = TR::getGameVersionByLevel(levelID);

    for (int i = 0; i < saveSlots.length; i++) {
        SaveSlot &slot = saveSlots[i];
        if (slot.user)
            continue; // the slots of the player stay till the player saves over them

        TR::LevelID id = slot.getLevelID();

        if (TR::getGameVersionByLevel(id) != version)
            continue;

        if (slot.isCheckpoint() || (!checkpoint && levelID == id)) {
            delete[] slot.data;
            saveSlots.remove(i);
            i--;
            continue;
        }
    }
}

int getSaveSlot(TR::LevelID levelID, bool checkpoint) {
    TR::Version version = TR::getGameVersionByLevel(levelID);

    for (int i = 0; i < saveSlots.length; i++) {
        SaveSlot &slot = saveSlots[i];
        if (slot.user)
            continue; // the slots of the player stay till the player saves over them

        TR::LevelID id = slot.getLevelID();

        if (TR::getGameVersionByLevel(id) != version)
            continue;

        if ((checkpoint && slot.isCheckpoint()) || (!checkpoint && levelID == id))
            return i;
    }

    return -1;
}

// TR3: the secrets kept with the finished levels open the bonus level (STPAUL), one of them may be missed as in the original
bool isBonusLevelOpen() {
    int found = 0, total = 0;

    for (int id = TR::LVL_TR3_JUNGLE; id <= TR::LVL_TR3_CHAMBER; id++) {
        total += TR::LEVEL_INFO[id].secrets;

        int index = getSaveSlot(TR::LevelID(id), false);
        if (index == -1)
            continue;

        uint32 secrets = ((SaveStats*)saveSlots[index].data)->secrets;
        for (; secrets; secrets &= secrets - 1)
            found++;
    }

    return found >= total - 1;
}

#endif
