/* The update check: the libXupdate of the console this is built for, behind one small interface. */
#include <stdio.h>
#include "bs.h"

#define OWNER     "quatric"
#define REPO      "babysmash"

/* Crash reports go here, only if the user presses A after a crash */
#define CRASH_DSN "https://f1bb7c60c88c27b2fad5266abd273abf@o107347.ingest.us.sentry.io/4512624614375424"

#if defined(BS_WII)
#include <wiiupdate.h>
#include <wiiuse/wpad.h> /* WPAD_BUTTON_A / _B */
#define Popup wiiupdate_popup
#define A_BIT WPAD_BUTTON_A
#define B_BIT WPAD_BUTTON_B
void upd_start(const char *argv0)
{
    WIIUPDATE_SetAppPath(argv0);
    /* Updates replace only these when they changed; speech/ clips are added only if missing. */
    static const char *const files[] = {"boot.dol", "icon.png", "meta.xml", NULL};
    WIIUPDATE_SetUpdateFiles(files);
    WIIUPDATE_SetAssetName("Wii");
    WIIUPDATE_Start(OWNER, REPO, APP_VERSION);
    WIIUPDATE_CrashInit("babysmash", APP_VERSION, CRASH_DSN, NULL); /* the update popup asks before sending */
}
#define POPUP      WIIUPDATE_Popup
#define POPUP_OPEN WIIUPDATE_POPUP_OPEN
#define POPUP_EXIT WIIUPDATE_POPUP_EXIT
#elif defined(BS_WIIU)
#include <wiiuupdate.h>
#include <padscore/wpad.h>
#define Popup      wiiuupdate_popup
#define A_BIT      0x8000 /* VPAD_BUTTON_A / _B, which the library's popup reads */
#define B_BIT      0x4000
void upd_start(const char *argv0)
{
    WIIUUPDATE_SetAppPath(argv0);
    WIIUUPDATE_Start(OWNER, REPO, APP_VERSION);
    WIIUUPDATE_CrashInit("babysmash", APP_VERSION, CRASH_DSN, NULL); /* the update popup asks before sending */
}
#define POPUP      WIIUUPDATE_Popup
#define POPUP_OPEN WIIUUPDATE_POPUP_OPEN
#define POPUP_EXIT WIIUUPDATE_POPUP_EXIT
#elif defined(BS_SWITCH)
#include <nxupdate.h>
#include <input_switch.h>
#define Popup      nxupdate_popup
#define A_BIT      1 /* HidNpadButton_A / _B */
#define B_BIT      2
void upd_start(const char *argv0)
{
    NXUPDATE_SetAppPath(argv0);
    NXUPDATE_Start(OWNER, REPO, APP_VERSION);
}
#define POPUP      NXUPDATE_Popup
#define POPUP_OPEN NXUPDATE_POPUP_OPEN
#define POPUP_EXIT NXUPDATE_POPUP_EXIT
#elif defined(BS_NDS)
/* The DS has no update check yet: a baby's game should not wait for a Wi-Fi connection at start-up. */
void upd_start(const char *argv0)
{
    (void)argv0;
}
int upd_popup(u32 down, UpdPopup *out)
{
    (void)down;
    (void)out;
    return UPD_CLOSED;
}
#else
#include <3dsupdate.h>
#include "input_3ds.h"
#define Popup      ctrupdate_popup
#define A_BIT      1 /* KEY_A / KEY_B */
#define B_BIT      2
void upd_start(const char *argv0)
{
    CTRUPDATE_SetAppPath(argv0);
    CTRUPDATE_Start(OWNER, REPO, APP_VERSION);
    CTRUPDATE_CrashInit("babysmash", APP_VERSION, CRASH_DSN, NULL); /* the update popup asks before sending */
}
#define POPUP      CTRUPDATE_Popup
#define POPUP_OPEN CTRUPDATE_POPUP_OPEN
#define POPUP_EXIT CTRUPDATE_POPUP_EXIT
#endif

#ifndef BS_NDS
/* buttons_down holds the input library's folded WPAD_BUTTON_* bits. */
int upd_popup(u32 down, UpdPopup *out)
{
    Popup p;
    u32 native = 0;
    /* the values differ per console: 0x0800/0x0400 on Wii and Wii U */
    if (down & WPAD_BUTTON_A) native |= A_BIT;
    if (down & WPAD_BUTTON_B) native |= B_BIT;
    const int st = POPUP(native, &p);
    if (st == POPUP_EXIT) return UPD_EXIT;
    if (st != POPUP_OPEN) return UPD_CLOSED;
    out->title = p.title;
    snprintf(out->text, sizeof out->text, "%s", p.text);
    out->detail = p.detail;
    out->hint = p.hint;
    out->progress = p.progress;
    return UPD_OPEN;
}
#endif
