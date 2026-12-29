#ifndef H_LANG
#define H_LANG

// Thanks: SuiKaze Raider

enum StringID {
      STR_EMPTY
// common
    , STR_LOADING
    , STR_HELP_PRESS
    , STR_HELP_TEXT
    , STR_LEVEL_STATS
    , STR_HINT_SAVING
    , STR_HINT_SAVING_DONE
    , STR_HINT_SAVING_ERROR
    , STR_YES
    , STR_NO
    , STR_OFF
    , STR_ON
    , STR_NO_STEREO
    , STR_SBS
    , STR_ANAGLYPH
    , STR_SPLIT
    , STR_VR
    , STR_QUALITY_LOW
    , STR_QUALITY_MEDIUM
    , STR_QUALITY_HIGH
    , STR_LANG_EN
    , STR_LANG_FR
    , STR_LANG_DE
    , STR_LANG_ES
    , STR_LANG_IT
    , STR_LANG_PL
    , STR_LANG_PT
    , STR_LANG_RU
    , STR_LANG_JA
    , STR_LANG_GR
    , STR_LANG_FI
    , STR_LANG_CZ
    , STR_LANG_CN
    , STR_LANG_HU
    , STR_LANG_SV
    , STR_LANG_KO	// for Korean support
    , STR_APPLY
    , STR_GAMEPAD_1
    , STR_GAMEPAD_2
    , STR_GAMEPAD_3
    , STR_GAMEPAD_4
    , STR_NOT_READY
    , STR_PLAYER_1
    , STR_PLAYER_2
    , STR_PRESS_ANY_KEY
    , STR_HELP_SELECT
    , STR_HELP_BACK
// inventory pages
    , STR_OPTION
    , STR_INVENTORY
    , STR_ITEMS
// save game page
    , STR_SAVEGAME
    , STR_CURRENT_POSITION
// inventory option
    , STR_GAME
    , STR_MAP
    , STR_COMPASS
    , STR_STOPWATCH
    , STR_HOME
    , STR_DETAIL
    , STR_SOUND
    , STR_CONTROLS
    , STR_GAMMA
// passport menu
    , STR_LOAD_GAME
    , STR_START_GAME
    , STR_RESTART_LEVEL
    , STR_EXIT_TO_TITLE
    , STR_EXIT_GAME
    , STR_SELECT_LEVEL
    , STR_FROM_START
// detail options
    , STR_SELECT_DETAIL
    , STR_OPT_DETAIL_FILTER
    , STR_OPT_DETAIL_LIGHTING
    , STR_OPT_DETAIL_SHADOWS
    , STR_OPT_DETAIL_WATER
    , STR_OPT_DETAIL_VSYNC
    , STR_OPT_DETAIL_STEREO
    , STR_OPT_SIMPLE_ITEMS
    , STR_OPT_RESOLUTION
    , STR_SCALE_100
    , STR_SCALE_75
    , STR_SCALE_50
    , STR_SCALE_25
    , STR_OPT_DETAIL_GRIME
    , STR_OPT_DETAIL_FOG
    , STR_OPT_DETAIL_FOG_COLOR
    , STR_FOG_GRAY
    , STR_FOG_BLACK
    , STR_FOG_BLUE
    , STR_FOG_SAND
    , STR_OPT_DETAIL_WEATHER
// sound options
    , STR_SET_VOLUMES
    , STR_REVERBERATION
    , STR_OPT_SUBTITLES
    , STR_OPT_LANGUAGE
// controls options
    , STR_SET_CONTROLS
    , STR_OPT_CONTROLS_KEYBOARD
    , STR_OPT_CONTROLS_GAMEPAD
    , STR_OPT_CONTROLS_VIBRATION
    , STR_OPT_CONTROLS_RETARGET
    , STR_OPT_CONTROLS_MULTIAIM
    // controls
    , STR_CTRL_FIRST
    , STR_CTRL_LAST = STR_CTRL_FIRST + cMAX - 1
    // keys
    , STR_KEY_FIRST
    , STR_KEY_LAST  = STR_KEY_FIRST + ikBack
    // gamepad
    , STR_JOY_FIRST
    , STR_JOY_LAST  = STR_JOY_FIRST + jkMAX - 1
// inventory items
    , STR_UNKNOWN
    , STR_EXPLOSIVE
    , STR_PISTOLS
    , STR_SHOTGUN
    , STR_MAGNUMS
    , STR_UZIS
    , STR_AMMO_PISTOLS
    , STR_AMMO_SHOTGUN
    , STR_AMMO_MAGNUMS
    , STR_AMMO_UZIS
    , STR_MEDI_SMALL
    , STR_MEDI_BIG
    , STR_LEAD_BAR
    , STR_SCION
// keys
    , STR_KEY
    , STR_KEY_SILVER
    , STR_KEY_RUSTY
    , STR_KEY_GOLD
    , STR_KEY_SAPPHIRE
    , STR_KEY_NEPTUNE
    , STR_KEY_ATLAS
    , STR_KEY_DAMOCLES
    , STR_KEY_THOR
    , STR_KEY_ORNATE
// puzzles
    , STR_PUZZLE
    , STR_PUZZLE_GOLD_IDOL
    , STR_PUZZLE_GOLD_BAR
    , STR_PUZZLE_COG
    , STR_PUZZLE_FUSE
    , STR_PUZZLE_ANKH
    , STR_PUZZLE_HORUS
    , STR_PUZZLE_ANUBIS
    , STR_PUZZLE_SCARAB
    , STR_PUZZLE_PYRAMID
// TR2 items (the names of the original script)
    , STR_TR2_KEY_GUARDHOUSE
    , STR_TR2_KEY_BOATHOUSE
    , STR_TR2_KEY_STEEL
    , STR_TR2_KEY_IRON
    , STR_TR2_KEY_LIBRARY
    , STR_TR2_KEY_DETONATOR
    , STR_TR2_KEY_PASS_RED
    , STR_TR2_KEY_PASS_YELLOW
    , STR_TR2_KEY_PASS_GREEN
    , STR_TR2_KEY_PASS_BLUE
    , STR_TR2_KEY_REST_ROOM
    , STR_TR2_KEY_CABIN
    , STR_TR2_KEY_THEATRE
    , STR_TR2_KEY_STERN
    , STR_TR2_KEY_STORAGE
    , STR_TR2_KEY_DRAWBRIDGE
    , STR_TR2_KEY_HUT
    , STR_TR2_KEY_STRONGROOM
    , STR_TR2_KEY_TRAPDOOR
    , STR_TR2_KEY_ROOFTOPS
    , STR_TR2_KEY_MAIN_HALL
    , STR_TR2_KEY_MAIN_CHAMBER
    , STR_TR2_KEY_GUN_CUPBOARD
    , STR_TR2_GONG_HAMMER
    , STR_TR2_PUZZLE_RELAY_BOX
    , STR_TR2_PUZZLE_CIRCUIT_BOARD
    , STR_TR2_PUZZLE_MACHINE_CHIP
    , STR_TR2_PUZZLE_CIRCUIT_BREAKER
    , STR_TR2_PUZZLE_SERAPH
    , STR_TR2_PUZZLE_PRAYER_WHEELS
    , STR_TR2_PUZZLE_GEMSTONES
    , STR_TR2_PUZZLE_TIBETAN_MASK
    , STR_TR2_PUZZLE_DRAGON_SEAL
    , STR_TR2_PUZZLE_MYSTIC_PLAQUE
    , STR_TR2_PUZZLE_DAGGER
    , STR_TR2_QUEST_TALION
// TR3 items (the names of the original script)
    , STR_TR3_KEY_RACETRACK
    , STR_TR3_KEY_INDRA
    , STR_TR3_PUZZLE_SCIMITAR
    , STR_TR3_KEY_GANESHA
    , STR_TR3_KEY_GATE
    , STR_TR3_PUZZLE_SERPENT_STONE
    , STR_TR3_KEY_SMUGGLER
    , STR_TR3_QUEST_SWAMP_MAP
    , STR_TR3_KEY_BISHOP
    , STR_TR3_KEY_TUCKERMAN
    , STR_TR3_KEY_FLUE_ROOM
    , STR_TR3_KEY_CATHEDRAL
    , STR_TR3_PUZZLE_OLD_PENNY
    , STR_TR3_PUZZLE_TICKET
    , STR_TR3_PUZZLE_MASONIC_MALLET
    , STR_TR3_PUZZLE_ORNATE_STAR
    , STR_TR3_KEY_MAINTENANCE
    , STR_TR3_KEY_SOLOMON
    , STR_TR3_PUZZLE_EMBALMING_FLUID
    , STR_TR3_KEY_BOILER_ROOM
    , STR_TR3_KEY_GENERATOR_ACCESS
    , STR_TR3_KEY_DETONATOR_SWITCH
    , STR_TR3_PUZZLE_BLUE_SECURITY_PASS
    , STR_TR3_PUZZLE_YELLOW_SECURITY_PASS
    , STR_TR3_KEY_KEYCARD_A
    , STR_TR3_KEY_KEYCARD_B
    , STR_TR3_PUZZLE_TOWER_ACCESS_KEY
    , STR_TR3_PUZZLE_CODE_DISK
    , STR_TR3_PUZZLE_HANGER_ACCESS_KEY
    , STR_TR3_KEY_LAUNCH_CODE_PASS
    , STR_TR3_PUZZLE_CROWBAR
    , STR_TR3_PUZZLE_GATE_CONTROL_KEY
    , STR_TR3_PUZZLE_BATTERY
    , STR_TR3_PUZZLE_WINCH_STARTER
    , STR_TR3_PUZZLE_OCEANIC_MASK
    , STR_TR3_KEY_ULI
    , STR_TR3_KEY_VAULT
    , STR_TR3_STONE_INFADA
    , STR_TR3_STONE_ELEMENT_115
    , STR_TR3_STONE_EYE_OF_ISIS
    , STR_TR3_STONE_ORA_DAGGER
    , STR_DESERT_EAGLE
    , STR_MP5
    , STR_ROCKET
    , STR_AMMO_DESERT_EAGLE
    , STR_AMMO_MP5
    , STR_AMMO_ROCKET
// TR2 level statistics (the names of the original script)
    , STR_TR2_STATS_TIME
    , STR_TR2_STATS_SECRETS
    , STR_TR2_STATS_SECRETS_OF
    , STR_TR2_STATS_KILLS
    , STR_TR2_STATS_AMMO
    , STR_TR2_STATS_MEDI
    , STR_TR2_STATS_DISTANCE
// TR1 subtitles
    , STR_TR1_SUB_CAFE
    , STR_TR1_SUB_LIFT
    , STR_TR1_SUB_CANYON
    , STR_TR1_SUB_PRISON
    , STR_TR1_SUB_22 // CUT4
    , STR_TR1_SUB_23 // CUT1
    , STR_TR1_SUB_24
    , STR_TR1_SUB_25 // CUT3
    , STR_TR1_SUB_26
    , STR_TR1_SUB_27
    , STR_TR1_SUB_28
    , STR_TR1_SUB_29
    , STR_TR1_SUB_30
    , STR_TR1_SUB_31
    , STR_TR1_SUB_32
    , STR_TR1_SUB_33
    , STR_TR1_SUB_34
    , STR_TR1_SUB_35
    , STR_TR1_SUB_36
    , STR_TR1_SUB_37
    , STR_TR1_SUB_38
    , STR_TR1_SUB_39
    , STR_TR1_SUB_40
    , STR_TR1_SUB_41
    , STR_TR1_SUB_42
    , STR_TR1_SUB_43
    , STR_TR1_SUB_44
    , STR_TR1_SUB_45
    , STR_TR1_SUB_46
    , STR_TR1_SUB_47
    , STR_TR1_SUB_48
    , STR_TR1_SUB_49
    , STR_TR1_SUB_50
    , STR_TR1_SUB_51
    , STR_TR1_SUB_52
    , STR_TR1_SUB_53
    , STR_TR1_SUB_54
    , STR_TR1_SUB_55
    , STR_TR1_SUB_56
// TR2 subtitles
    , STR_TR2_SUB_CUT1
    , STR_TR2_SUB_CUT2
    , STR_TR2_SUB_CUT3
// TR3 subtitles, in the order of their tracks (62..72 of cdaudio.wad)
    , STR_TR3_SUB_CUT3  // 62 Scott's Hut
    , STR_TR3_SUB_CUT5  // 63 Cavern Sewers
    , STR_TR3_SUB_CUT6  // 64 Jungle Camp
    , STR_TR3_SUB_CUT4  // 65 Worship Room
    , STR_TR3_SUB_CUT12 // 66 Cavern
    , STR_TR3_SUB_CUT2  // 67 Rooftops
    , STR_TR3_SUB_CUT1  // 68 Tree Shack
    , STR_TR3_SUB_CUT9  // 69 Temple Exit
    , STR_TR3_SUB_CUT8  // 70 Delivery Truck
    , STR_TR3_SUB_CUT11 // 71 Penthouse
    , STR_TR3_SUB_CUT7  // 72 Ravine
    , STR_TR3_SUB_INTRO // FMV Intr_Eng.rpl
    , STR_TR3_SUB_SAIL  // FMV Sail_Eng.rpl
    , STR_TR3_SUB_CRASH // FMV Crsh_Eng.rpl
// TR1 levels
    , STR_TR1_GYM
    , STR_TR1_LEVEL1
    , STR_TR1_LEVEL2
    , STR_TR1_LEVEL3A
    , STR_TR1_LEVEL3B
    , STR_TR1_LEVEL4
    , STR_TR1_LEVEL5
    , STR_TR1_LEVEL6
    , STR_TR1_LEVEL7A
    , STR_TR1_LEVEL7B
    , STR_TR1_LEVEL8A
    , STR_TR1_LEVEL8B
    , STR_TR1_LEVEL8C
    , STR_TR1_LEVEL10A
    , STR_TR1_LEVEL10B
    , STR_TR1_LEVEL10C
    , STR_TR1_EGYPT
    , STR_TR1_CAT
    , STR_TR1_END
    , STR_TR1_END2
// TR2 levels
    , STR_TR2_ASSAULT
    , STR_TR2_WALL
    , STR_TR2_BOAT
    , STR_TR2_VENICE
    , STR_TR2_OPERA
    , STR_TR2_RIG
    , STR_TR2_PLATFORM
    , STR_TR2_UNWATER
    , STR_TR2_KEEL
    , STR_TR2_LIVING
    , STR_TR2_DECK
    , STR_TR2_SKIDOO
    , STR_TR2_MONASTRY
    , STR_TR2_CATACOMB
    , STR_TR2_ICECAVE
    , STR_TR2_EMPRTOMB
    , STR_TR2_FLOATING
    , STR_TR2_XIAN
    , STR_TR2_HOUSE
// TR3 levels
    , STR_TR3_HOUSE
    , STR_TR3_JUNGLE
    , STR_TR3_TEMPLE
    , STR_TR3_QUADCHAS
    , STR_TR3_TONYBOSS
    , STR_TR3_SHORE
    , STR_TR3_CRASH
    , STR_TR3_RAPIDS
    , STR_TR3_TRIBOSS
    , STR_TR3_ROOFS
    , STR_TR3_SEWER
    , STR_TR3_TOWER
    , STR_TR3_OFFICE
    , STR_TR3_NEVADA
    , STR_TR3_COMPOUND
    , STR_TR3_AREA51
    , STR_TR3_ANTARC
    , STR_TR3_MINES
    , STR_TR3_CITY
    , STR_TR3_CHAMBER
    , STR_TR3_STPAUL
// TR2+ inventory items
    , STR_AUTOPISTOLS
    , STR_HARPOON
    , STR_M16
    , STR_GRENADE
    , STR_AMMO_AUTOPISTOLS
    , STR_AMMO_HARPOON
    , STR_AMMO_M16
    , STR_AMMO_GRENADE
    , STR_FLARES
    , STR_MAX
};

