#include <string.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>
#include <getopt.h>
#include <pwd.h>

#include <SDL2/SDL.h>

#include "game.h"

#define WND_TITLE    "OpenLara"

// timing
Uint64 startCounter = 0;
Uint64 counterFreq  = 0;

int osGetTimeMS() {
    if (!counterFreq) {
        counterFreq  = SDL_GetPerformanceFrequency();
        startCounter = SDL_GetPerformanceCounter();
    }
    return int((SDL_GetPerformanceCounter() - startCounter) * 1000ULL / counterFreq);
}

// sound
#define SND_FRAME_SIZE  4
#define SND_FRAMES      1024

SDL_AudioDeviceID sdl_audiodev;

void sndFill(void *udata, Uint8 *stream, int len) {
    // the device asks for its own buffer size, each frame is 4 bytes long (16bit stereo sound)
    int frames = len / SND_FRAME_SIZE;
    if (frames > 0)
        Sound::fill((Sound::Frame*)stream, frames);
}

bool sndInit() {
    int FREQ = 44100;

    SDL_AudioSpec desired, obtained;

    desired.freq     = FREQ;
    desired.format   = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples  = SND_FRAMES;
    desired.callback = sndFill;
    desired.userdata = NULL;

    // the format and the rate are converted by SDL if the device wants others, its buffer size is taken as it is
    sdl_audiodev = SDL_OpenAudioDevice(NULL, 0, &desired, &obtained, SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
    if (sdl_audiodev == 0)
    {
        LOG ("SDL2: error opening audio device: %s\n", SDL_GetError());
        Sound::noOutput = true; // no sound, don't keep the played ones waiting for the output
        return false;
    }

    if (desired.samples != obtained.samples) {
        LOG ("SDL2: the audio device uses %d samples instead of %d\n", obtained.samples, desired.samples);
    }

    SDL_PauseAudioDevice(sdl_audiodev,0);

    return true;
}

void sndFree() {
    if (!sdl_audiodev)
        return;

    SDL_PauseAudioDevice(sdl_audiodev,1);
    SDL_CloseAudioDevice(sdl_audiodev);
}

// Input

#define MAX_JOYS 4
#define JOY_DEAD_ZONE_STICK      8192
#define WIN_W 1280
#define WIN_H 720

struct sdl_input *sdl_inputs;
int sdl_numjoysticks, sdl_numcontrollers;
SDL_Joystick *sdl_joysticks[MAX_JOYS];
SDL_GameController *sdl_controllers[MAX_JOYS];
SDL_Haptic *sdl_haptics[MAX_JOYS];
SDL_Window *sdl_window;
SDL_DisplayMode sdl_displaymode;

bool fullscreen;

vec2 joyL, joyR;

bool osJoyReady(int index) {
    return index == 0; // TODO
}

void osJoyVibrate(int index, float L, float R) {
    if (index >= sdl_numcontrollers)
        return;
    if (SDL_IsGameController(index)) {
        SDL_GameControllerRumble(sdl_controllers[index], L*0xFFFF, R*0xFFFF, 500);
    } else {
        SDL_HapticRumblePlay(sdl_haptics[index], L+R, 500);
    }
}

bool isKeyPressed (SDL_Scancode scancode) {
    const Uint8 *state = SDL_GetKeyboardState(NULL);
    if (state[scancode]) {
        return true;
    }
    return false;
}

#ifndef _GAPI_GLES 
void toggleFullscreen () {

    Uint32 flags = 0;

    fullscreen = !fullscreen;

    flags = fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0;

    SDL_SetWindowFullscreen (sdl_window, flags);

    // Tell the engine we have changed display size!
    Core::width  = fullscreen ? sdl_displaymode.w : WIN_W;
    Core::height = fullscreen ? sdl_displaymode.h : WIN_H;
}
#endif

InputKey codeToInputKey(int code) {
    switch (code) {
    // keyboard
        case SDL_SCANCODE_LEFT       : return ikLeft;
        case SDL_SCANCODE_RIGHT      : return ikRight;
        case SDL_SCANCODE_UP         : return ikUp;
        case SDL_SCANCODE_DOWN       : return ikDown;
        case SDL_SCANCODE_SPACE      : return ikSpace;
        case SDL_SCANCODE_TAB        : return ikTab;
        case SDL_SCANCODE_RETURN     : return ikEnter;
        case SDL_SCANCODE_ESCAPE     : return ikEscape;
        case SDL_SCANCODE_LSHIFT     :
        case SDL_SCANCODE_RSHIFT     : return ikShift;
        case SDL_SCANCODE_LCTRL      :
        case SDL_SCANCODE_RCTRL      : return ikCtrl;
        case SDL_SCANCODE_LALT       :
        case SDL_SCANCODE_RALT       : return ikAlt;
        case SDL_SCANCODE_0          : return ik0;
        case SDL_SCANCODE_1          : return ik1;
        case SDL_SCANCODE_2          : return ik2;
        case SDL_SCANCODE_3          : return ik3;
        case SDL_SCANCODE_4          : return ik4;
        case SDL_SCANCODE_5          : return ik5;
        case SDL_SCANCODE_6          : return ik6;
        case SDL_SCANCODE_7          : return ik7;
        case SDL_SCANCODE_8          : return ik8;
        case SDL_SCANCODE_9          : return ik9;
        case SDL_SCANCODE_A          : return ikA;
        case SDL_SCANCODE_B          : return ikB;
        case SDL_SCANCODE_C          : return ikC;
        case SDL_SCANCODE_D          : return ikD;
        case SDL_SCANCODE_E          : return ikE;
        case SDL_SCANCODE_F          : return ikF;
        case SDL_SCANCODE_G          : return ikG;
        case SDL_SCANCODE_H          : return ikH;
        case SDL_SCANCODE_I          : return ikI;
        case SDL_SCANCODE_J          : return ikJ;
        case SDL_SCANCODE_K          : return ikK;
        case SDL_SCANCODE_L          : return ikL;
        case SDL_SCANCODE_M          : return ikM;
        case SDL_SCANCODE_N          : return ikN;
        case SDL_SCANCODE_O          : return ikO;
        case SDL_SCANCODE_P          : return ikP;
        case SDL_SCANCODE_Q          : return ikQ;
        case SDL_SCANCODE_R          : return ikR;
        case SDL_SCANCODE_S          : return ikS;
        case SDL_SCANCODE_T          : return ikT;
        case SDL_SCANCODE_U          : return ikU;
        case SDL_SCANCODE_V          : return ikV;
        case SDL_SCANCODE_W          : return ikW;
        case SDL_SCANCODE_X          : return ikX;
        case SDL_SCANCODE_Y          : return ikY;
        case SDL_SCANCODE_Z          : return ikZ;
        case SDL_SCANCODE_F11        : return ikF11;
        case SDL_SCANCODE_F12        : return ikF12;
        case SDL_SCANCODE_AC_HOME    : return ikEscape;
    }
    return ikNone;
}

JoyKey controllerCodeToJoyKey(int code) {
// joystick using the modern SDL GameController interface
    switch (code) {
        case SDL_CONTROLLER_BUTTON_A                    : return jkA;
        case SDL_CONTROLLER_BUTTON_B                    : return jkB;
        case SDL_CONTROLLER_BUTTON_X                    : return jkX;
        case SDL_CONTROLLER_BUTTON_Y                    : return jkY;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER         : return jkLB;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER        : return jkRB;
        case SDL_CONTROLLER_BUTTON_BACK                 : return jkSelect;
        case SDL_CONTROLLER_BUTTON_START                : return jkStart;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK            : return jkL;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK           : return jkR;
        case SDL_CONTROLLER_BUTTON_DPAD_UP              : return jkUp;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN            : return jkDown;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT            : return jkLeft;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT           : return jkRight;
    }
    return jkNone;
}

JoyKey joyCodeToJoyKey(int buttonNumber) {
// joystick using the classic SDL Joystick interface
    switch (buttonNumber) {
        case 0 : return jkY;
        case 1 : return jkB;
        case 2 : return jkA;
        case 3 : return jkX;
        case 4 : return jkL;
        case 5 : return jkR;
        case 6 : return jkLB;
        case 7 : return jkRB;
        case 8 : return jkSelect;
        case 9 : return jkStart;
    }
    return jkNone;
}

int joyGetIndex(SDL_JoystickID id) {
    int i;
    for (i=0 ; i < sdl_numjoysticks; i++) {
        if (SDL_JoystickInstanceID(sdl_joysticks[i]) == id) {
            return i;
        }
    }
    return -1;
}

// To know if it's a gamecontroller when we only have the instanceID
bool joyIsController (Sint32 instanceID) {
    int i;
    bool ret = false;
    
    // We can't use SDL_IsGameController after we have physically disconnected a joystick, so we use this workaround.
    for (i = 0; i < sdl_numcontrollers; i++) {
        if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(sdl_controllers[i])) == instanceID) {
            ret = true;
            break;
        }
    }
    return ret;
}

