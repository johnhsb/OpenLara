#ifndef H_GAME
#define H_GAME

#include "core.h"

#ifdef _GAPI_GL
    #define STB_IMAGE_WRITE_STATIC
    #define STB_IMAGE_WRITE_IMPLEMENTATION
    #include "libs/stb_image_write/stb_image_write.h"

    // the JPEG tiles of a texture pack (a tenth of the size of the PNG ones)
    #define STB_IMAGE_STATIC
    #define STBI_ONLY_JPEG
    #define STBI_NO_STDIO
    #define STB_IMAGE_IMPLEMENTATION
    #include "libs/stb_image/stb_image.h"
#endif
#include "format.h"
#include "cache.h"
#include "inventory.h"
#include "level.h"
#include "ui.h"
#include "savegame.h"

#define MAX_CHEAT_SEQUENCE 8

namespace Game {
    Level      *level;
    Stream     *nextLevel;
    ControlKey cheatSeq[MAX_PLAYERS][MAX_CHEAT_SEQUENCE];

    void cheatControl(int32 playerIndex) {
        ControlKey key = Input::lastState[playerIndex];

        if (key == cMAX || !level || level->level.isTitle() || level->level.isCutsceneLevel()) return;
        const ControlKey CHEAT_ALL_WEAPONS_1[] = { cLook, cWeapon, cDash, cDuck, cDuck, cDash, cRoll, cLook };
        const ControlKey CHEAT_ALL_WEAPONS_2[] = { cWeapon, cLook, cWeapon, cLook, cWeapon, cLook, cWeapon, cLook };
        
        const ControlKey CHEAT_SKIP_LEVEL_1[]  = { cDuck, cDash, cLook, cRoll, cWeapon, cLook, cDash, cDuck };
        const ControlKey CHEAT_SKIP_LEVEL_2[]  = { cJump, cLook, cJump, cLook, cJump, cLook, cJump, cLook };

        const ControlKey CHEAT_DOZY_MODE[]     = { cWalk, cLook, cWalk, cLook, cWalk, cLook, cWalk, cLook };

        for (int i = 0; i < MAX_CHEAT_SEQUENCE - 1; i++)
            cheatSeq[playerIndex][i] = cheatSeq[playerIndex][i + 1];
        cheatSeq[playerIndex][MAX_CHEAT_SEQUENCE - 1] = key;

        #define CHECK_CHEAT(seq) (!memcmp(&cheatSeq[playerIndex][MAX_CHEAT_SEQUENCE - COUNT(seq)], seq, sizeof(seq)))

    // add all weapons
        if (CHECK_CHEAT(CHEAT_ALL_WEAPONS_1) || CHECK_CHEAT(CHEAT_ALL_WEAPONS_2))
        {
            inventory->addWeapons();
            level->playSound(TR::SND_SCREAM);
        }

    // skip level
        if (CHECK_CHEAT(CHEAT_SKIP_LEVEL_1) || CHECK_CHEAT(CHEAT_SKIP_LEVEL_2))
        {
            level->loadNextLevel();
        }

    // dozy mode
        if (CHECK_CHEAT(CHEAT_DOZY_MODE))
        {
            Lara *lara = (Lara*)level->getLara(playerIndex);
            if (lara) {
                lara->setDozy(true);
            }
        }
    }

    void startLevel(Stream *lvl) {
        TR::LevelID id = TR::LVL_MAX;
        if (level)
            id = level->level.id;

        Input::stopJoyVibration();

        bool playVideo = true;
        if (loadSlot != -1)
            playVideo = !saveSlots[loadSlot].isCheckpoint();

        delete level;
        loadTimeLast = Core::getTime();
        level = new Level(*lvl);
        loadTime("level");

        bool playLogo = level->level.isTitle() && id == TR::LVL_MAX;
        playVideo = playVideo && (id != level->level.id);

        if (level->level.isTitle() && id != TR::LVL_MAX && !TR::isGameEnded)
            playVideo = false;

        if (laraStartPos.load) // --load goes straight to the save, without the logo and the intro video
            playLogo = playVideo = false;

        level->init(playLogo, playVideo);
        loadTime("init");

        UI::game = level;
        #if !defined(INV_GAMEPAD_ONLY)
            UI::helpTipTime = 5.0f;
        #endif
        delete lvl;
    }
}

void loadLevelAsync(Stream *stream, void *userData) {
    if (!stream) {
        if (Game::level) Game::level->isEnded = false;
        return;
    }
    Game::nextLevel = stream;
}