#ifdef _XBOX // TODO: illegal escape sequence
    #define STR_RUSSIAN "Russian"
#else
    #define STR_RUSSIAN "–усски{и"
#endif

#define STR_LANGUAGES \
      "English"       \
    , "Fran|cais"     \
    , "Deutsch"       \
    , "Espa+nol"      \
    , "Italiano"      \
    , "Polski"        \
    , "Portugu(es"    \
    , STR_RUSSIAN     \
    , "\x11\x02\x70\x01\x97\x01\xD6\xFF\xFF" \
    , "\x11\x01\x22\x01\x0F\x01\x0F\x01\x0E\x01\x06\x01\x04\x01\x0C\x01\x0B\xFF\xFF" \
    , "Suomi"         \
    , "{Cesky"        \
    , "\x11\x02\x8A\x02\x6C\x01\x54\x03\x02\xFF\xFF" \
    , "Magyar" \
    , "Svenska" \
    , "Korean"

// TR2 cutscene subtitles (English, the other languages fall back to them)
#define STR_TR2_SUBS \
    /* CUT1 */ , \
    "[10980]Pardon me, if that was just your@way of trying the doors for me." \
    "[15200]Well, that tour may@go on my keyring." \
    "[18940]Though not anymore. So, after you." \
    "[21260]Somehow, you don't behave@like you got a monk's blood." \
    "[25900]I understand that@'somehow' is in my favor." \
    "[29429]So indulge me about the dagger.@I'd be indebted with your life." \
    "[34600]These doors are waiting for the@right one, the right time to arrive." \
    "[40196]And then, the dagger's blade will" \
    "[42912]honor the hearts of@those who believe." \
    "[46039]So unless you pledge@your loyalty as well..." \
    "[49660]" \
    "[50000]And which one is that?" \
    "[52340]" \
    "[53740]To the sins and fortunes@of Marco Bartoli!" \
    "[59580]" \
    "[60300]Perhaps not just yet then." \
    "[62600]" \
    "[77460]Aha, Gianni Bartoli,@Via Caravelli, Venice." \
    "[84980]" \
    /* CUT2 */ , \
    "[18640]...Believe me, but it's not@quite the same now, is it?" \
    "[21960]" \
    "[34200]Someday you'll get a speeding@ticket for that tongue, Fabio." \
    "[43900]Eh, it's just a gut feeling that@maybe you are wrong to look there..." \
    "[55140]" \
    "[56400]Is your belief so fragile?@Relax, breathe deep." \
    "[60253]The gut, Fabio, has no more" \
    "[62466]direction than a@simple through-and-out." \
    "[65745]When my father left when I was a@boy, he confided to me that he was" \
    "[71236]enlightened, echo of his heart's@inclination rather than impulse." \
    "[76564]He possessed the Seraph." \
    "[78532]But he was just a disciple@in this design, his death" \
    "[82794]plotting a path to be short by the@lower one. His son, you understand?" \
    "[88532]Have faith, Fabio, not gut rot.@We are searching the right place." \
    "[93860]I know it. I believe it, Marco." \
    "[98160]" \
    "[99140]Good. Eros, have you...@fixed that rail yet?" \
    "[104380]Si." \
    "[105660]" \
    /* CUT3 */ , \
    "[22120]Ah... You are not one of them." \
    "[24440]But you are a monk." \
    "[26960]Brother Chen Barkhang.@You have come for me!" \
    "[30769]I saw bright lights around me..." \
    "[33600]That was gunfire. I think it was@them who got taken away by it." \
    "[40340]But you are my guide, my@path-beater to the next incarnation." \
    "[45610]I have done my time here, haven't I?" \
    "[48920]What are you doing@here? And Marco Bartoli?" \
    "[53300]" \
    "[54440]Nothing! I led a@righteous life, here for" \
    "[57391]reasons rooted only@in necessary evil." \
    "[60125]As my father was before@me, when he bombed" \
    "[63148]Gianni's vessel deep@into these waters." \
    "[65954]Now I'm here, was here, to prevent@his son from salvaging the Seraph." \
    "[70920]The Seraph?" \
    "[73040]" \
    "[75500]You not know my life's work well.@You sure you're not here for them?" \
    "[80840]Their Jackaknoori@days are well over." \
    "[84200]They want the Seraph@to unlock a malignant" \
    "[86460]treasure we contain in@our monastery in Tibet." \
    "[88935]Since being stolen by@imbecile vagabonds centuries" \
    "[91625]ago, we've been without key@to it, relying solely on" \
    "[94423]cleansing of our prayers@to keep it subdued." \
    "[96790]Then the occultist@Gianni re-acquired it." \
    "[98996]Trouble we knew: he breathed@life back into ancient belief," \
    "[102170]one not to be stopped by@any amount of head-bowing." \
    "[104914]And now again, it is here:@Marco, infected with madness." \
    "[107927]He has violent mind, but not@yet the power to satiate it." \
    "[110994]So, we reach for our@weapons once more..." \
    "[113200]" \
    "[114100]The true detox of evil." \
    "[118460]" \
    "[121400]Where can you be taking me?@Thought this was my big break." \
    "[128434]Guess changes are as good@as rest. Oh, I need one..." \
    "[134740]"

