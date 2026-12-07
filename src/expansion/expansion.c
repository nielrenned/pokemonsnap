#include "common.h"
#include "more_funcs/more_funcs.h"
#include "app_level/app_level.h"
#include "photo_check/photo_check.h"
#include "camera_check/camera_check.h"
#include "sys/render.h"
#include "PR/os_flash.h"
#include "apdata.h"
#include "window/window.h"
#include "oaks_lab/oaks_lab.h"

// Page that the AP block lives at in FLASH: right after the main save.
#define AP_FLASH_PAGE ((s32) ((sizeof(UnkBigBoy) + 0x7F) / 0x80))

// exp_canUse bit indexes
#define POKEMON_FOOD    0
#define PESTER_BALL     1
#define POKE_FLUTE      2
#define DASH_ENGINE     3
#define SIGN_DETECTOR   4
#define L_TO_STOP       5
#define TECHNIQUE_SCORE 6
#define MULTIPLE_SCORE  7
#define MULTIPLE_WO_TECHNIQUE 8

// run events
#define EVENT_POKEMON_FOOD            0
#define EVENT_POKE_FLUTE              1
#define EVENT_PESTER_BALL             2
#define EVENT_DASH_ENGINE_ACTIVATED   3
#define EVENT_DASH_ENGINE_DEACTIVATED 4

// dialog flag bits
#define DIALOG_RAINBOW_CLOUD 0x0001
#define DIALOG_24_000        0x0002
#define DIALOG_72_500        0x0004
#define DIALOG_130_000       0x0008
#define DIALOG_COUNT_6       0x0010
#define DIALOG_COUNT_22      0x0020
#define DIALOG_COUNT_40      0x0040
#define DIALOG_CREDITS       0x0080


/*********************************
 ** Duplicated type definitions ** 
 *********************************/
typedef struct FnBundle {
    /* 0x00 */ u16 unk00;
    /* 0x04 */ void (*fnPrivUpdate)(void);
    /* 0x08 */ void (*fnUpdate)(struct FnBundle*);
    /* 0x0C */ void (*fnPrivDraw)(void);
    /* 0x10 */ void (*fnDraw)(struct FnBundle*);
} FnBundle;

enum IconSpriteIds {
    ICON_ID_APPLE = 0,
    ICON_ID_PESTER_BALL = 1,
    ICON_ID_FLUTE = 2,
    ICON_ID_ZOOM = 3,
    ICON_ID_DASH = 4,
    ICON_ID_DASH_ZOOMED = 5,
    ICON_ID_TAKE_PHOTO = 6,
    ICON_ID_ZOOM_OFF = 7
};

enum PauseOptions {
    PAUSE_OPTION_CONTINUE = 0,
    PAUSE_OPTION_QUIT = 1,
    PAUSE_OPTION_RETRY = 2
};

typedef struct SpriteDefStruct {
    /* 0x00 */ u32 x;
    /* 0x04 */ u32 y;
    /* 0x08 */ s32 shownWhenZoomedIn;
    /* 0x0C */ s32 moveOutDirection;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ Sprite* spriteDef;
} SpriteDefStruct;

typedef struct SpriteStruct {
    /* 0x00 */ u32 x;
    /* 0x04 */ u32 y;
    /* 0x08 */ SObj* spriteObj;
    /* 0x0C */ char unused[12];
} SpriteStruct;

extern struct {
    /* 0x0 */ u8 stickX;
    /* 0x1 */ u8 stickY;
    /* 0x2 */ u16 buttons;
    /* 0x4 */ s32 unk_04;
} D_800BEDF0;

/**********************
 ** Extern functions ** 
 **********************/
extern void (*gtlUpdateInputFunc)(void);
extern s32 gtlCheckExitMainLoop(void);

extern void Icons_FinishZoomIn(GObj* arg0);
extern void Icons_MoveIcon(s32 id, s32 offset);
extern void Icons_UpdateDashEngineIcon(GObj*);
extern void Icons_UpdateDefault(GObj*);
extern void omEndProcess(GObjProcess* proc);
extern void score_CalculateScore(ScoreData*, PhotoData*, s32);
extern void UILayout_CreateButtons(UIButton*);
extern s32 UIElement_GetWidth(UIElement*);
extern void func_800AAED0(s32); // Oak's Lab Dialog Flag Setter
extern void func_800BF1F0_5C090(void); // create fresh save
extern void func_800E1FEC_8A780C(s32 stage);
extern void func_800E5298_8AAAB8(void); // Oak's Lab "found a split in the path" dispatcher
extern void (*EndLevelCb)(s32);

extern s32 photocheck_oaksMark(Photo* photo); // The photo scoring UI routine
extern s32 func_8009BB4C(s32); // Pokemon ID -> save slot
extern s32 func_8009BC68(void);
extern s32 func_800AA28C(s32, s32);
extern s32 func_800BFC5C_5CAFC(void); // Rank
extern s32 func_800C0290_5D130(void);
extern s32 func_800E3264_8A8A84(void*, s32*);
extern s32 func_800E3774_8A8F94(void);

extern f32 func_8009BDDC(s16, s8);
extern f32 score_Interpolate(f32 value, f32 xmin, f32 xmax, f32 ymin, f32 ymax);
extern void score_AddSamePkmnBonus(ScoreData* score, PhotoData* photo, s32 idx, s32 thisPokemon);
extern s32 makePhoto(GObj* pokemonObj);

/**********************
 ** Extern variables ** 
 **********************/
extern UnkBigBoy* D_800C21B0_5F050;
extern OSMesgQueue D_800E17A8_7E648; // flash message queue
extern s32 IsInputDisabled;
extern s32 ThrowItemTimeout;
extern s32 PressPokeFluteTimeout;
extern s32 LastItemId;
extern Vec3f PlayerVelocity;
extern s8 IsDashEngineAvailable;
extern s32 D_800E1500_7E3A0;
extern s32 D_80206B50_9CC370;
extern s32 D_801F3E28_9A3898;

extern UnkStruct800BEDF8 D_800BEDF8[4];
extern UnkStruct800BEDF8* D_800BEE98;
extern s32 D_800AF3A0;
extern s32 D_800AF3B8;
extern u64 D_800AF3B0;

extern u8 Icons_IsZoomedIn;
extern s32 Icons_TotalMoveOutFrameCounter;
extern s32 Icons_MoveOutCounter[8];
extern SpriteStruct Icons_IconObjects[];
extern SpriteDefStruct Icons_IconDefs[8];
extern SObj* Icons_ButtonIcons[];
extern SObj* Icons_ButtonIconsCopy[];
extern s32 D_80388204_528614[];
extern GObj* Icons_MainObject;
extern u32 D_8038821C_52862C;
extern s32 D_803AF8BC_54FCCC;
extern s32 Icons_MoveOutCounter[8];
extern u8 Icons_ItemFlags;
extern u32 ProgressFlags;
extern s8 IsAxisYInverted;

extern UIButton* D_80195CEC_95B50C[];
extern UIElement* D_802290E0_9D8B50;

// While set, every course is selectable regardless of its courseX flag
// (testing default-on). Clear once an external grantor drives the course flags.
static UIButton sCourseButtons[12];

extern UNK_TYPE D_80388F58_529368;
extern UNK_TYPE D_803890B8_5294C8;
extern UNK_TYPE D_80389218_529628;
extern UNK_TYPE D_8038A034_52A444[];
extern SObj* D_803B0A14_550E24;
extern SObj* D_803B0A18_550E28;
extern SObj* D_803B0A1C_550E2C;

// Camera check
extern PhotoData D_800B0598[60];
extern Unk803A6C18* func_8037452C_847CDC(PhotoData* arg0);
extern UIElement* D_camera_check_80249910;

extern s32 IsCartStopped;

extern u16 gContInputCurrentButtons;

extern u8 IsPaused;
extern u8 PauseButtonPressTimeout;
extern u8 PauseCurrentSelection;
extern s32 Pause_StickReleased;

extern SObj* Pause_QuitCourse;
extern SObj* Pause_QuitCourseSelected;
extern SObj* Pause_Continue;
extern SObj* Pause_ContinueSelected;
extern SObj* Pause_Retry;
extern SObj* Pause_RetrySelected;

extern s32 photo_PokemonIndexes[12];

extern s16 D_800AE744[64];
extern s16 D_800AE6E4[4][12];

extern u16 score_PokemonCount;
extern s16 score_PoseBonuses[164];
extern s16 score_SpecialBonuses[14];
extern s32 score_PixelCountUnobstructed[12];
extern s32 score_PixelCountUnobstructedInCenter[12];
extern s32 score_ApproxTotalPixelCount[12];
extern s32 score_PixelCountInCenter[12];

// Client interface block (defined in iface.c, pinned at 0x80400000).
extern u32 gExpansionMagic;
extern s32 gMaxFilm;
extern s32 gCanUseOverride;
extern u32 gCanUseMask;
extern u32 gCanUsePerLevelMask[7];
extern s32 gCourseOverride;
extern u32 gCourseUnlockMask;
extern u32 gDialogRequestFlags;
extern u32 gDialogPlayedFlags;
extern u32 gCameraInversionRequest;
extern u32 gCameraInversionApplied;

extern u32 gPokemonPicCount;
extern u32 gSignPicCount;
extern u32 gReportCount;
extern u32 gReportScore;