void loadSettings(Stream *stream, void *userData) {
    if (stream) {
        uint8 version;
        stream->read(version);
        if ((version == SETTINGS_VERSION || version == 10 || version == 9 || version == 8) && stream->size == sizeof(Core::Settings))
            stream->raw((char*)&Core::settings + 1, stream->size - 1); // read settings data right after version number
        else if (version == 7 && stream->size == OFFSETOF(Core::Settings, effects))
            stream->raw((char*)&Core::settings + 1, stream->size - 1); // the settings before the effects, these keep their defaults

        if (version == 10) // the weather came after, in a byte kept free
            Core::settings.effects.setWeather(true);
        else if (version != SETTINGS_VERSION) // the old effects had their place there, the relief and the haze take their defaults
            Core::settings.effects.setDefaults();
        if (!Core::settings.effects.grimeSet)
            Core::settings.effects.setGrimeDefault();
        delete stream;
    }

    if (Core::settings.detail.stereo == Core::Settings::STEREO_VR) {
        osToggleVR(true);
    }

    Core::settings.version = SETTINGS_VERSION;
    Core::setVSync(Core::settings.detail.vsync != 0);

    if (Core::settings.detail.scale > Core::Settings::SCALE_100)
        Core::settings.detail.scale = Core::Settings::SCALE_100;

    if (Core::settings.effects.fogColor >= Core::Settings::FOG_COLOR_MAX)
        Core::settings.effects.fogColor = Core::Settings::FOG_COLOR_GRAY;

    // the qualities read (saved on other hardware maybe) go down to what this one can do
    Core::settings.detail.setFilter  ((Core::Settings::Quality)Core::settings.detail.filter);
    Core::settings.detail.setLighting((Core::Settings::Quality)Core::settings.detail.lighting);
    Core::settings.detail.setShadows ((Core::Settings::Quality)Core::settings.detail.shadows);
    Core::settings.detail.setWater   ((Core::Settings::Quality)Core::settings.detail.water);
    Core::settings.effects.setWeather(Core::settings.effects.weather != 0);

    #if defined(_GAPI_SW) || defined(_GAPI_GU)
        Core::settings.detail.filter = Core::Settings::LOW;
    #endif

    shaderCache = new ShaderCache();
    Game::startLevel((Stream*)userData);
}

static void readUserSlotAsync(Stream *stream, void *userData) {
    if (!stream)
        return; // an empty slot
    readUserSlot(stream, int(intptr_t(userData)));
    delete stream;
}

// the slots of the player, each in a file of its own
static void readUserSlots() {
    for (int i = 1; i <= SAVE_USER_SLOTS; i++) {
        char name[32];
        getUserSlotName(name, i);
        osReadSlot(new Stream(name, NULL, 0, readUserSlotAsync, (void*)intptr_t(i)));
    }
}

static void readSlotAsync(Stream *stream, void *userData) {
    if (!stream) {
        saveResult = SAVE_RESULT_ERROR;
        readUserSlots();
        return;
    }

    readSaveSlots(stream);
    delete stream;

    saveResult = SAVE_RESULT_SUCCESS;
    readUserSlots();
}

void readSlots() {
    ASSERT(saveResult != SAVE_RESULT_WAIT);

    if (saveResult == SAVE_RESULT_WAIT)
        return;

    LOG("Read Slots...\n");
    saveResult = SAVE_RESULT_WAIT;

    osReadSlot(new Stream(SAVE_FILENAME, NULL, 0, readSlotAsync, NULL));
}

namespace Game {

    void stopChannel(Sound::Sample *channel) {
        if (level) level->stopChannel(channel);
    }

    void init(Stream *lvl) {
        loadSlot    = -1;
        nextLevel   = NULL;
        shaderCache = NULL;
        level       = NULL;

        memset(cheatSeq, 0, sizeof(cheatSeq));

        Core::init();
        Sound::callback = stopChannel;

        if (lvl->size == -1) {
            delete lvl;
            Core::quit();
            return;
        }

        Core::settings.version = SETTINGS_READING;
        Stream::cacheRead("settings", loadSettings, lvl);
        readSlots();
    }

    void init(const char *lvlName = NULL) {
        #ifdef DEBUG_RENDER
            Debug::init();
        #endif
        char fileName[255];

        TR::isGameEnded = false;

        TR::Version version = TR::getGameVersion();

    #ifdef OS_GAME_DIRS
        // each game has its own saves and settings (the save slots of a game and its options don't mix with the others)
        const char *gameDir = NULL;
        switch (version & TR::VER_VERSION) {
            case TR::VER_TR1 : gameDir = "tr1"; break;
            case TR::VER_TR2 : gameDir = "tr2"; break;
            case TR::VER_TR3 : gameDir = "tr3"; break;
            case TR::VER_TR4 : gameDir = "tr4"; break;
            default          : ;
        }
        if (gameDir) {
            const char *saveFiles[]  = { SAVE_FILENAME, "settings" };
            const char *cacheFiles[] = { "settings" };
            bool sameDir = strcmp(saveDir, cacheDir) == 0;
            osUseGameDir(saveDir, sizeof(saveDir), gameDir, saveFiles, sameDir ? 2 : 1);
            if (sameDir)
                strcpy(cacheDir, saveDir);
            else
                osUseGameDir(cacheDir, sizeof(cacheDir), gameDir, cacheFiles, 1);
        }
    #endif

        if (!lvlName)
            TR::getGameLevelFile(fileName, version, TR::getTitleId(version));
        else
            strcpy(fileName, lvlName);

        inventory = new Inventory();

        init(new Stream(fileName));
    }