// TR3 cutscene subtitles (English, the other languages fall back to them), in the order of the
// STR_TR3_SUB_* ids; an empty one shows nothing
#define STR_TR3_SUBS \
    /* CUT3 */ , \
    "[1040]Oh, aye, come in.@Make yourself at home." \
    "[3820]I won't be a minute." \
    "[4720]At home? I've just met a man who@may as well have been Brundlefly." \
    "[8840]Fascinating, isn't it?" \
    "[10320]He was your own employee." \
    "[12000]He was a molecular biologist." \
    "[14140]He'd have been@intrigued with himself." \
    "[16160]Thanks to this material, his@Hox genes were multiplied." \
    "[19340]Do that, and the complexities@of our bodies increase@beyond our comprehension." \
    "[24340]But this is just the fringe of its@possibilities we're seeing here." \
    "[27560]My pal's exposure came from@the material impregnated@into the meteorite crater." \
    "[31740]The real capacities lie in its core," \
    "[34220]which these artefacts you're so@attached to will let me access." \
    "[37500]But you've no control over this." \
    "[39040]This is not just about@avidly spawning mutants." \
    "[42320]It's an entirely natural@acceleration of evolution." \
    "[45320]A real live laboratory@of spurred-on life." \
    "[48240]Not everyone here wants to be guinea@pigs, multi-appendaged or not." \
    "[52180]Well, that's unfortunate." \
    "[54300]It's been hit and miss@here for too long." \
    "[56540]Now the timing's spot on." \
    "[57820]I can't leave it." \
    "[59120]The Polynesians fled@in their ignorance." \
    "[61140]Darwin's half-wit sailor's the same." \
    "[62800]Ironically, making Darwin himself@miss this angle on evolution." \
    "[66760]But now, I'm here." \
    "[68580]I have the access, the@knowledge, the artefacts." \
    "[72020]Yes, but you bumped into me in India@and sent me to find them for you." \
    "[75660]Bringing me here." \
    "[76820]Listen to this gibberish." \
    "[78580]Your perception of@good timing is bad." \
    "[81340]I don't know about that." \
    "[83200]" \
    /* CUT5 */ , \
    "[19400]So, you must be after@Miss Leigh, then?" \
    "[22080]Business, not pleasure." \
    "[23560]Though obviously not@for revenge, man." \
    "[25880]You've hardly got the face for that." \
    "[27740]And you have?" \
    "[29820]" \
    "[30300]How moronic a question is that, eh?" \
    "[32980]I don't even have a face, man." \
    "[36220]I came down here looking for work." \
    "[38160]And what do I get, eh?" \
    "[39240]But Miss Leigh's cosmetic company@and her lab assistant job." \
    "[43400]No experience necessary." \
    "[45620]Good wage." \
    "[47060]Accommodation with it." \
    "[48820]Aye, locked in a flotation tank for@days on end in some fetid syrup." \
    "[53700]And when we come out, 'cause@lots of it was applied, like," \
    "[56880]no face or flesh, man." \
    "[59540]And a booting down the@waste disposal chute here." \
    "[62280]Presumed dead." \
    "[63560]Some kind of failed@experiment, then?" \
    "[65340]Oh, ta, very much." \
    "[67700]But aye, and for added insult," \
    "[70940]when I tried to take me own life," \
    "[73160]I found it just didn't work." \
    "[74940]You mean Sophia's testing some@sort of immortality power?" \
    "[78360]Along with her own@brand of facelift." \
    "[80100]Why aye, man, everlasting beauty." \
    "[82720]She's obviously not@fully worked it out yet," \
    "[84820]but she takes the best@results for herself." \
    "[87240]See, I don't care what@your business with her is." \
    "[90560]You can't be any more@shiftless than what she is." \
    "[93600]So I'm going to go out@of my way to help you." \
    "[96300]That is, after you've done@something for us here, like." \
    "[100380]Very generous of you." \
    "[101880]What do you want?" \
    "[103020]A bottle of that mummy@preservation stuff from@the Natural History Museum." \
    "[107520]Embalming fluid?" \
    "[108800]Aye, for rotten flesh@you cannae whack it, man." \
    "[111560]The museum's pretty@interesting, I'm told." \
    "[113600]You'll like it." \
    "[114360]So why don't you go yourself?" \
    "[116160]One of them Egyptian lassies@there is a bit pissed@off like that she didn't" \
    "[119600]get immortality the@way she wanted it." \
    "[121980]And seeing as we've done better@than her in that department," \
    "[124920]I didn't care to imagine@what curse we could get@given any worse than what" \
    "[128480]we've got already like." \
    "[130520]You'll be fine though, pet." \
    "[132120]You die easily." \
    "[133980]Thanks." \
    "[135240]" \
    /* CUT6 */ , \
    "[14500]10-4 to 5, do you read me 10-5?" \
    "[18760]Tony, ye loon, I know you're there!" \
    "[20880]Woo-hoo!" \
    "[22660]Hello?" \
    "[24320]Hello?" \
    "[25420]What?" \
    "[26280]What do you want from me now?" \
    "[29000]Nothing that taxing." \
    "[30480]Are you alright?" \
    "[31540]Well, if you'd all stop,@I might be just fine." \
    "[35620]Just a hundred percent." \
    "[37500]Just..." \
    "[38800]" \
    "[39600]If you'd all stop, who@are you talking about?" \
    "[42240]All you. Hundreds of you." \
    "[44720]Talking and chattering@and breaking my brain up." \
    "[48620]" \
    "[49060]Well, I'm not quite sure@where you're coming from,@but I just want to know" \
    "[51920]about the Infada artifact." \
    "[53460]In the temple up there." \
    "[54280]There. Voodoo magic and all, huh?" \
    "[56920]I don't touch this stuff myself." \
    "[58560]It's not voodoo." \
    "[60240]Look, is there anyone@else here with you?" \
    "[62980]Yeah. Randy and Rory." \
    "[65020]Tch." \
    "[66180]Randy and Rory? Where?" \
    "[68220]What are you all doing here?" \
    "[69820]Well, they're staying put." \
    "[71880]In that temple." \
    "[73600]I told them not to." \
    "[75340]I warned them first." \
    "[77440]Not doing much now, I doubt,@under half a ton of mudslide." \
    "[81280]Me." \
    "[82780]I'm leaving." \
    "[84160]Next bus out, this jungle has@rooted enough rot into me." \
    "[88660]I'd offer the same advice@to you, but you don't seem@like the type to take it." \
    "[93780]To care if I said you're@gonna die in there." \
    "[97680]" \
    "[100320]Yeah, die!" \
    "[102180]" \
    /* CUT4 */ , \
    "[24820]Is well for you me fasting this day.@You make plenty good flesh pot." \
    "[31460]You forget. I might be@quite hungry myself." \
    "[34520]Famished, actually." \
    "[36420]" \
    "[37520]Why did your ancestors flee@from Antarctica so suddenly?" \
    "[41220]Koma-Koma, bad place." \
    "[44120]Plenty flesh. But for the price@of evil, mutilation, the sixth" \
    "[50320]leader, Mauki, was@born without a face." \
    "[54080]Terrible storms. Men afraid, run!" \
    "[57660]Set curse of Mauki" \
    "[58940]on the land. No one go there now." \
    "[61280]But you still worship it?" \
    "[63280]White fella later come here" \
    "[65260]with magic Koma-Koma stone." \
    "[67800]In a day, we" \
    "[69280]celebrate the death of him." \
    "[71620]The feast of Smythe." \
    "[73880]One of Darwin's sailors, poor fool." \
    "[77560]Where's the stone now?" \
    "[79400]" \
    "[87020]He lucky fella" \
    "[88360]that kill you." \
    "[90080]A 'plenty Mary' like you." \
    "[92320]I'll be sure to point@that out to him." \
    "[94880]" \
    /* CUT12 */ , \
    "" \
    /* CUT2 */ , \
    "[30200]Who are you working for?" \
    "[31720]What?" \
    "[32300]You heard me." \
    "[32900]I didn't, honest." \
    "[34000]What did you say?" \
    "[34740]I said, who employs you?" \
    "[36520]Ah!" \
    "[37800]Miss Sophia Leigh." \
    "[40540]" \
    "[44080]Who's she?" \
    "[45280]What does she do?" \
    "[46740]I dunno." \
    "[48560]Really, I don't." \
    "[50480]I just shoot people for her." \
    "[52740]A commendable work ethic, I guess." \
    "[55500]Yeah." \
    "[56540]I put my hours into it, as me father@did and his father did before." \
    "[60480]How old is this Miss Leigh?" \
    "[61920]I don't know. Late 20s?" \
    "[64240]Early 30s?" \
    "[65680]Right." \
    "[66740]Yeah. For some people, like@yourself, we get a special bonus." \
    "[71940]I'm flattered." \
    "[72740]I mean, I could even@be retiring from you." \
    "[76800]Then you might like@to mind the bell." \
    "[80640]" \
    "[83500]Happy retirement." \
    "[85240]" \
    /* CUT1 */ , \
    "[4480]Not interrupting, am I?" \
    "[6100]Not bleeding, are you?" \
    "[7580]Not about to use this@place as a dunny." \
    "[9860]No, and no." \
    "[11540]Good." \
    "[12680]Good, just don't want any@fly-carrying visitors in here." \
    "[15780]Right, I understand." \
    "[17620]What happened?" \
    "[18360]Woke up in the jungle with@one of those little blokes@snacking on my leg, didn't I?" \
    "[22240]A tribesman?" \
    "[23400]It isn't usual for them to eat@right off the bone like that." \
    "[25960]Well, it was dark and I never got@the bugger, so I can't be sure." \
    "[30120]Something spooky is in that jungle." \
    "[33020]" \
    "[33720]Our air carrier crashed@up in the mountains." \
    "[36560]Every night some of my men@would vanish without trace." \
    "[39820]Others fled in fear." \
    "[41940]Then this happened." \
    "[43640]I pulled the men down@ashore for safety." \
    "[46560]Only for us all to be@captured by this greedy mob." \
    "[49660]Some sort of sacrifice to their@god who lives up in the hills." \
    "[54280]Though it seems I've not@been invited to the barbie." \
    "[57700]Maybe you're the dessert." \
    "[59260]Ripe flesh can be a bit@of a delicacy around here." \
    "[61900]For real?" \
    "[63560]" \
    "[63900]Listen, we'd better@get you out of here." \
    "[65800]Do you know how the tribe@cross the swamp down there?" \
    "[67800]Which stones they tread on?" \
    "[69720]Yeah, but I'm staying put." \
    "[72320]With this wound, I'd be like@a fill-up station to every@diseased bug in the bush." \
    "[77760]I'd rather be the main@course of the real feast." \
    "[81560]Hey, if you see any of@my men alive in there," \
    "[84820]direct them to the@north shore, will you?" \
    "[86420]Away from here." \
    "[88420]Of course." \
    "[89980]" \
    /* CUT9 */ , \
    "" \
    /* CUT8 */ , \
    "[27860]Okay, see ya." \
    "[30080]" \
    /* CUT11 */ , \
    "[7900]Ah, Miss Croft. I take it@you're ready to sign on." \
    "[12100]To what?" \
    "[13280]Well, my books. You see,@with your lifestyle, you'd@be the perfect campaign" \
    "[17760]for my products." \
    "[19340]Just think, you wouldn't be needing@those unsightly weapons anymore." \
    "[23900]No, but I'll probably have@an unsightly face judging@by your past experiments." \
    "[27800]My what?" \
    "[28840]Oh yes, they're all still alive." \
    "[31200]Very much so, in fact." \
    "[32760]All I want is the artifact." \
    "[35040]" \
    "[35980]Right. In your next life." \
    "[38880]We'll see." \
    "[40460]" \
    /* CUT7 */ , \
    "[13700]You crazy geek freak." \
    "[15720]What kind of stunt is that to pull?" \
    "[18000]Let's take her in." \
    "[18980]She don't look much@like one of them." \
    "[20860]Maybe she's an@eco-terrorist or something." \
    "[22980]And they wear hot pants, huh?" \
    "[25520]" \
    /* INTRO FMV (Intr_Eng.rpl) */ , \
    "[61500]I've been yelling myself hoarse@on this radio every day." \
    "[65000]It's just the weather dumps on us@frequently here," \
    "[67800]and maybe my transmission@doesn't get through, I don't know." \
    "[70500]I can't understand one word@of what you say, Willard." \
    "[74000]It's all going swell, sir!" \
    "[81500]Get the bit up! Get it out!" \
    "[84500]" \
    "[88500]Turn it off! Off!" \
    "[90500]Hey! Switch it off!" \
    "[94500]" \
    "[107000]I think you better come@and check out site two." \
    "[110800]But what about this?" \
    "[112200]Blow through it." \
    "[115200]Find more meteorite?" \
    "[117000]Nah. Something a little@younger than that." \
    "[122500]Oh, no... Billy!" \
    "[125000]I don't want you to set@that explosive, do you hear me?" \
    "[127500]I do not want you to set@that explosive!" \
    "[130500]" \
    "[131500]Wretched pyros..." \
    "[134500]" \
    "[146200]This place has a busy history." \
    "[149800]" \
    /* SAIL FMV (Sail_Eng.rpl) */ , \
    "[4000]Hey!" \
    "[6000]" \
    "[10000]I don't want to be misrepresented@by that retarded researcher@you've just been with, uh..." \
    "[14800]Lara." \
    "[15800]I'm Dr. Willard. I'd come to converse@with Tony myself," \
    "[19000]but I saw you were doing a rather@more creditable job, I think." \
    "[22000]Indeed, I'm inspired.@I'd like to offer you other work." \
    "[25000]What? Shoot the breeze with@some of your other boys? No thanks." \
    "[28800]Fortunately, they were the only@lab rats we let loose into the field." \
    "[32800]No, my request is for three@other artifacts like this." \
    "[36500]The Infada tribe only had one@artifact of this type. It's unique." \
    "[40800]Anyway, what would your@interest in it be?" \
    "[43200]I'll show you." \
    "[45500]It's not from India,@rather an island near Antarctica." \
    "[49200]It is in fact meteorite rock that@has been fashioned and used by Polynesians" \
    "[53500]who were once settled there@many, many years ago." \
    "[56200]See that? That's unique.@An unknown material." \
    "[59800]So how did it end up here?" \
    "[61800]Formed from the planets,@sculpted by Polynesians,@distributed by goons." \
    "[67000]Our excavations and investigations@have led us to this:" \
    "[70000]A sailor's diary from Charles Darwin's@expedition on the HMS Beagle." \
    "[75200]August 14th, 1834." \
    "[78200]This voyage is getting too boring@for me to go on with this journal." \
    "[82000]Me adventures at sea@are an embarrassment." \
    "[85000]The only tales I'll have to tell@are hours of bird watching," \
    "[88800]picking and pressing flowers," \
    "[91000]following them blasphemous ideas@of the guv'nor, Darwin." \
    "[95800]But this don't even concern me now.@I just want food." \
    "[99800]Something more than@vegetable broth in me." \
    "[103000]Today, we five have made a pact." \
    "[105800]The only sampling we're gonna be@doing is for meat..." \
    "[109800]Pure, solid, blood-rich meat." \
    "[114000]" \
    "[125500]The snow's run out!@The tracks have gone!" \
    "[128000]Just keep going!@We're on its trail!" \
    "[131000]" \
    "[151500]There's something here!" \
    "[154000]" \
    "[157200]Look, another one!@What d'you reckon they're worth?" \
    "[161500]" \
    "[167500]Too late! There's only four.@None for you!" \
    "[172000]" \
    "[188000]Come on, come on! Hurry!" \
    "[191500]" \
    "[197000]Steven! Faster!@Come on, quick!" \
    "[203000]" \
    "[221500]Nobody better say nothing@about this to the guv'nor," \
    "[224500]else we'll be back having to hunt@down that creature for his samples." \
    "[228200]Paul fell down a crevasse, okay?" \
    "[230800]Okay, Steven. Amen." \
    "[234500]Steven was to be the only@survivor of the four." \
    "[237800]When he arrived back in London,@he superstitiously sold off his artifact," \
    "[242200]having seen his pals murdered@or killed with theirs." \
    "[245200]One here in India, one in the South@Pacific, and one in Nevada." \
    "[248800]The places where I'd like you to go." \
    "[251000]Sounds good to me." \
    "[253500]" \
    /* CRASH FMV (Crsh_Eng.rpl) */ , \
    "[10800]This is Hamlet to base.@Come in, base." \
    "[14200]Come in, base." \
    "[16200]Dead air, ma'am.@Gotta get down. This is too much." \
    "[21500]" \
    "[29500]Hold on back there!" \
    "[32000]" \
    "[46500]That was hairy." \
    "[50000]"