void joyAdd(int index) {
    if(SDL_IsGameController(index)) {
        SDL_GameController *controller = SDL_GameControllerOpen(index);
        sdl_controllers[index] = controller;
        sdl_joysticks[index] = SDL_GameControllerGetJoystick(controller);
        sdl_numcontrollers++;
    }
    else {
        sdl_joysticks[index] = SDL_JoystickOpen(index);
        sdl_haptics[index] = SDL_HapticOpenFromJoystick(sdl_joysticks[index]);
        SDL_HapticRumbleInit(sdl_haptics[index]);
    }
    // Update number of joysticks
    sdl_numjoysticks = SDL_NumJoysticks();
    sdl_numjoysticks = (sdl_numjoysticks < MAX_JOYS )? sdl_numjoysticks : MAX_JOYS;
}

void joyRemove(Sint32 instanceID) {
    int i;

    // Closing game controller
    if (joyIsController(instanceID)) {
        for (i = 0; i < sdl_numcontrollers; i++) {
            if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(sdl_controllers[i])) == instanceID) {
                SDL_GameControllerClose(sdl_controllers[i]);
                sdl_controllers[i] = NULL;
                sdl_numcontrollers--;
                sdl_numjoysticks--;
            }
        }   
    }
    // Closing joystick
    else {
        i = joyGetIndex(instanceID);    
        if (i >= 0) {
            SDL_JoystickClose(sdl_joysticks[i]);
            SDL_HapticClose(sdl_haptics[i]);
            sdl_haptics[i] = NULL;
            sdl_numjoysticks--;
        }
    }
}