extern u32 gPokemonPicGoal;
extern u32 gSignPicGoal;
extern u32 gReportCountGoal;
extern u32 gReportScoreGoal;

extern s32 gRestoreSlot;
extern u32 gRestoreScore;
extern PhotoData gRestoreData;

// For tracking photos
extern u32 runFrameStart;
extern u32 runEventCount;
extern ApRunEvent runEvents[256];

extern ApRawPhotoScore rawPhotoScores[61];
extern u32 photoRollCount;
extern u32 photosWritten;

// Internal globals

// Which rawPhotoScores entry exp_CalculateScore writes to. Only points at a real
// roll entry while exp_processPhoto is scoring that photo
s32 rollIndex = 60;
u8 exp_snappedPoses[60];

bool saveLoaded = false;

void exp_checkReportRestore(void);

/*************************
 ** Expansion functions ** 
 *************************/

// Actually runs every single frame
void exp_gtlUpdate(FnBundle* self) {
    if (saveLoaded) {
        exp_checkReportRestore();
    }
    gtlUpdateInputFunc();
    self->fnPrivUpdate();
    if (gtlCheckExitMainLoop()) {
        ohDeleteAllObjects();
    }
}

// Generic no-op replacement (skips Oak's first-visit intro speech). The lab's
// dispatcher still consumes the one-shot event bit, so it just doesn't display.
void exp_noop(void) {
}

s32 exp_canUse(s32 bit, s32 savedBit) {
    s32 levelId;
    levelId = getLevelId();
    if (0 <= levelId && levelId < 7 && ((gCanUsePerLevelMask[levelId] >> bit) & 1)) {
        return true;
    }

    return gCanUseOverride || ((gCanUseMask >> bit) & 1) || savedBit;
}

void expansion_init(void) {
    gExpansionMagic = 0x4F4B4159;
}

void exp_createFreshSave(void) {
    D_800C21B0_5F050->data.invertedY = 1; // Set the default camera movement to Normal
    D_800C21B0_5F050->data.unk_64_08 = 1; // Skip the pokemon report dialog (and enable the report)
    D_800C21B0_5F050->data.unk_64_09 = 1; // Skip the pokemon album dialog (and enable the album)
    func_800BF1F0_5C090();
    saveLoaded = true;
}

// Returns max rank (6) so the course-select text lookup indexes the full
// course list D_80195CEC_95B50C[6], making every shown course's text resolve.
s32 exp_rank6(void) {
    return 6;
}

// Drives the dash engine's availability (icon + R-trigger boost) off canUse,
// via the single checkPlayerFlag(DASH) call in initUI that builds ProgressFlags.
s32 exp_dashAvailable(void) {
    return exp_canUse(DASH_ENGINE, D_800C21B0_5F050->data.canUseDashEngine);
}

s32 exp_hasSignDetector(void) {
    return exp_canUse(SIGN_DETECTOR, D_800C21B0_5F050->data.canUseSignDetector);
}

// Replaces the func_800BF864_5C704() (Pokedex count) call in initUI that gates
// the in-course tutorial: marks the tutorial finished (persisted) and returns a
// count >= 4 so IsTutorialEnabled is forced false.
s32 exp_tutorialDone(void) {
    D_800C21B0_5F050->data.hasFinishedTutorial = 1;
    return 4;
}

void recordRunEvent(int itemId) {
    ApRunEvent *runEvent = &runEvents[runEventCount];
    if (runEventCount == 256) return;
    runEventCount += 1;

    runEvent->frame = (gtlDrawnFrameCounter - runFrameStart);
    runEvent->type = itemId;
}

void exp_handleItemButtonsPress(GObj* obj) {
    // This runs every frame while in-course, so we'll add the check for the items here
    s32 apple  = exp_canUse(POKEMON_FOOD, D_800C21B0_5F050->data.canUseApple);
    s32 pester = exp_canUse(PESTER_BALL, D_800C21B0_5F050->data.canUsePesterBall);
    s32 flute  = exp_canUse(POKE_FLUTE, D_800C21B0_5F050->data.canUseFlute);

    // Check for camera inversion YAML option, in case it needs to be applied
    // AND with 0x02 to check that the client did actually write to this field
    if (gCameraInversionRequest & 0x02) {
        u32 cameraInversionValue = (gCameraInversionRequest & 0x01);
        if (cameraInversionValue) {
            ProgressFlags |= PF_INVERTED_Y;
        } else {
            ProgressFlags &= ~PF_INVERTED_Y;
        }
        D_800C21B0_5F050->data.invertedY = cameraInversionValue;
        IsAxisYInverted = cameraInversionValue;
        gCameraInversionRequest = cameraInversionValue | 0x04;
    }

    // We need to update IsDashEngineAvailable here. Otherwise, the icons do
    // appear, but the dash engine is unusable. Idk why there are two different
    // checks in the main code for "can the player use the dash engine?"
    IsDashEngineAvailable = exp_dashAvailable();

    if (!Icons_IsZoomedIn && D_803AF8BC_54FCCC <= 0) {
        if (apple && Icons_IconObjects[ICON_ID_APPLE].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[ICON_ID_APPLE].spriteObj->sprite, SP_HIDDEN);
        }
        if (pester && Icons_IconObjects[ICON_ID_PESTER_BALL].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[ICON_ID_PESTER_BALL].spriteObj->sprite, SP_HIDDEN);
        }
        if (flute && Icons_IconObjects[ICON_ID_FLUTE].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[ICON_ID_FLUTE].spriteObj->sprite, SP_HIDDEN);
        }

        if (IsDashEngineAvailable && Icons_IconObjects[ICON_ID_DASH].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[ICON_ID_DASH].spriteObj->sprite, SP_HIDDEN);
        }
    }

    if (Icons_IsZoomedIn && D_803AF8BC_54FCCC >= 8) {
        if (IsDashEngineAvailable && Icons_IconObjects[ICON_ID_DASH_ZOOMED].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[ICON_ID_DASH_ZOOMED].spriteObj->sprite, SP_HIDDEN);
        }
    }
    

    if (!IsInputDisabled) {
        if ((gContInputPressedButtons & L_TRIG) && exp_canUse(L_TO_STOP, D_800C21B0_5F050->data.canUseLToStop)) {
            IsCartStopped = !IsCartStopped;
        }

        if ((gContInputPressedButtons & D_CBUTTONS) &&
            exp_canUse(POKE_FLUTE, D_800C21B0_5F050->data.canUseFlute) && PressPokeFluteTimeout == 0) {
            LastItemId = ITEM_ID_POKEFLUTE;
            recordRunEvent(EVENT_POKE_FLUTE);
            PressPokeFluteTimeout = 45;
            Icons_ProcessButtonPress(ITEM_ID_POKEFLUTE);
            Items_PlayPokeFlute();
        } else if (ThrowItemTimeout == 0) {
            if ((gContInputPressedButtons & B_BUTTON) &&
                exp_canUse(PESTER_BALL, D_800C21B0_5F050->data.canUsePesterBall)) {
                LastItemId = ITEM_ID_PESTER_BALL;
                ThrowItemTimeout = 45;
                recordRunEvent(EVENT_PESTER_BALL);
                Items_SpawnPesterBall(&gMainCamera->viewMtx.lookAt.eye, &PlayerVelocity);
                Icons_ProcessButtonPress(ITEM_ID_PESTER_BALL);
                Items_StopPokeFlute();
                Icons_ProcessButtonPress(-1);
                PressPokeFluteTimeout = 0;
            } else if ((gContInputPressedButtons & A_BUTTON) &&
                       exp_canUse(POKEMON_FOOD, D_800C21B0_5F050->data.canUseApple)) {
                LastItemId = ITEM_ID_APPLE;
                recordRunEvent(EVENT_POKEMON_FOOD);
                ThrowItemTimeout = 45;
                Items_SpawnApple(&gMainCamera->viewMtx.lookAt.eye, &PlayerVelocity);
                Icons_ProcessButtonPress(ITEM_ID_APPLE);
                Items_StopPokeFlute();
                Icons_ProcessButtonPress(-1);
                PressPokeFluteTimeout = 0;
            }
        }
        if ((gContInputPressedButtons & R_TRIG) && exp_dashAvailable()) {
            recordRunEvent(EVENT_DASH_ENGINE_ACTIVATED);
        }
        if ((gContInputReleasedButtons & R_TRIG) && exp_dashAvailable()) {
            recordRunEvent(EVENT_DASH_ENGINE_DEACTIVATED);
        }
    }
    if (ThrowItemTimeout > 0) {
        ThrowItemTimeout--;
    }
    if (PressPokeFluteTimeout > 0) {
        PressPokeFluteTimeout--;
    }
}

s32 exp_filmGetRemaining(void) {
    return gMaxFilm - func_8009BC68();
}