// TR2 item names (English, the other languages fall back to them)
#define STR_TR2_ITEMS \
    , "Guardhouse Key" \
    , "Boathouse Key" \
    , "Steel Key" \
    , "Iron Key" \
    , "Library Key" \
    , "Detonator Key" \
    , "Red Pass Card" \
    , "Yellow Pass Card" \
    , "Green Pass Card" \
    , "Blue Pass Card" \
    , "Rest Room Key" \
    , "Cabin Key" \
    , "Theatre Key" \
    , "Stern Key" \
    , "Storage Key" \
    , "Drawbridge Key" \
    , "Hut Key" \
    , "Strongroom Key" \
    , "Trapdoor Key" \
    , "Rooftops Key" \
    , "Main Hall Key" \
    , "Main Chamber Key" \
    , "Gun Cupboard Key" \
    , "Gong Hammer" \
    , "Relay Box" \
    , "Circuit Board" \
    , "Machine Chip" \
    , "Circuit Breaker" \
    , "The Seraph" \
    , "Prayer Wheels" \
    , "Gemstones" \
    , "Tibetan Mask" \
    , "The Dragon Seal" \
    , "Mystic Plaque" \
    , "Dagger of Xian" \
    , "Talion"

// TR3 item names (English, the other languages fall back to them)
#define STR_TR3_ITEMS \
    , "Racetrack Key" \
    , "Indra Key" \
    , "Scimitar" \
    , "Key Of Ganesha" \
    , "Gate Key" \
    , "Serpent Stone" \
    , "Smuggler's Key" \
    , "Swamp Map" \
    , "Commander Bishop's Key" \
    , "Lt. Tuckerman's Key" \
    , "Flue Room Key" \
    , "Cathedral Key" \
    , "Old Penny" \
    , "Ticket" \
    , "Masonic Mallet" \
    , "Ornate Star" \
    , "Maintenance Key" \
    , "Solomon's Key" \
    , "Embalming Fluid" \
    , "Boiler Room Key" \
    , "Generator Access" \
    , "Detonator Switch" \
    , "Blue Security Pass" \
    , "Yellow Security Pass" \
    , "Keycard Type A" \
    , "Keycard Type B" \
    , "Tower Access Key" \
    , "Code Clearance Disk" \
    , "Hanger Access Key" \
    , "Launch Code Pass" \
    , "Crowbar" \
    , "Gate Control Key" \
    , "Lead Acid Battery" \
    , "Winch Starter" \
    , "Oceanic Mask" \
    , "Uli Key" \
    , "Vault Key" \
    , "Infada Stone" \
    , "Element 115" \
    , "Eye of Isis" \
    , "Ora Dagger" \
    , "Desert Eagle" \
    , "MP5" \
    , "Rocket Launcher" \
    , "Desert Eagle Clips" \
    , "MP5 Clips" \
    , "Rockets"