bool inputInit() {
    int index;
    joyL = joyR = vec2(0);
    sdl_numjoysticks = SDL_NumJoysticks();
    sdl_numjoysticks = (sdl_numjoysticks < MAX_JOYS )? sdl_numjoysticks : MAX_JOYS;

    for (index = 0; index < MAX_JOYS; index++)
        sdl_joysticks[index] = NULL;

    for (index = 0; index < sdl_numjoysticks; index++)
        joyAdd(index);
    return true;
}

void inputFree() {
    int i;
    Sint32 instanceID;

    for (i = 0; i < sdl_numjoysticks; i++) {
        instanceID = SDL_JoystickInstanceID(sdl_joysticks[i]);
        joyRemove(instanceID);
    }
}

float joyAxisValue(int value) {
    if (value > -JOY_DEAD_ZONE_STICK && value < JOY_DEAD_ZONE_STICK)
        return 0.0f;
    return value / 32767.0f;
}

float joyTrigger(int value) {
    return min(1.0f, value / 255.0f);
}

vec2 joyDir(const vec2 &value) {
    float dist = min(1.0f, value.length());
    return value.normal() * dist;
}

void inputUpdate() {
// get input events

    int joyIndex;
    SDL_Event event;

    while (SDL_PollEvent(&event) == 1) { // while there are still events to be processed
        switch (event.type) {
            case SDL_QUIT:
                Core::isQuit = true;

            case SDL_KEYDOWN: {
                int scancode = event.key.keysym.scancode;
                InputKey key = codeToInputKey(scancode);
                if (key != ikNone) {
                    Input::setDown(key, 1);
                }

#ifndef _GAPI_GLES 
                if (scancode == SDL_SCANCODE_RETURN) {
                    if (isKeyPressed(SDL_SCANCODE_LALT) && isKeyPressed(SDL_SCANCODE_RETURN)) {
                        toggleFullscreen();
                    }
                }
#endif
                break;
            }

            case SDL_KEYUP: {
                int scancode = event.key.keysym.scancode;
                InputKey key = codeToInputKey(scancode);
                if (key != ikNone)
                    Input::setDown(key, 0);
                break;
            }

            // Joystick reading using the modern SDL GameController interface
            case SDL_CONTROLLERBUTTONDOWN: {
                joyIndex = joyGetIndex(event.cbutton.which);
                JoyKey key = controllerCodeToJoyKey(event.cbutton.button);
                Input::setJoyDown(joyIndex, key, 1);
                break;
            }
            case SDL_CONTROLLERBUTTONUP: {
                joyIndex = joyGetIndex(event.cbutton.which);
                JoyKey key = controllerCodeToJoyKey(event.cbutton.button);
                Input::setJoyDown(joyIndex, key, 0);
                break;
            }

            case SDL_CONTROLLERAXISMOTION: {
                joyIndex = joyGetIndex(event.caxis.which);
                switch (event.caxis.axis) {
                    case SDL_CONTROLLER_AXIS_LEFTX:
                        joyL.x = joyAxisValue(event.caxis.value);
                        break;
                    case SDL_CONTROLLER_AXIS_LEFTY:
                        joyL.y = joyAxisValue(event.caxis.value);
                        break;
                    case SDL_CONTROLLER_AXIS_RIGHTX:
                        joyR.x = joyAxisValue(event.caxis.value);
                        break;
                    case SDL_CONTROLLER_AXIS_RIGHTY:
                        joyR.y = joyAxisValue(event.caxis.value);
                        break;
                }
                Input::setJoyPos(joyIndex, jkL, joyDir(joyL));
                Input::setJoyPos(joyIndex, jkR, joyDir(joyR));
                break;
            }

            // GameController connection or disconnection
            case SDL_CONTROLLERDEVICEADDED: {
                 // Upon connection, 'which' is the internal SDL2 joystick index,
                 // but on disconnection, 'which' is the instanceID.
                 // We store the joysticks in their corresponding position on the joysticks array,
                 // IE: joystick with index 3 will be in sdl_joysticks[3].
                 joyAdd(event.cdevice.which);
                 break;
            }
            case SDL_CONTROLLERDEVICEREMOVED: {
                joyRemove(event.cdevice.which);
                break;
            }

            // Joystick reading using the old SDL Joystick interface
            case SDL_JOYBUTTONDOWN:
            case SDL_JOYBUTTONUP:
            case SDL_JOYAXISMOTION:
            case SDL_JOYDEVICEADDED:
            case SDL_JOYDEVICEREMOVED:
                // Only handle the event if the joystick is incompatible with the SDL_GameController interface.
                // (Otherwise it will interfere with the normal action of the SDL_GameController API, because
                // the event is both a GameController event AND a Joystick event.)
                if (SDL_IsGameController(joyIndex)) {
                    break;
                }

                switch (event.type) {
                    case SDL_JOYBUTTONDOWN: {
                       joyIndex = joyGetIndex(event.jbutton.which);
                       JoyKey key = joyCodeToJoyKey(event.jbutton.button);
                       Input::setJoyDown(joyIndex, key, 1);
                       break;
                    }
                    case SDL_JOYBUTTONUP: {
                        joyIndex = joyGetIndex(event.jbutton.which);
                        JoyKey key = joyCodeToJoyKey(event.jbutton.button);
                        Input::setJoyDown(joyIndex, key, 0);
                        break;
                    }
                    case SDL_JOYAXISMOTION: {
                        joyIndex = joyGetIndex(event.jaxis.which);
                        switch (event.jaxis.axis)
                        {
                            // In the classic joystick interface we know what axis changed by it's number,
                            // they have no names like on the fancy GameController interface. 
                            case 0: joyL.x = joyAxisValue(event.jaxis.value); break;
                            case 1: joyL.y = joyAxisValue(event.jaxis.value); break;
                            case 2: joyR.x = joyAxisValue(event.jaxis.value); break;
                            case 3: joyR.y = joyAxisValue(event.jaxis.value); break;
                        }
                        Input::setJoyPos(joyIndex, jkL, joyDir(joyL));
                        Input::setJoyPos(joyIndex, jkR, joyDir(joyR));
                        break;
                    }

                    // Joystick connection or disconnection
                    case SDL_JOYDEVICEADDED: {
                        // Upon connection, 'which' is the internal SDL2 joystick index,
                        // but on disconnection, 'which' is the instanceID.
                        // We store the joysticks in their corresponding position on the joysticks array,
                        // IE: joystick with index 3 will be in sdl_joysticks[3].
                        joyAdd(event.jdevice.which);
                        break;
                    }
                    case SDL_JOYDEVICEREMOVED: {
                         joyRemove(event.jdevice.which);
                         break;
                    }
                    break;
                }
        }
    }
}