s32 exp_filmUpdateCounter(void) {
    s32 ones, tens, hundreds;
    s32 value = gMaxFilm - func_8009BC68();

    ones = value % 10;
    tens = (value % 100) / 10;
    hundreds = value / 100;

    D_80388F58_529368 = D_8038A034_52A444[ones];

    if (hundreds == 0) {
        if (tens == 0) {
            spSetAttribute(&D_803B0A18_550E28->sprite, SP_HIDDEN);
        } else {
            D_803890B8_5294C8 = D_8038A034_52A444[tens];
            spClearAttribute(&D_803B0A18_550E28->sprite, SP_HIDDEN);
        }
        spSetAttribute(&D_803B0A1C_550E2C->sprite, SP_HIDDEN);
    } else {
        D_803890B8_5294C8 = D_8038A034_52A444[tens];
        spClearAttribute(&D_803B0A18_550E28->sprite, SP_HIDDEN);
        D_80389218_529628 = D_8038A034_52A444[hundreds];
        spClearAttribute(&D_803B0A1C_550E2C->sprite, SP_HIDDEN);
    }

    if (value == 10) {
        spColor(&D_803B0A14_550E24->sprite, 255, 0, 0, 255);
        spColor(&D_803B0A18_550E28->sprite, 255, 0, 0, 255);
    }

    return value;
}

// Replaces Icons_Init to enable all the item icons on level start.
// This way, when an item is received mid-level, trying to show or
// animate its icon doesn't crash the game.
// Also is used as "started level" hook
void exp_Icons_Init(void) {
    GObj* gobj;
    s32 i;
    u32 progressFlags;
    SpriteStruct* spr;
    SpriteDefStruct* sprDef;
    s32 apple  = exp_canUse(POKEMON_FOOD, D_800C21B0_5F050->data.canUseApple);
    s32 pester = exp_canUse(PESTER_BALL, D_800C21B0_5F050->data.canUsePesterBall);
    s32 flute  = exp_canUse(POKE_FLUTE, D_800C21B0_5F050->data.canUseFlute);

    runFrameStart = gtlDrawnFrameCounter;
    runEventCount = 0;

    progressFlags = getProgressFlags();
    Icons_ItemFlags = PF_HAS_APPLE | PF_HAS_PESTER_BALL | PF_HAS_FLUTE;
    D_8038821C_52862C = 0;
    Icons_NumItemsAvailable = 3;

    if (Icons_NumItemsAvailable > 0) {
        LastItemId = D_80388204_528614[D_8038821C_52862C];
    } else {
        LastItemId = -1;
    }
    gobj = omAddGObj(26, Icons_UpdateDefault, 0, 0x80000000);
    omLinkGObjDL(gobj, &renDrawSprite, 1, 0x80000000, -1);
    Icons_MainObject = gobj;

    // Create all the icons and set the items/dash engine to hidden by default.
    // Then every frame, we'll unhide them if the player receives the item.
    spr = &Icons_IconObjects[ICON_ID_ZOOM];
    sprDef = &Icons_IconDefs[ICON_ID_ZOOM];
    spr->spriteObj = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);

    spr = &Icons_IconObjects[ICON_ID_DASH];
    sprDef = &Icons_IconDefs[ICON_ID_DASH];
    spr->spriteObj = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    if (!exp_dashAvailable()) spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);

    spr = &Icons_IconObjects[ICON_ID_DASH_ZOOMED];
    sprDef = &Icons_IconDefs[ICON_ID_DASH_ZOOMED];
    spr->spriteObj = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);

    spr = &Icons_IconObjects[ICON_ID_TAKE_PHOTO];
    sprDef = &Icons_IconDefs[ICON_ID_TAKE_PHOTO];
    spr->spriteObj = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);
    
    if (progressFlags & PF_ZOOM_SWITCH) {
        spr = &Icons_IconObjects[ICON_ID_ZOOM_OFF];
        sprDef = &Icons_IconDefs[ICON_ID_ZOOM_OFF];
        spr->spriteObj = omGObjAddSprite(gobj, sprDef->spriteDef);
        spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
        SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
        spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);
    }

    spr = &Icons_IconObjects[ICON_ID_FLUTE];
    sprDef = &Icons_IconDefs[ICON_ID_FLUTE];
    spr->spriteObj = Icons_ButtonIcons[ICON_ID_FLUTE] = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    if (!flute) spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);

    spr = &Icons_IconObjects[ICON_ID_APPLE];
    sprDef = &Icons_IconDefs[ICON_ID_APPLE];
    spr->spriteObj = Icons_ButtonIcons[ICON_ID_APPLE] = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    if (!apple) spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);

    spr = &Icons_IconObjects[ICON_ID_PESTER_BALL];
    sprDef = &Icons_IconDefs[ICON_ID_PESTER_BALL];
    spr->spriteObj = Icons_ButtonIcons[ICON_ID_PESTER_BALL] = omGObjAddSprite(gobj, sprDef->spriteDef);
    spMove(&spr->spriteObj->sprite, sprDef->x, sprDef->y);
    SET_SPRITE_POS_PTR(spr, sprDef->x, sprDef->y);
    if (!pester) spSetAttribute(&spr->spriteObj->sprite, SP_HIDDEN);

    Icons_ButtonIconsCopy[0] = Icons_ButtonIcons[0];
    Icons_ButtonIconsCopy[1] = Icons_ButtonIcons[1];
    Icons_ButtonIconsCopy[2] = Icons_ButtonIcons[2];

    omCreateProcess(gobj, Icons_UpdateDashEngineIcon, 1, 1);

    for (i = 0; i < ARRAY_COUNT(Icons_MoveOutCounter); i++) {
        Icons_MoveOutCounter[i] = 0;
    }
}

void exp_Icons_FinishZoomIn(GObj* arg0) {
    s32 i;
    s32 isMoving;

    for (i = 0; i < ARRAY_COUNT(Icons_IconDefs); i++) {
        // Since the icons are always initialized, we need to skip re-enabling
        // any icons that we don't have the AP items for.
        if (i == ICON_ID_DASH_ZOOMED && !exp_dashAvailable()) {
            continue;
        }
        if (Icons_IconDefs[i].shownWhenZoomedIn && Icons_IconObjects[i].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[i].spriteObj->sprite, SP_HIDDEN);
        }
    }

    while (true) {
        isMoving = false;
        if (!Icons_IsZoomedIn) {
            break;
        }

        for (i = 0; i < ARRAY_COUNT(Icons_IconDefs); i++) {
            if (Icons_IconDefs[i].shownWhenZoomedIn && Icons_IconObjects[i].spriteObj != NULL) {
                if (Icons_IconDefs[i].unk_10 <= D_803AF8BC_54FCCC) {
                    if (Icons_MoveOutCounter[i] < 8) {
                        isMoving = true;
                        Icons_MoveOutCounter[i]++;
                        Icons_MoveIcon(i, -6);
                    }
                } else {
                    isMoving = true;
                }
            }
        }

        if (isMoving) {
            if (D_803AF8BC_54FCCC < 8) {
                D_803AF8BC_54FCCC++;
            }
            ohWait(1);
            continue;
        }
        break;
    }
    omEndProcess(NULL);
}

void exp_Icons_FinishZoomOut(GObj* arg0) {
    s32 i;
    s32 isMoving;
    
    s32 apple  = exp_canUse(POKEMON_FOOD, D_800C21B0_5F050->data.canUseApple);
    s32 pester = exp_canUse(PESTER_BALL, D_800C21B0_5F050->data.canUsePesterBall);
    s32 flute  = exp_canUse(POKE_FLUTE, D_800C21B0_5F050->data.canUseFlute);
    s32 dash   = exp_dashAvailable();

    for (i = 0; i < ARRAY_COUNT(Icons_IconDefs); i++) {
        // Since the icons are always initialized, we need to skip re-enabling
        // any icons that we don't have the AP items for.
        if (
            (i == ICON_ID_APPLE && !apple) ||
            (i == ICON_ID_PESTER_BALL && !pester) || 
            (i == ICON_ID_FLUTE && !flute) ||
            (i == ICON_ID_DASH && !dash)
        ) {
            continue;
        }
        if (!Icons_IconDefs[i].shownWhenZoomedIn && Icons_IconObjects[i].spriteObj != NULL) {
            spClearAttribute(&Icons_IconObjects[i].spriteObj->sprite, SP_HIDDEN);
        }
    }

    while (true) {
        isMoving = false;
        if (Icons_IsZoomedIn == true) {
            break;
        }

        for (i = 0; i < ARRAY_COUNT(Icons_IconDefs); i++) {
            if (!Icons_IconDefs[i].shownWhenZoomedIn && Icons_IconObjects[i].spriteObj != NULL) {
                if (Icons_IconDefs[i].unk_10 <= 8 - Icons_TotalMoveOutFrameCounter) {
                    if (Icons_MoveOutCounter[i] > 0) {
                        isMoving = true;
                        Icons_MoveOutCounter[i]--;
                        Icons_MoveIcon(i, -6);
                    }
                } else {
                    isMoving = true;
                }
            }
        }

        if (isMoving) {
            if (Icons_TotalMoveOutFrameCounter > 0) {
                Icons_TotalMoveOutFrameCounter--;
            }
            ohWait(1);
            continue;
        }
        break;
    }
    omEndProcess(NULL);
}

// Rank-up awards set the "unlocked" flags only; actual item usability is driven
// by the AP canUse mask. Each tier checks its own flag so a higher-tier item
// doesn't lock out the lower tiers.
void exp_awardItems(s32 score) {
    if (score >= 130000 && func_800BFC5C_5CAFC() >= 5 && checkPlayerFlag(PFID_HAS_FLUTE) == 0) {
        setPlayerFlag(PFID_HAS_FLUTE, 1);
    } else if (score >= 72500 && func_800BFC5C_5CAFC() >= 3 && checkPlayerFlag(PFID_HAS_PESTER_BALL) == 0) {
        setPlayerFlag(PFID_HAS_PESTER_BALL, 1);
    } else if (score >= 24000 && func_800BFC5C_5CAFC() > 0 && checkPlayerFlag(PFID_HAS_APPLE) == 0) {
        setPlayerFlag(PFID_HAS_APPLE, 1);
    }
}