// TR2 level statistics (English, the other languages fall back to them)
#define STR_TR2_STATS \
    , "Time Taken" \
    , "Secrets Found" \
    , "%d of %d" \
    , "Kills" \
    , "Ammo Used" \
    , "Health Packs Used" \
    , "Distance Travelled"




#define LANG_PREFIXES "_EN", "_FR", "_DE", "_ES", "_IT", "_PL", "_PT", "_RU", "_JA", "_GR", "_FI", "_CZ", "_CN", "_HU", "_SV", "_KO"

#define STR_KEYS \
      "NONE", "LEFT", "RIGHT", "UP", "DOWN", "SPACE", "TAB", "ENTER", "ESCAPE", "SHIFT", "CTRL", "ALT" \
    , "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" \
    , "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M" \
    , "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z" \
    , "PAD0", "PAD1", "PAD2", "PAD3", "PAD4", "PAD5", "PAD6", "PAD7", "PAD8", "PAD9", "PAD+", "PAD-", "PADx", "PAD/", "PAD." \
    , "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12" \
    , "-", "+", "<", ">", "/", "\\", ",", ".", "$", ":", "'", "PGUP", "PGDN", "HOME", "END", "DEL", "INS", "BKSP" \
    , "NONE", "A", "B", "X", "Y", "L BUMPER", "R BUMPER", "SELECT", "START", "L STICK", "R STICK", "L TRIGGER", "R TRIGGER", "D-LEFT", "D-RIGHT", "D-UP", "D-DOWN"