#if defined(_DEBUG) || defined(DEBUG) // testing options of the debug builds, the values as in the Windows version
    #define START_OPTIONS

enum { OPTION_POS = 256, OPTION_GIVE, OPTION_ACTIVATE };

// --pos=room,x,y,z,angle puts Lara there in the first level
static bool parsePos(const char *arg) {
    LaraStartPos &p = laraStartPos;
    p.set = sscanf(arg, "%d,%f,%f,%f,%f", &p.room, &p.pos.x, &p.pos.y, &p.pos.z, &p.angle) == 5;
    return p.set;
}

// --give=item[,item...] puts items into the inventory (KEY_ITEM_2, SHOTGUN:10, ALL: those the level needs)
static void parseGive(const char *arg) {
    while (*arg) {
        char name[64];
        int len = 0;
        while (*arg && *arg != ',') {
            if (len < int(sizeof(name)) - 1) name[len++] = *arg;
            arg++;
        }
        name[len] = 0;
        if (*arg == ',') arg++;
        laraStartGive(name);
    }
}

// --activate=index[,index...] triggers entities a second in
static void parseActivate(const char *arg) {
    int count = 0;
    while (*arg && count < COUNT(laraStartPos.activate) - 1) {
        laraStartPos.activate[count++] = atoi(arg);
        while (*arg && *arg != ',') arg++;
        if (*arg == ',') arg++;
    }
    laraStartPos.activate[count] = -1;
}
#endif