    void deinit() {
        freeSaveSlots();

        #ifdef DEBUG_RENDER
            Debug::deinit();
        #endif
        delete inventory;
        delete level;
        UI::deinit();
        delete shaderCache;
        Core::deinit();
    }

    void updateTick() {
        Input::update();
        Network::update();

        for (int32 i = 0; i < MAX_PLAYERS; i++)
        {
            if (level->players[i]) {
                cheatControl(i);
            }
        }

        // Only check for cStart if the inventory is not active.
        // Otherwise if cStart was binded to item selection key in inventory it would reset the player.
        if (!level->level.isTitle() && !inventory->isActive()) {
            if (Input::lastState[0] == cStart) level->addPlayer(0);
            if (Input::lastState[1] == cStart) level->addPlayer(1);
        }

        float dt = Core::deltaTime;
        if (Input::down[ikR]) // slow motion (for animation debugging)
            Core::deltaTime /= 10.0f;

        if (Input::down[ikT]) // fast motion
            for (int i = 0; i < 9; i++)
                level->update();

        level->update();

        Core::deltaTime = dt;
    }

    void quickLoad(bool forced = false) {
        if (!level) return;

        int slot = getSaveSlot(level->level.id, true);

        if (slot == -1) {
            slot = getSaveSlot(level->level.id, false);
        }

        if (slot > -1) {
            level->loadGame(slot);
            if (forced) {
                level->loadGame(slot);
                level->loadLevel(saveSlots[slot].getLevelID());
                level->loadNextLevelData();
                if (nextLevel) {
                    startLevel(nextLevel);
                    nextLevel = NULL;
                    inventory->titleTimer = 0.0f;
                }
            }
        }
    }

    bool update() {
    // async load for settings
        if (Core::settings.version == SETTINGS_READING)
            return true;

        PROFILE_MARKER("UPDATE");

        if (!Core::update())
            return false;

        float delta = Core::deltaTime;

        if (nextLevel) {
            startLevel(nextLevel);
            nextLevel = NULL;
        }

        if (level->isEnded)
            return true;

    #ifdef _DEBUG
        if (Input::down[ikShift] && Input::down[ikF]) { // F alone shows the FPS
            level->flipMap();
            Input::down[ikF] = false;
        }
    #endif

    #ifdef _DEBUG_SHADERS
        if (Input::down[ikCtrl] && Input::down[ik1]) {
            delete shaderCache;
            shaderCache = new ShaderCache();
            Input::down[ik1] = false;
        }
    #endif

        if (Input::down[ik5] && !inventory->isActive()) { // the list of the slots of the player, as F5 of the original
            if (level->players[0]->canSaveGame() && !TR::isTitleLevel(level->level.id) && !TR::isCutsceneLevel(level->level.id))
                level->invShow(0, Inventory::PAGE_SAVEGAME, -1);
            Input::down[ik5] = false;
        }

        if (Input::down[ik9] && !inventory->isActive()) {
            quickLoad();
            Input::down[ik9] = false;
        }

        if (!level->level.isCutsceneLevel())
            delta = min(0.2f, delta);

        while (delta > EPS) {
            Core::deltaTime = min(delta, 1.0f / 30.0f);
            Game::updateTick();
            delta -= Core::deltaTime;
            if (Core::resetState) // resetTime was called
                break;
        }

        return true;
    }

    bool frameBegin() {
        if (Core::settings.version == SETTINGS_READING) return false;
        Core::reset();
        if (Core::beginFrame()) {
            level->renderPrepare();
            return true;
        }
        return false;
    }

    void frameRender() {
        if (Core::settings.version == SETTINGS_READING) return;

        PROFILE_MARKER("RENDER");
        PROFILE_TIMING(Core::stats.tFrame);

        level->render();
        #ifdef DEBUG_RENDER
            level->renderDebug();
        #endif    
    }

    void frameEnd() {
        if (Core::settings.version == SETTINGS_READING) return;

        UI::renderTouch();
        Core::endFrame();
    }

#ifdef _GAPI_GL
    // saves the back buffer as screenshot_NNNN.jpg in the save folder of the game
    void saveScreenshot() {
        char name[sizeof(saveDir) + 32];
        for (int i = 0; i < 10000; i++) {
            sprintf(name, "%sscreenshot_%04d.jpg", saveDir, i);
            FILE *f = fopen(name, "rb");
            if (!f) break;
            fclose(f);
        }

        int w = Core::width;
        int h = Core::height;
        uint8 *data = new uint8[w * h * 4];
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data);

        stbi_flip_vertically_on_write(1); // GL rows go from the bottom
        if (stbi_write_jpg(name, w, h, 4, data, 90))
            LOG("save %s\n", name);
        delete[] data;
    }
#endif

    bool render() {
        if (frameBegin()) {
            frameRender();
            frameEnd();
        #ifdef _GAPI_GL
            if (Input::down[ikF12]) {
                saveScreenshot();
                Input::down[ikF12] = false;
            }
        #endif
            return true;
        }
        return false;
    }
}

#endif