#define STR_SCALE "25", "50", "75", "100"

static char helpText[1024];
const char *helpTextFormat =
    "Start - add second player or restore Lara@"
    "H - Show or hide this help@"
    "F - Show or hide FPS@"
    "F11 - Show or hide position and items@"
    "ALT and ENTER - Fullscreen@"
    "5 - Save Game@"
    "9 - Load Game@"
    "%s - Look@"
    "R - Slow motion@"
    "T - Fast motion@"
    "Roll - Up & Down@"
    "Step Left - Walk & Left@"
    "Step Right - Walk & Right@"
    "Out of water - Up & Action@"
    "Handstand - Up & Walk@"
    "Swan dive - Up & Walk & Jump@"
    "First Person View - Look & Action@"
    "DOZY on - Look & Duck & Action & Jump@"
    "DOZY off - Walk@"
    "Free Camera - hold L & R stick";
inline const char* getKeyName(InputKey key) {
    static const char* keyNames[] = {
        STR_KEYS  
    };
    if ((int)key >= 0 && (int)key < COUNT(keyNames))
        return keyNames[(int)key];
    return "UNKNOWN";
}

inline void updateHelpText() {
    InputKey lookKey = (InputKey)Core::settings.controls[0].keys[cLook].key;
    const char* keyName = getKeyName(lookKey);
    sprintf(helpText, helpTextFormat, keyName);
}