void print_help(int argc, char **argv) {
    
    printf("%s [OPTION]\nA open source re-implementation of the classic Tomb Raider engine.\n",
           argc ? argv[0] : "OpenLara");
    puts("-d [DIRECTORY]  directory where data files are");
    puts("-l [FILE]       load a specific level file");
    puts("-f              start in fullscreen mode (else a window of 1280x720 on a desktop)");
    puts("-s, --load      load the latest save at once instead of the title menu");
#ifdef START_OPTIONS
    puts("--pos=room,x,y,z,angle  put Lara there (the line F11 writes to positions.txt works as it is)");
    puts("--give=item[,item...]   items to start with: KEY_ITEM_2, SHOTGUN:10, ALL...");
    puts("--activate=index[,...]  entities to trigger a second in");
#endif
    puts("-h              print this help");
}

int main(int argc, char **argv) {
    
    cacheDir[0] = saveDir[0] = contentDir[0] = 0;
    char *lvlName = nullptr;

    int option;
    static const struct option longOptions[] = {
        { "load", no_argument, NULL, 's' },
    #ifdef START_OPTIONS
        { "pos",      required_argument, NULL, OPTION_POS      },
        { "give",     required_argument, NULL, OPTION_GIVE     },
        { "activate", required_argument, NULL, OPTION_ACTIVATE },
    #endif
        { NULL, 0, NULL, 0 }
    };
    while ((option = getopt_long(argc, argv, "hl:d:fs", longOptions, NULL)) != -1) {
        switch(option) {
            case 's':
               laraStartPos.load = true;
               break;
            case 'h':
                print_help(argc, argv);
                return 0;
            case 'l':
               lvlName = optarg;
               break;
            case 'd':
               strncpy(contentDir, optarg, 254);
               break;
            case 'f':
               fullscreen = true;
               break;
        #ifdef START_OPTIONS
            case OPTION_POS :
               if (!parsePos(optarg)) {
                   printf("--pos=room,x,y,z,angle expected: %s\n", optarg);
                   return -1;
               }
               break;
            case OPTION_GIVE :
               parseGive(optarg);
               break;
            case OPTION_ACTIVATE :
               parseActivate(optarg);
               break;
        #endif
            case ':':
                printf("option %c needs a value\n", optopt);
                print_help(argc, argv);
                return -1;
            case '?':
                printf("unknown option: %c\n", optopt);
                print_help(argc, argv);
                return -1;
            default:
                break;
        }
    }

#ifdef START_OPTIONS
    if (!lvlName && optind < argc) // the level without -l
        lvlName = argv[optind];
#endif

    size_t contentDirLen = strlen(contentDir);

    if (contentDirLen > 0 &&
        contentDir[contentDirLen-1] != '/' && contentDir[contentDirLen-1] != '\\' &&
        contentDirLen < 254) {
        contentDir[contentDirLen] = '/';
        contentDir[contentDirLen+1] = '\0';
    }

    // under WSL Mesa falls back to the llvmpipe software renderer, the GPU is reached through D3D12 (/dev/dxg),
    // unless the user picked a driver already
    if (access("/dev/dxg", F_OK) == 0)
        setenv("GALLIUM_DRIVER", "d3d12", 0);

    int w, h;
    SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER|SDL_INIT_HAPTIC) != 0) {
        // the sound or the gamepads may fail alone, the game goes on without them, but not without the video
        printf("SDL_Init: %s\n", SDL_GetError());
        if (!SDL_WasInit(SDL_INIT_VIDEO) && SDL_InitSubSystem(SDL_INIT_VIDEO|SDL_INIT_EVENTS) != 0) {
            printf("No video: %s\n", SDL_GetError());
            printf("Without a desktop (X11, Wayland) SDL draws through KMS/DRM: the GPU driver must be on (Raspberry Pi:\n"
                   "dtoverlay=vc4-kms-v3d in config.txt), the user in the video, render and input groups, and Mesa\n"
                   "installed (libgbm1, libgl1-mesa-dri, libegl-mesa0). ./install-deps.sh checks these.\n");
            return 1;
        }
    }
    printf("Video driver: %s\n", SDL_GetCurrentVideoDriver());

    if (SDL_GetCurrentDisplayMode(0, &sdl_displaymode) != 0) {
        printf("SDL_GetCurrentDisplayMode: %s\n", SDL_GetError());
        sdl_displaymode.w = WIN_W;
        sdl_displaymode.h = WIN_H;
    }