// The report eval shows a second Oak textbox telling the player how many more
// photos until the next course unlocks (ranks 4/2/0). Courses are AP items now,
// so that hint is meaningless: redirect those three text prints here to flag the
// box for skipping (and print nothing, avoiding a one-frame flash of the text).
static s32 sSkipOakReportBox = 0;
void exp_skipOakBox(void) {
    sSkipOakReportBox = 1;
}

// Wraps the shared textbox wait at the end of the report eval: skip it (no box,
// no input wait) when the selected message was a suppressed next-course hint.
s32 exp_oakReportWait(void* elem, s32 flag) {
    if (sSkipOakReportBox) {
        sSkipOakReportBox = 0;
        return 0;
    }
    return func_80374F30_8486E0(elem, flag);
}

#pragma GLOBAL_ASM("src/expansion/award_detour.s")

static s32 exp_courseUnlocked(s32 level) {
    s32 saved;
    switch (level) {
        case 0: saved = D_800C21B0_5F050->data.courseBeach; break;
        case 1: saved = D_800C21B0_5F050->data.courseTunnel; break;
        case 2: saved = D_800C21B0_5F050->data.courseVolcano; break;
        case 3: saved = D_800C21B0_5F050->data.courseCave; break;
        case 4: saved = D_800C21B0_5F050->data.courseRiver; break;
        case 5: saved = D_800C21B0_5F050->data.courseValley; break;
        case 6: saved = D_800C21B0_5F050->data.courseRainbow; break;
        default: saved = 0; break;
    }
    return ((gCourseUnlockMask >> level) & 1) || saved;
}

// Replaces UILayout_CreateButtons at the lab course-select sites. Builds the
// button list from the full (rank-6) course list, keeping each course button
// (ids 6..12) only if its flag is set (or override) and all non-course buttons.
void exp_CreateCourseButtons(UIButton* rankList) {
    UIButton* src = D_80195CEC_95B50C[6];
    s32 n = 0;
    s32 i;

    // Clear every slot: the cursor navigation indexes this array mod 8 and only
    // skips BUTTON_NONE, so stale entries past the list would be navigable.
    for (i = 0; i < 12; i++) {
        sCourseButtons[i].id = 35 /* BUTTON_NONE */;
        sCourseButtons[i].text = NULL;
    }

    while (src->id != 35 /* BUTTON_NONE */) {
        s32 keep = 1;
        if (src->id >= 6 && src->id <= 12) {
            keep = gCourseOverride || exp_courseUnlocked(src->id - 6);
        }
        if (keep) {
            sCourseButtons[n] = *src;
            n++;
        }
        src++;
    }
    UILayout_CreateButtons(sCourseButtons);
}

// The course-select menu seeds/stores the cursor as a level number, but the
// filtered list is compacted, so level != list index. Map a level to its index
// in the compacted list (0 if that course isn't present).
static s32 exp_levelToIndex(s32 level) {
    s32 targetId = level + 6;
    s32 i;
    for (i = 0; sCourseButtons[i].id != 35 /* BUTTON_NONE */; i++) {
        if (sCourseButtons[i].id == targetId) {
            return i;
        }
    }
    return 0;
}

// The level icon is normally determined by the index of the button.
// But since we're enabling buttons in a weird order, we have to
// change the logic for selecting the image. 
void exp_setLevelIcon(s32 index) {
    s32 level = -1;
    if ((0 <= index && index < 12) && 
        (6 <= sCourseButtons[index].id && sCourseButtons[index].id <= 12)) 
    {
        // Then we're hovering over a course button, not a back button,
        // so we can set the icon to match the course.
        level = sCourseButtons[index].id - 6;
    }

    // Otherwise we'll set it to -1, which is interpreted as "no icon"
    func_800E1FEC_8A780C(level);
}

// Wraps the initial cursor placement: convert the seeded level to its index.
void exp_courseCursorInit(void* arg0, s32* cursor) {
    *cursor = exp_levelToIndex(*cursor);
    func_800E3264_8A8A84(arg0, cursor);
}

// Wraps the focus update in the course-confirmation loop, which drives the
// cursor straight from the stored level. Navigate by compacted index, then sync
// the level back so the confirmed/returned course stays correct.
void exp_courseConfirmFocus(void* input, s32* level) {
    s32 idx = exp_levelToIndex(*level);
    func_800E3264_8A8A84(input, &idx);
    if (sCourseButtons[idx].id >= 6 && sCourseButtons[idx].id <= 12) {
        *level = sCourseButtons[idx].id - 6;
    }
}

static u32 exp_apChecksum(void) {
    u32 sum = 0;
    u8* p = (u8*) gApData.speciesScores;
    s32 i;
    for (i = 0; i < (s32) sizeof(gApData.speciesScores); i++) {
        sum += p[i];
    }
    return sum;
}

// Read the AP block from FLASH (page-aligned, no overrun since sizeof is a multiple of 0x80).
static void exp_apFlashRead(void) {
    OSIoMesg mb;
    u8* ram = (u8*) &gApData;
    s32 page = AP_FLASH_PAGE;
    s32 size = sizeof(gApData);

    while (size > 0) {
        osInvalDCache(ram, 0x80);
        osFlashReadArray(&mb, 0, page, ram, 1, &D_800E17A8_7E648);
        osRecvMesg(&D_800E17A8_7E648, NULL, 1);
        ram += 0x80;
        page++;
        size -= 0x80;
    }
}

// Write the AP block to FLASH. Must be called right after the main save: the
// main write erases sector 7 (which also covers these spare pages), so they are
// already blank here and we must NOT erase again (that would wipe the main save).
static void exp_apFlashWrite(void) {
    OSIoMesg mb;
    u8* ram = (u8*) &gApData;
    s32 page = AP_FLASH_PAGE;
    s32 size = sizeof(gApData);

    while (size > 0) {
        osWritebackDCache(ram, 0x80);
        osFlashWriteBuffer(&mb, 0, ram, &D_800E17A8_7E648);
        osRecvMesg(&D_800E17A8_7E648, NULL, 1);
        osFlashWriteArray(page);
        ram += 0x80;
        page++;
        size -= 0x80;
    }
}

void exp_apLoad(void) {
    exp_apFlashRead();
    if (gApData.magic != AP_MAGIC || gApData.checksum != exp_apChecksum()) {
        u8* p = (u8*) &gApData;
        s32 i;
        for (i = 0; i < (s32) sizeof(gApData); i++) {
            p[i] = 0;
        }
    }
}

void exp_apSave(void) {
    gApData.magic = AP_MAGIC;
    gApData.checksum = exp_apChecksum();
    exp_apFlashWrite();
}

// Wraps the main-save flash write (func_800C09C0): on success, also persist AP.
s32 exp_saveMain(uintptr_t addr, s32 size) {
    s32 ret = func_800C09C0_5D860(addr, size);
    if (ret == 0) {
        exp_apSave();
    }
    return ret;
}

// Wraps the main-save flash read (func_800C06A8): also load+validate AP.
s32 exp_loadMain(uintptr_t addr, s32 size) {
    func_800C06A8_5D548(addr, size);
    exp_apLoad();
    saveLoaded = true;
    return 0;
}

static s16 max(s16 a, s16 b) {
    return (a > b ? a : b);
}

static s32 getSpeciesSlot(s32 pokemonID, s32 levelID) {
    s32 slot = func_8009BB4C(pokemonID);

    // Some Pokemon are in multiple levels. So we need to store the wonderful
    // and multiple flags separately. We'll use the lookup table slot for the 
    // first course, but hardcode the rest. This isn't super maintainable.
    switch (pokemonID) {
    case PokemonID_BULBASAUR: switch(levelID) {
        case SCENE_RIVER: return slot;
        case SCENE_CAVE:  return 63;
        default:          return slot;
    }

    case PokemonID_MAGIKARP: switch(levelID) {
        case SCENE_BEACH:   return slot;
        case SCENE_TUNNEL:  return 64;
        case SCENE_VOLCANO: return 65;
        case SCENE_RIVER:   return 66;
        case SCENE_CAVE:    return 67;
        case SCENE_VALLEY:  return 68;
        default:            return slot;
    };

    case PokemonID_PIKACHU: switch(levelID) {
        case SCENE_BEACH:  return slot;
        case SCENE_TUNNEL: return 69;
        case SCENE_RIVER:  return 70;
        case SCENE_CAVE:   return 71;
        default:           return slot;
    };

    case PokemonID_ZUBAT: switch(levelID) {
        case SCENE_TUNNEL: return slot;
        case SCENE_CAVE:   return 72;
        default:           return slot;
    };

    default: return slot;
    }
}