#include "lang/en.h"
#include "lang/fr.h"
#include "lang/de.h"
#include "lang/es.h"
#include "lang/it.h"
#include "lang/pl.h"
#include "lang/pt.h"
#include "lang/ru.h"
#include "lang/ja.h"
#include "lang/gr.h"
#include "lang/fi.h"
#include "lang/cz.h"
#include "lang/cn.h"
#include "lang/hu.h"
#include "lang/sv.h"
#include "lang/ko.h"

char **STR = NULL;

void ensureLanguage(int lang) {
    ASSERT(COUNT(STR_EN) == STR_MAX);
    ASSERT(COUNT(STR_FR) == STR_MAX);
    ASSERT(COUNT(STR_DE) == STR_MAX);
    ASSERT(COUNT(STR_ES) == STR_MAX);
    ASSERT(COUNT(STR_IT) == STR_MAX);
    ASSERT(COUNT(STR_PL) == STR_MAX);
    ASSERT(COUNT(STR_PT) == STR_MAX);
    ASSERT(COUNT(STR_RU) == STR_MAX);
    ASSERT(COUNT(STR_JA) == STR_MAX);
    ASSERT(COUNT(STR_GR) == STR_MAX);
    ASSERT(COUNT(STR_FI) == STR_MAX);
    ASSERT(COUNT(STR_CZ) == STR_MAX);
    ASSERT(COUNT(STR_CN) == STR_MAX);
    ASSERT(COUNT(STR_HU) == STR_MAX);
    ASSERT(COUNT(STR_SV) == STR_MAX);
    ASSERT(COUNT(STR_KO) == STR_MAX);

    lang += STR_LANG_EN;

    switch (lang) {
        case STR_LANG_FR : STR = (char**)STR_FR; break;
        case STR_LANG_DE : STR = (char**)STR_DE; break;
        case STR_LANG_ES : STR = (char**)STR_ES; break;
        case STR_LANG_IT : STR = (char**)STR_IT; break;
        case STR_LANG_PL : STR = (char**)STR_PL; break;
        case STR_LANG_PT : STR = (char**)STR_PT; break;
        case STR_LANG_RU : STR = (char**)STR_RU; break;
        case STR_LANG_JA : STR = (char**)STR_JA; break;
        case STR_LANG_GR : STR = (char**)STR_GR; break;
        case STR_LANG_FI : STR = (char**)STR_FI; break;
        case STR_LANG_CZ : STR = (char**)STR_CZ; break;
        case STR_LANG_CN : STR = (char**)STR_CN; break;
        case STR_LANG_HU : STR = (char**)STR_HU; break;
        case STR_LANG_SV : STR = (char**)STR_SV; break;
        case STR_LANG_KO : STR = (char**)STR_KO; break;
        default          : STR = (char**)STR_EN; break;
    }
}

#endif