#ifdef _GAPI_GLES
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif

#if defined(_GAPI_GLES) && !defined(_GAPI_GLES2)
    // GLES 3 for the 3D textures (the clouds of the sky), the renderer reads the version asked for
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    /* In desktop GL, start in fullscreen when instructed to do so. */
    /* In GLES, a window of WIN_W x WIN_H on a desktop (X11, Wayland, WSLg: drawing the whole of a big screen in
       software was slow), fullscreen with -f and where there is no desktop (KMS/DRM). */
#ifdef _GAPI_GLES
    const char *videoDriver = SDL_GetCurrentVideoDriver();
    bool desktop = videoDriver && (!strcmp(videoDriver, "x11") || !strcmp(videoDriver, "wayland"));
    if (desktop && !fullscreen) {
        sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            WIN_W, WIN_H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    } else {
        fullscreen = true;
        sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            sdl_displaymode.w, sdl_displaymode.h, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
#else
    if (fullscreen) {
        sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            sdl_displaymode.w, sdl_displaymode.h, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
    else {
        sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            WIN_W, WIN_H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    }
#endif
 
#if defined(_GAPI_GLES) && !defined(_GAPI_GLES2)
    if (!sdl_window) {
        // SDL looks for an EGL config of the GLES version asked for when it makes the window (KMS/DRM),
        // a GPU of GLES 2 only (the VideoCore IV of a Raspberry Pi 3 and older) has none of GLES 3
        printf("SDL_CreateWindow (GLES 3): %s, trying GLES 2\n", SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        if (fullscreen)
            sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                sdl_displaymode.w, sdl_displaymode.h, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP);
        else
            sdl_window = SDL_CreateWindow(WND_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                WIN_W, WIN_H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    }
#endif
    if (!sdl_window) {
        printf("SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // We try to use the current video mode, but we inform the core of whatever mode SDL2 gave us in the end. 
    SDL_GetWindowSize(sdl_window, &w, &h);

    Core::width  = w;
    Core::height = h;

    SDL_GLContext context = SDL_GL_CreateContext(sdl_window);
#if defined(_GAPI_GLES) && !defined(_GAPI_GLES2)
    if (!context) { // no GLES 3 here, the renderer goes without its features
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        context = SDL_GL_CreateContext(sdl_window);
    }
#endif
    if (!context) {
        printf("SDL_GL_CreateContext: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_ShowCursor(SDL_DISABLE);

    const char *home;
    if (!(home = getenv("HOME")))
        home = getpwuid(getuid())->pw_dir;
    strcat(cacheDir, home);
    strcat(cacheDir, "/.openlara/");

    struct stat st = {0};
    if (stat(cacheDir, &st) == -1 && mkdir(cacheDir, 0777) == -1)
        cacheDir[0] = 0;
    strcpy(saveDir, cacheDir);

    counterFreq  = SDL_GetPerformanceFrequency();
    startCounter = SDL_GetPerformanceCounter();

    sndInit();

    inputInit();

    Game::init(lvlName);

    while (!Core::isQuit) {
        inputUpdate();

        if (Game::update()) {
            Game::render();
            Core::waitVBlank();
            SDL_GL_SwapWindow(sdl_window);
        } else {
            SDL_Delay(0);
        }
    };

    sndFree();
    Game::deinit();

    SDL_DestroyWindow(sdl_window);
    SDL_Quit();

    return 0;
}