// Wraps photocheck_oaksMark: after the photo scoring UI runs, 
// we record each species' best bonus values into the AP block.
//   Index 0: Special Score (e.g. 1000 for Surfing Pikachu)
//   Index 1: Pose Score
//   Index 2: Most recent pose ID
//   Index 3: Size Score
//   Index 4: Technique Score (0 = Normal, 1 = Wonderful)
//   Index 5: Same Pokemon Score
//   Index 6: Bit field containing special pose IDs
//   Index 7: Total score
//     Special Pose IDs range from 1 to 12 (inclusive)  
//     and are mapped to bits 0 to 11 of index 5
//       1: Surfing Pikachu      7: Gust-Using Pidgey
//       2: Pikachu on a Ball    8: Jigglypuff on Stage
//       3: Balloon Pikachu      9: Graveler's Group Dance
//       4: Speed Pikachu       10: Rare Pokemon Mew
//       5: Pikachu on a Stump  11: Fighting Magmar
//       6: Flying Pikachu      12: Jigglypuff Trio on Stage
s32 exp_registerPhoto(Photo* photo) {
    s32 ret, levelID, slot;

    // Run the UI first so that we don't spoil the results
    ret = photocheck_oaksMark(photo);

    levelID = photo->unk_0->levelID;

    if (!(photo->pkmnID < PokemonID_1004)) {
        // This is a photo of a pokemon sign. We can just mark the level.
        gApData.signsFound[levelID] = 1;
        return ret;
    }

    slot = getSpeciesSlot(photo->pkmnID, photo->unk_0->levelID);

    if (0 <= slot && slot < ARRAY_COUNT(gApData.speciesScores)) {
        ApSpeciesScore* score = &gApData.speciesScores[slot];
        
        // We'll update everything as a way to keep track of what types
        // of photos we've taken, along with total score.
        // Eventually this could be reduced to bit flags, if needed.
        score->specialScore  = max(score->specialScore, photo->specialBonus);
        score->poseScore     = max(score->poseScore, photo->posePts);
        score->lastPoseId    = photo->poseID;
        score->sizeScore     = max(score->sizeScore, photo->proximityScore);
        score->isWellFramed |= photo->isWellFramed;
        score->samePkmnBonus = max(score->samePkmnBonus, photo->samePkmnBonus);
        score->totalScore    = max(score->totalScore, photo->totalScore);
        
        if (photo->specialID > 0) {
            score->specialPoseFlags |= (1 << (photo->specialID - 1));
        }
    }

    return ret;
}

bool exp_dialogShouldPlay(u32 dialog_flag) {
    return ((gDialogRequestFlags & dialog_flag) != 0) && ((gDialogPlayedFlags & dialog_flag) == 0);
}

void exp_markDialogPlayed(u32 dialog_flag) {
    gDialogPlayedFlags |= dialog_flag;
}

// Wraps the single func_800E5298_8AAAB8() call inside func_800E2C0C_8A842C,
// right before Oak's Lab's "found a split in the path" dispatcher runs.
void exp_labPreDialogHook(void) {
    setLevelId(-1);
    if (exp_dialogShouldPlay(DIALOG_RAINBOW_CLOUD)) {
        func_800AAED0(0x400); // Set the flag to run the "you found all six sign pics dialog"
    }
    if (exp_dialogShouldPlay(DIALOG_24_000)) {
        func_800AAED0(0x80); // Set the flag to run the 24k dialog (Pokemon Food)
    }
    if (exp_dialogShouldPlay(DIALOG_72_500)) {
        func_800AAED0(0x100); // Set the flag to run the 72.5k dialog (Pester Ball)
    }
    if (exp_dialogShouldPlay(DIALOG_130_000)) {
        func_800AAED0(0x200); // Set the flag to run the 130k dialog (PokeFlute)
    }

    if (exp_dialogShouldPlay(DIALOG_COUNT_6) || exp_dialogShouldPlay(DIALOG_COUNT_22) || exp_dialogShouldPlay(DIALOG_COUNT_40)) {
        D_80206B50_9CC370 = 0;
        func_800AAED0(0x400); // Set the flag to run the course-unlock dialog
    }

    // clear the vanilla credits flags
    if (func_800AAEE8(0x40000 | 0x80000)) {
        // re-set the normal Oak dialog flag
        func_800AAED0(0x20);
    }
    func_800AAEE8(0x40); // clear 63 pokemon credits flag
    if (exp_dialogShouldPlay(DIALOG_CREDITS)) {
        func_800AAED0(0x40); // set the 63 pokemon credits flag
        exp_markDialogPlayed(DIALOG_CREDITS);
    }

    func_800E5298_8AAAB8();
}

// Hooks the function call that runs the "You found all pokemon sign pics" dialog.
// We should return 6 if we want the sign pics dialog to run, and 0 otherwise.
s32 exp_runSignPicDialog(void) {
    if (exp_dialogShouldPlay(DIALOG_RAINBOW_CLOUD)) {
        exp_markDialogPlayed(DIALOG_RAINBOW_CLOUD);
        return 6;
    }
    return 0;
}

s32 exp_skipSplitPathDialog(void) {
    return 0;
}

void exp_itemDialog(s32 arg0) {
    char* apple_dialog[] = {
        "\\t\\1Your PKMN Report score\nsurpassed 24,000!",
        "\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };
    char* pester_dialog[] = {
        "\\t\\1Your PKMN Report score\nsurpassed 72,500!",
        "\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };
    char* flute_dialog[] = {
        "\\t\\1Your PKMN Report score\nsurpassed 130,000!",
        "\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };

    UIElement* text_box;
    text_box = func_800E1B40_8A7360();

    switch (arg0) {
        case 0:
            func_800E4578_8A9D98(text_box, apple_dialog, 0, true);
            exp_markDialogPlayed(DIALOG_24_000);
            break;
        case 1:
            func_800E4578_8A9D98(text_box, pester_dialog, 0, true);
            exp_markDialogPlayed(DIALOG_72_500);
            break;
        case 2:
            func_800E4578_8A9D98(text_box, flute_dialog, 0, true);
            exp_markDialogPlayed(DIALOG_130_000);
            break;
    }

    auPlaySound(0x4D);
    func_800E1D68_8A7588(0);
}

void exp_oaksLabCourseUnlockDialog(void) {
    char* pokemon_dialog_6[] = {
        "\\t\\1You snapped 6 Pokεmon!\n\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };

    char* pokemon_dialog_22[] = {
        "\\t\\1You snapped 22 Pokεmon!\n\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };

    char* pokemon_dialog_40[] = {
        "\\t\\1You snapped 40 Pokεmon!\n\\w\\M\\7Take this \\hARCHIPELAGO ITEM\\p.",
        0x00000000,
    };

    UIElement* text_box;
    text_box = func_800E1B40_8A7360();

    if (exp_dialogShouldPlay(DIALOG_COUNT_6)) {
        func_800E4578_8A9D98(text_box, pokemon_dialog_6, 0, true);
        exp_markDialogPlayed(DIALOG_COUNT_6);

        auPlaySound(0x4D);
        func_800E1D68_8A7588(0);
    }

    if (exp_dialogShouldPlay(DIALOG_COUNT_22)) {
        func_800E4578_8A9D98(text_box, pokemon_dialog_22, 0, true);
        exp_markDialogPlayed(DIALOG_COUNT_22);

        auPlaySound(0x4D);
        func_800E1D68_8A7588(0);
    } 

    if (exp_dialogShouldPlay(DIALOG_COUNT_40)) {
        func_800E4578_8A9D98(text_box, pokemon_dialog_40, 0, true);
        exp_markDialogPlayed(DIALOG_COUNT_40);

        auPlaySound(0x4D);
        func_800E1D68_8A7588(0);
    }
}

// Skips the "new course" unlock animation by replacing the 
// function and not running the animation code.
// This is also where we could grant the 'X pokemon photographed' rewards.
void exp_skipUnlockAnimation(void) {
    UIElement* button;
    s32 buttonIndex;
    s32 newRank;

    button = func_800E1B40_8A7360();
    UIElement_SetFont(button, 12);
    UIText_SetShadowOffset(1);
    UIText_SetSpacing(-1, 3);

    // We still need to update various flags, but we'll skip the animation
    newRank = func_800C0290_5D130();
    if (func_800BFC5C_5CAFC() < newRank) {
        func_800BFC70_5CB10(newRank);
        buttonIndex = newRank + 6;
        UILayout_ShowButton(true, buttonIndex);
        UILayout_SetButtonScale(1.0f, buttonIndex);
        UIElement_Draw(button);
    }
}

void exp_secretExitTaken(GObj* obj) {
    s32 levelID = getLevelId();
    gApData.secretExits |= (1 << levelID);

    EndLevelCb(END_LEVEL_REASON_SECRET_EXIT);
    omEndProcess(NULL);
}

// Replace the apple bitmap in Oak's Lab with the Archipelago icon
u8 icon_archipelago_logo[] = {
#include "icon_archipelago_logo.png.bin.c"
};

Bitmap D_80141F38_907758[] = {
    { 42, 44, 0, 0, icon_archipelago_logo, 42, 0 },
};

// Hooking this lets us add d-pad input in most menus,
// except the pause menu, annoyingly.
UnkStruct800BEDF8* exp_stickCheck(s32 arg0) {
    UnkStruct800BEDF8* ptr;
    ControllerInput* contInput;
    u32 buttons;
    s32 i;

    if (arg0 < 0 || arg0 > 3) {
        return &D_800BEDF8[0];
    }

    if (D_800AF3A0) {
        return &D_800BEDF8[arg0];
    }

    ptr = D_800BEDF8;
    for (i = 0; i < 4; ptr++, i++) {
        contInput = &gContInput[i];

        if (D_800AF3B8 == 1 && i == 0) {
            contInput->stickX = D_800BEDF0.stickX;
            contInput->stickY = D_800BEDF0.stickY;
            contInput->buttons = D_800BEDF0.buttons;
        }

        ptr->stickX = (f32) contInput->stickX / 80.0;
        ptr->stickY = (f32) contInput->stickY / 80.0;
        ptr->unk_10 = 0.0f;

        if (ptr->stickX > 1.0) {
            ptr->stickX = 1.0f;
        } else if (ptr->stickX < -1.0) {
            ptr->stickX = -1.0f;
        }
        if (ptr->stickY > 1.0) {
            ptr->stickY = 1.0f;
        } else if (ptr->stickY < -1.0) {
            ptr->stickY = -1.0f;
        }

        buttons = contInput->buttons;
        if (ptr->stickX > 0.3) {
            buttons |= STICK_SLOW_RIGHT;
        } else if (ptr->stickX < -0.3) {
            buttons |= STICK_SLOW_LEFT;
        }
        if (ptr->stickY > 0.3) {
            buttons |= STICK_SLOW_UP;
        } else if (ptr->stickY < -0.3) {
            buttons |= STICK_SLOW_DOWN;
        }
        if (ptr->stickX > 0.7) {
            buttons |= STICK_RIGHT;
        } else if (ptr->stickX < -0.7) {
            buttons |= STICK_LEFT;
        }
        if (ptr->stickY > 0.7) {
            buttons |= STICK_UP;
        } else if (ptr->stickY < -0.7) {
            buttons |= STICK_DOWN;
        }

        // Accept d-pad as directional input as well
        if (contInput->buttons & U_JPAD) buttons |= (STICK_SLOW_UP    | STICK_UP);
        if (contInput->buttons & D_JPAD) buttons |= (STICK_SLOW_DOWN  | STICK_DOWN);
        if (contInput->buttons & L_JPAD) buttons |= (STICK_SLOW_LEFT  | STICK_LEFT);
        if (contInput->buttons & R_JPAD) buttons |= (STICK_SLOW_RIGHT | STICK_RIGHT);

        ptr->currentButtons = func_800AA28C(buttons, i);
        ptr->pressedButtons = ptr->notPressedButtons & ptr->currentButtons;
        ptr->releasedButtons = ~(ptr->notPressedButtons | ptr->currentButtons);
        ptr->notPressedButtons = ~(ptr->currentButtons);
        // ptr->unk_00 = D_800AF3B0;
        D_800AF3A0 = true;
    }

    D_800BEE98 = ptr;
    // D_800AF3B0++;
    return &D_800BEDF8[arg0];
}

void exp_Pause_UpdateSelection(GObj* obj) {
    s32 stickY = gContInputStickY;

    if (gContInputCurrentButtons & U_JPAD)      stickY = 80;
    else if (gContInputCurrentButtons & D_JPAD) stickY = -80;

    if (PauseButtonPressTimeout > 0) {
        Pause_StickReleased = false;
    } else if (ABS(stickY) > 20 && Pause_StickReleased) {
        Pause_StickReleased = false;
        if (stickY > 0) {
            if (PauseCurrentSelection > 0) {
                PauseCurrentSelection--;
                auPlaySound(SOUND_ID_65);
            }
        } else {
            if (PauseCurrentSelection < 2) {
                PauseCurrentSelection++;
                auPlaySound(SOUND_ID_65);
            }
        }

        switch (PauseCurrentSelection) {
            case PAUSE_OPTION_CONTINUE:
                spSetAttribute(&Pause_QuitCourseSelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_QuitCourse->sprite, SP_HIDDEN);

                spClearAttribute(&Pause_ContinueSelected->sprite, SP_HIDDEN);
                spSetAttribute(&Pause_Continue->sprite, SP_HIDDEN);

                spSetAttribute(&Pause_RetrySelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_Retry->sprite, SP_HIDDEN);
                break;
            case PAUSE_OPTION_QUIT:
                spClearAttribute(&Pause_QuitCourseSelected->sprite, SP_HIDDEN);
                spSetAttribute(&Pause_QuitCourse->sprite, SP_HIDDEN);

                spSetAttribute(&Pause_ContinueSelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_Continue->sprite, SP_HIDDEN);

                spSetAttribute(&Pause_RetrySelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_Retry->sprite, SP_HIDDEN);
                break;
            case PAUSE_OPTION_RETRY:
                spSetAttribute(&Pause_QuitCourseSelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_QuitCourse->sprite, SP_HIDDEN);

                spSetAttribute(&Pause_ContinueSelected->sprite, SP_HIDDEN);
                spClearAttribute(&Pause_Continue->sprite, SP_HIDDEN);

                spClearAttribute(&Pause_RetrySelected->sprite, SP_HIDDEN);
                spSetAttribute(&Pause_Retry->sprite, SP_HIDDEN);
                break;
        }
        Pause_StickReleased += 0; // required to match
    } else if (ABS(stickY) < 5) {
        Pause_StickReleased = true;
    }
    if (!IsPaused) {
        omEndProcess(NULL);
    }
}

void exp_CalculateScore(ScoreData* score, PhotoData* photo, s32 id) {
    s32 pkmnID;
    s32 visiblePixels;
    f32 visiblePixelScore;
    f32 visiblePart;
    s32 i;
    s32 specialID;
    f32 f22;
    s32 tmp2;
    s32 idx;
    s32 tmp4;
    s32 roundedSizeScore;
    s32 poseID;
    f32 sizeScore;
    f32 tmp7;
    f32 tmp8;
    ApRawPhotoScore* rawScore;

    if (!(0 <= rollIndex && rollIndex < 60)) rollIndex = 60;
    rawScore = &rawPhotoScores[rollIndex];

    score->totalScore = 0;

    idx = photo_PokemonIndexes[id];
    pkmnID = photo->pokemons[idx].pokemonID;
    if (pkmnID == PokemonID_603) {
        score->pokemonInFocus = PokemonID_SHELLDER;
    } else {
        score->pokemonInFocus = pkmnID;
    }

    if (func_8009BDDC(photo->pokemons[idx].pokemonID, photo->pokemons[idx].unk_00_13) < 0.0f) {
        score->pokemonInFocus = PokemonID_500;
        return;
    }

    // Need to add 1 because slot IDs are 1-indexed so that 0 == no pokemon
    rawScore->speciesSlotId = getSpeciesSlot(score->pokemonInFocus, photo->levelID) + 1;

    specialID = photo->pokemons[idx].specialID;
    if (specialID > 0) {
        score->specialID = specialID;
        score->specialBonus = score_SpecialBonuses[specialID];
        score->totalScore += score->specialBonus;

        rawScore->specialPoseId = specialID;
        rawScore->totalScore += score->specialBonus;
    }

    visiblePixels = score_PixelCountUnobstructed[id];
    if (visiblePixels > 768) {
        visiblePixels = 768;
    }
    if (visiblePixels < 4) {
        return;
    }

    visiblePixelScore = score_Interpolate(visiblePixels, 4.0f, 768.0f, 0.2f, 1.0f);
    score->proximityScore = ((u16) ((visiblePixelScore * 1000.0f + 5.0f) / 10.0f)) * 10;

    if (visiblePixels < 4 || score_ApproxTotalPixelCount[id] <= 0) {
        return;
    }

    visiblePart = (f32) score_PixelCountUnobstructed[id] / (f32) score_ApproxTotalPixelCount[id];
    if (visiblePart > 1.0) {
        visiblePart = 1.0f;
    }

    score->completenessScore = visiblePart * 10000.0f + 0.5f;
    tmp8 = score->proximityScore;
    visiblePart = score->completenessScore / 10000.f;
    sizeScore = visiblePart * tmp8;
    roundedSizeScore = ((u16) ((sizeScore + 5.0f) / 10.0f)) * 10;
    score->totalScore += roundedSizeScore;

    rawScore->sizeScore = roundedSizeScore;
    rawScore->totalScore += roundedSizeScore;

    if (visiblePixelScore < 0.245f || visiblePart < 0.6f) {
        return;
    }

    poseID = photo->pokemons[idx].poseID;
    score->poseID = poseID;
    rawScore->poseId = poseID;
    if (poseID > 0) {
        score->posePts = score_PoseBonuses[poseID];
        score->totalScore += score->posePts;
    } else {
        f22 = photo->pokemons[idx].yaw - atan2f(photo->unk_08.x - photo->unk_14.x, photo->unk_08.z - photo->unk_14.z);
        while (f22 > PI) {
            f22 -= TAU;
        }
        while (f22 < -PI) {
            f22 += TAU;
        }
        if (f22 < 0.0f) {
            f22 = -f22;
        }

        tmp4 = D_800AE744[func_8009BB4C(pkmnID)];
        tmp2 = f22 * 180.0f / PI / 15.0f;
        score->posePts = D_800AE6E4[tmp4][tmp2];
        score->totalScore += score->posePts;
    }

    rawScore->poseScore = score->posePts;
    rawScore->totalScore += score->posePts;

    if (score->posePts < 200) {
        return;
    }

    if (score_PixelCountInCenter[id] != 0) {
        rawScore->goodTechnique = 1;
        rawScore->totalScore *= 2;

        if (exp_canUse(TECHNIQUE_SCORE, 0)) {
            score->isWellFramed = true;
            score->totalScore *= 2;
        }
    }

    // Calculate the same pokemon bonus, then decide whether or not to keep it
    for (i = 0; i < id; i++)                      score_AddSamePkmnBonus(score, photo, i, pkmnID);
    for (i = id + 1; i < score_PokemonCount; i++) score_AddSamePkmnBonus(score, photo, i, pkmnID);

    rawScore->multipleScore = score->samePkmnBonus;
    rawScore->totalScore += score->samePkmnBonus;

    if (!(exp_canUse(MULTIPLE_SCORE, 0) && (score->isWellFramed || exp_canUse(MULTIPLE_WO_TECHNIQUE, 0)))) {
        score->totalScore -= score->samePkmnBonus;
        score->samePkmnBonus = 0;
        score->samePkmnNumber = 0;
    }
}

void exp_photocheck_skipGoodTechniqueChastising(UIElement* el, char* str) {
    // If we can't get good technique yet, don't complain about it
    if (!exp_canUse(TECHNIQUE_SCORE, 0)) return;
    UIElement_PrintText(el, str);
}

s32 exp_photocheck_autoPressA(UIElement* arg0, s32 arg1) {
    return A_BUTTON;
}

s32 exp_makePhoto(GObj* pokemonObj) {
    s32 index = func_8009BC68();          // gPhotoCount before the call = the slot makePhoto writes
    rawPhotoScores[index].frame = (gtlDrawnFrameCounter - runFrameStart);
    return makePhoto(pokemonObj);
}

Unk803A6C18* exp_processPhoto(PhotoData* photoData) {
    Unk803A6C18* ret;

    rollIndex = photoData - D_800B0598;
    if (0 <= rollIndex && rollIndex < 60) {
        ApRawPhotoScore* rawScore = &rawPhotoScores[rollIndex];
        rawScore->totalScore = rawScore->sizeScore = rawScore->poseScore = rawScore->multipleScore = 0;
        rawScore->specialPoseId = rawScore->poseId = rawScore->goodTechnique = 0;
        rawScore->speciesSlotId = 0;
        rawScore->levelId = photoData->levelID;
    }

    ret = func_8037452C_847CDC(photoData);
    if (ret != NULL && 0 <= rollIndex && rollIndex < 60) {
        if (ret->score.pokemonInFocus > 0) exp_snappedPoses[rollIndex] = ret->score.poseID;
        else                               exp_snappedPoses[rollIndex] = 0;
    }
    if (rollIndex == func_8009BC68() - 1) {
        // The client logs the roll when this is nonzero, then writes 0 back.
        photosWritten = rollIndex + 1;
        photoRollCount += 1;
    }

    // Any scoring after this (Oak's grading, the report, the album) goes to the scratch entry
    rollIndex = 60;
    return ret;
}

char* exp_PhotoComments[] = {
    "ERROR",
    "Screeching",
    "Fighting",
    "Happy",
    "Relaxed",
    "Neighing",
    "Embers!",
    "Embers!",
    "Shining",
    "Shining",
    "Leaping!",
    "Eating",
    "Dragonite!",
    "Thunder!",
    "Happy",
    "Looks Happy",
    "Happy",
    "Jolly Dance",
    "Beautiful",
    "Powerful",
    "Showed Face",
    "Scary!",
    "Furious!",
    "Astonished",
    "Dancing",
    "Shame...",
    "Singing",
    "Rolling",
    "Exploded",
    "Blast",
    "Fainted",
    "Pester'd",
    "Angry",
    "Surprised",
    "Happy!",
    "Going Under",
    "Barely see",
    "Going Under",
    "Amaz jump",
    "Good jump",
    "Jumping",
    "Falling",
    "Falling",
    "Fell",
    "In the Sky",
    "Blasted",
    "Pester'd",
    "Pester'd",
    "WhataSplsh",
    "Splashed",
    "Good Splash",
    "Splashing",
    "Nice jump",
    "Jumping",
    "WhataJump",
    "Dizzy",
    "Fainted",
    "Waking",
    "Jumping In",
    "Pester'd",
    "Pester'd",
    "Pester'd",
    "Popping Up",
    "Going Under",
    "Jolly",
    "Stumbled",
    "Stumbled",
    "Stumbled",
    "Popping Up",
    "Going Under",
    "Happy",
    "Good Splash",
    "Splashing",
    "WhataSplsh",
    "Pester'd",
    "Pester'd",
    "Pester'd",
    "Withdrawin'",
    "In Its Shell",
    "Coming Out",
    "Happy!",
    "Looks Happy",
    "Looks Jolly",
    "Sure is Jolly",
    "Fun Dance",
    "Rockin'!",
    "Waking",
    "Caught",
    "Snapping",
    "Fishing",
    "Nice jump",
    "Jumped",
    "WhataJump",
    "Falling",
    "Unique",
    "Submerge",
    "Pester'd",
    "Pester'd",
    "Pester'd",
    "Happy Face",
    "Wonderful",
    "Shocked",
    "WhataFlame",
    "Unstable",
    "Hmm...",
    "Pester'd",
    "Happy",
    "Dizzy",
    "Unstable",
    "Funny",
    "So Funny!",
    "Looks Hot",
    "Falling",
    "Fainted",
    "Woken Up",
    "Roaring",
    "Pester'd",
    "Pester'd",
    "Pester'd",
    "Looks Happy",
    "ERROR",
    "ERROR",
    "Looks Jolly",
    "Hit 'em!",
    "Fainted",
    "Waking Up",
    "Angry",
    "Interesting",
    "Funny",
    "Fainted",
    "Pester'd",
    "Dancing",
    "For Sure!",
    "Jolly Dance",
    "Zaps Me",
    "Lively",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "ERROR",
    "PIKA!",
    "ERROR",
    "ERROR",
    "ERROR",
    "Facing...",
    "Facing...",
    "Well done",
    "Spinning",
    "Perfect!",
    "Yummy",
    "WeirdDance",
    "Fishing...",
    "Bite!",
    "Popping Up",
    "Barely See",
    "Popping Up",
    "Funny",
    "Getting Up",
    "Scratching",
    0x00000000,
};

void exp_drawPhotoInfo(UnkIndigoHalibut* item) {
    s32 rollIndex;
    u8 pose;
    char text[32];

    func_camera_check_801DE288(item);
    UIElement_FillRect(D_camera_check_80249910, 0, 88, 83, 106, 0, 0, 0, 0);
    if (item == NULL) return;

    rollIndex = item->unk_00 - D_800B0598; // unk_00 points into the PhotoData array
    pose = exp_snappedPoses[rollIndex];
    if (pose == 0) return;

    UIText_SetShadowOffset(1);
    UIText_SetSpacing(-1, 3);
    UIElement_SetFont(D_camera_check_80249910, FONT_8);
    
    UIElement_SetTextPos(D_camera_check_80249910, 0, 88);
    UIElement_PrintText(D_camera_check_80249910, "Pose");

    sprintf(text, "%s", exp_PhotoComments[pose]);
    UIElement_SetTextPos(D_camera_check_80249910, 45 - UIText_GetStringWidth(text), 98);
    UIElement_PrintText(D_camera_check_80249910, text);
}

void exp_sprintScoreWithComma(char* buffer, u32 score) {
    u32 thousands = score / 1000;
    u32 units = score % 1000;
    if (thousands > 0) {
        if (units < 10)        sprintf(buffer, "%d,00%d", thousands, units);
        else if (units < 100)  sprintf(buffer, "%d,0%d",  thousands, units);
        else                   sprintf(buffer, "%d,%d",   thousands, units);
    }
    else {
        sprintf(buffer, "%d", units);
    }
}

s32 exp_PKMNReportOverview(void) {
    s32 i;
    s32 sp80;
    UnkStruct800BEDF8* temp_v0_2;
    s32 sp78;
    s32 spaceLeft;
    s32 temp_v0;
    s32 numPics;
    s32 uiWidth;
    char sp4C[32];
    char buf1[8];
    char buf2[8];

    sp78 = -1;
    sp80 = 0;
    temp_v0 = func_800E510C_8AA92C();
    if (temp_v0 != 0) {
        sp80 = temp_v0;
    }
    UILayout_CreateButtons(func_800E3230_8A8A50());
    if (func_800E3774_8A8F94() == 0) {
        UILayout_DisableButton(1, 3);
    }
    FocusMark_SetTargetSize(0x3E, 0xD);
    ohWait(1);
    while (func_800A7460() != 0) {
        ohWait(1);
    }
    func_800E3264_8A8A84(NULL, &sp80);
    FocusMark_Show(true);

    while (true) {
        temp_v0_2 = func_800AA38C(0);
        func_800E3264_8A8A84(temp_v0_2, &sp80);
        if (temp_v0_2->pressedButtons & A_BUTTON) {
            auPlaySound(SOUND_ID_66);

            switch (D_80206B44_9CC364[sp80].id) {
                case 1:
                    return 1;
                case 2:
                    D_80195894_95B0B4 = 0xE;
                    return 4;
                case 3:
                    if (func_800E3774_8A8F94() != 0) {
                        D_80195894_95B0B4 = 0xC;
                        return 4;
                    }
                    break;
                case 4:
                    return 3;
            }
        }

        if (sp78 != sp80) {
            sp78 = sp80;
            UIElement_Draw(func_800E1B40_8A7360());
            UIElement_SetTextPos(func_800E1B40_8A7360(), 0, 0);
            UIText_SetShadowOffset(1);
            UIText_SetSpacing(-1, 3);

            switch (D_80206B44_9CC364[sp80].id) {

                case 3:
                    for (numPics = 0, i = 0; i < 60; i++) {
                        if (getAlbumPhoto(i) != NULL) {
                            numPics++;
                        }
                    }

                    if (numPics != 0) {
                        if (numPics == 1) {
                            UIElement_PrintText(func_800E1B40_8A7360(), "Saved Picture");
                        } else {
                            UIElement_PrintText(func_800E1B40_8A7360(), "Saved Pictures");
                        }
                        UIElement_SetTextPos(func_800E1B40_8A7360(), 124, 0);
                        if (numPics == 1) {
                            sprintf(sp4C, "\\i%2d\\g picture", numPics);
                        } else {
                            sprintf(sp4C, "\\i%2d\\g pictures", numPics);
                        }
                        UIElement_PrintText(func_800E1B40_8A7360(), sp4C);
                        UIElement_SetTextPos(func_800E1B40_8A7360(), 0, 16);
                        UIElement_PrintText(func_800E1B40_8A7360(), "Space left for");
                        UIElement_SetTextPos(func_800E1B40_8A7360(), 124, 16);
                        spaceLeft = 60 - numPics;
                        if (spaceLeft == 1) {
                            sprintf(sp4C, "\\i%2d\\g picture", spaceLeft);
                        } else {
                            sprintf(sp4C, "\\i%2d\\g pictures", spaceLeft);
                        }
                        UIElement_PrintText(func_800E1B40_8A7360(), sp4C);
                    } else {
                        UIElement_PrintText(func_800E1B40_8A7360(), "Use the \"\\hAlbum Mark\\p \\u\" in\nthe Camera Check mode to\nsave pictures in your Album.");
                    }
                    break;
                case 2:
                    uiWidth = UIElement_GetWidth(func_800E1B40_8A7360());

                    UIElement_SetFont(func_800E1B40_8A7360(), FONT_8);

                    // AP item stats
                    UIElement_SetTextPos(func_800E1B40_8A7360(), uiWidth - UIText_GetStringWidth("No. of Pics Found") - 1, 0);
                    UIElement_PrintText(func_800E1B40_8A7360(), "No. of Pics Found");

                    sprintf(sp4C, "%d/%d Pkmn", gPokemonPicCount, gPokemonPicGoal);
                    UIElement_SetTextPos(func_800E1B40_8A7360(), uiWidth - UIText_GetStringWidth(sp4C) - 1, 16);
                    UIElement_PrintText(func_800E1B40_8A7360(), sp4C);

                    sprintf(sp4C, "%d/%d Signs", gSignPicCount, gSignPicGoal);
                    UIElement_SetTextPos(func_800E1B40_8A7360(), uiWidth - UIText_GetStringWidth(sp4C) - 1, 32);
                    UIElement_PrintText(func_800E1B40_8A7360(), sp4C);

                    // PKMN Report stats
                    UIElement_SetTextPos(func_800E1B40_8A7360(), 0, 0);
                    UIElement_PrintText(func_800E1B40_8A7360(), "PKMN Report");

                    sprintf(sp4C, "%d/%d Snapped", gReportCount, gReportCountGoal);
                    UIElement_SetTextPos(func_800E1B40_8A7360(), 0, 16);
                    UIElement_PrintText(func_800E1B40_8A7360(), sp4C);

                    exp_sprintScoreWithComma(buf1, gReportScore);
                    exp_sprintScoreWithComma(buf2, gReportScoreGoal);
                    sprintf(sp4C, "%s/%s Score", buf1, buf2);
                    UIElement_SetTextPos(func_800E1B40_8A7360(), 0, 32);
                    UIElement_PrintText(func_800E1B40_8A7360(), sp4C);

                    UIElement_SetFont(func_800E1B40_8A7360(), FONT_12);
                    break;
                default:
                    UIElement_PrintText(func_800E1B40_8A7360(), UILayout_GetButtonText(func_800E3230_8A8A50(), D_80206B44_9CC364[sp80].id));
                    break;
            }
        }
        ohWait(1);
    }
}

void exp_PKMNReportDetailText(UIElement* ui, s32 snappedPokemonCount, s32 snappedSignCount, s32 savedReportScore) {
    s32 uiWidth;
    char string[24];
    char buf1[8];
    char buf2[8];

    UIElement_Draw(ui);
    uiWidth = UIElement_GetWidth(ui);

    // Save data
    UIElement_SetTextPos(ui, 8, 16);
    UIElement_PrintText(ui, "Pokεmon snapped");
    sprintf(string, "%d/%d", gReportCount, gReportCountGoal);
    UIElement_SetTextPos(ui, uiWidth - UIText_GetStringWidth(string) - 25, 16);
    func_8037519C_84894C(ui, string);

    UIElement_SetTextPos(ui, 8, 32);
    func_8037519C_84894C(ui, "Pokεmon Signs snapped");
    sprintf(string, "%d/%d", snappedSignCount, 6);
    UIElement_SetTextPos(ui, uiWidth - UIText_GetStringWidth(string) - 25, 32);
    func_8037519C_84894C(ui, string);

    // AP data
    UIElement_SetTextPos(ui, 8, 51);
    func_8037519C_84894C(ui, "Pokεmon Pics found");
    sprintf(string, "%d/%d", gPokemonPicCount, gPokemonPicGoal);
    UIElement_SetTextPos(ui, uiWidth - UIText_GetStringWidth(string) - 25, 51);
    func_8037519C_84894C(ui, string);

    UIElement_SetTextPos(ui, 8, 67);
    func_8037519C_84894C(ui, "Sign Pics found");
    sprintf(string, "%d/%d", gSignPicCount, gSignPicGoal);
    UIElement_SetTextPos(ui, uiWidth - UIText_GetStringWidth(string) - 25, 67);
    func_8037519C_84894C(ui, string);

    UIElement_SetTextPos(ui, 8, 83);
    UIElement_PrintText(ui, "Report Score");
    exp_sprintScoreWithComma(buf1, gReportScore);
    exp_sprintScoreWithComma(buf2, gReportScoreGoal);
    sprintf(string, "%s/%s", buf1, buf2);
    UIElement_SetTextPos(ui, uiWidth - UIText_GetStringWidth(string) - 25, 83);
    func_8037519C_84894C(ui, string);
}

void exp_PostSubmissionReport(s32 numPokemon, s32 numPoints, s32 arg2) {
    s32 uiWidth;
    char string[24];
    char buf1[8];
    char buf2[8];

    uiWidth = UIElement_GetWidth(D_802290E0_9D8B50);

    UIElement_Draw(D_802290E0_9D8B50);
    UIText_SetPrintDelay(0);
    UIElement_SetFont(D_802290E0_9D8B50, FONT_12);
    UIText_SetShadowOffset(0);
    UIText_SetSpacing(0, 4);

    UIElement_SetTextPos(D_802290E0_9D8B50, 0, 2);
    func_8037519C_84894C(D_802290E0_9D8B50, "Pokεmon Pics found");
    sprintf(string, "%d/%d", gPokemonPicCount, gPokemonPicGoal);
    UIElement_SetTextPos(D_802290E0_9D8B50, uiWidth - UIText_GetStringWidth(string) - 1, 2);
    func_8037519C_84894C(D_802290E0_9D8B50, string);
    
    UIElement_SetTextPos(D_802290E0_9D8B50, 0, 18);
    UIElement_PrintText(D_802290E0_9D8B50, "Sign Pics found");
    sprintf(string, "%d/%d", gSignPicCount, gSignPicGoal);
    UIElement_SetTextPos(D_802290E0_9D8B50, uiWidth - UIText_GetStringWidth(string) - 1, 18);
    func_8037519C_84894C(D_802290E0_9D8B50, string);

    UIElement_SetTextPos(D_802290E0_9D8B50, 0, 34);
    UIElement_PrintText(D_802290E0_9D8B50, "Pokεmon Snapped");
    sprintf(string, "%d/%d", numPokemon, gReportCountGoal);
    UIElement_SetTextPos(D_802290E0_9D8B50, uiWidth - UIText_GetStringWidth(string) - 1, 34);
    func_8037519C_84894C(D_802290E0_9D8B50, string);

    UIElement_SetTextPos(D_802290E0_9D8B50, 0, 50);
    UIElement_PrintText(D_802290E0_9D8B50, "Report Score");
    exp_sprintScoreWithComma(buf1, numPoints);
    exp_sprintScoreWithComma(buf2, gReportScoreGoal);
    sprintf(string, "%s/%s", buf1, buf2);
    UIElement_SetTextPos(D_802290E0_9D8B50, uiWidth - UIText_GetStringWidth(string) - 1, 50);
    func_8037519C_84894C(D_802290E0_9D8B50, string);
}

void exp_checkReportRestore(void) {
    if (gRestoreSlot == -1) return;

    if (
        (0 <= gRestoreSlot && gRestoreSlot < 63) && 
        D_800C21B0_5F050->data.unk_180[gRestoreSlot].unk_04.s32 == -1
    ) {
        D_800C21B0_5F050->data.unk_180[gRestoreSlot] = gRestoreData;
        D_800C21B0_5F050->data.unk_6C[gRestoreSlot] = gRestoreScore;
    }

    gRestoreSlot = -1;
}
