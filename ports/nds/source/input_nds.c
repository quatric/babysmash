/* The DS's buttons and touch screen as the part of libwiiinput's calls that BabySmash uses (see input_3ds.h,
 * whose names this shares): the touch screen is mapped to the 640x480 view, there are no sticks. START stands
 * in for HOME, L and R for - and +. */
#include <nds.h>
#include "input_3ds.h"

static uint32_t held, down, touch_button;
static bool touching;
static touchPosition tp;

static uint32_t fold(u32 k)
{
    uint32_t r = 0;
    if (k & KEY_A) r |= WPAD_BUTTON_A;
    if (k & KEY_B) r |= WPAD_BUTTON_B;
    if (k & KEY_X) r |= WPAD_BUTTON_2;
    if (k & KEY_Y) r |= WPAD_BUTTON_1;
    if (k & KEY_R) r |= WPAD_BUTTON_PLUS;
    if (k & (KEY_L | KEY_SELECT)) r |= WPAD_BUTTON_MINUS;
    if (k & KEY_START) r |= WPAD_BUTTON_HOME;
    if (k & KEY_UP) r |= WPAD_BUTTON_UP;
    if (k & KEY_DOWN) r |= WPAD_BUTTON_DOWN;
    if (k & KEY_LEFT) r |= WPAD_BUTTON_LEFT;
    if (k & KEY_RIGHT) r |= WPAD_BUTTON_RIGHT;
    return r;
}

int32_t INPUT_Init(void)
{
    return 0;
}
void INPUT_Shutdown(void) {}

void INPUT_Update(void)
{
    scanKeys();
    u32 k = keysHeld();
    touching = (k & KEY_TOUCH) != 0;
    if (touching) touchRead(&tp);
#ifdef BS_AUTOTEST /* scripted taps and button presses, to watch the game without hands */
    static int frame;
    static const short SPOTS[][2] = {{40, 60}, {200, 50}, {120, 100}, {60, 150}, {210, 140}, {130, 60}};
    frame++;
    if (frame % 30 < 3 && frame < 400) {
        touching = true;
        tp.px = SPOTS[(frame / 30) % 6][0];
        tp.py = SPOTS[(frame / 30) % 6][1];
    }
    if (frame % 30 >= 15 && frame % 30 < 17 && frame < 400) k |= (frame / 30) % 2 ? KEY_B : KEY_X;
#ifdef BS_AUTOTEST_OPTIONS
    if (frame > 450 && frame < 700) k |= KEY_L | KEY_R;
#endif
#endif
    const uint32_t h = fold(k & ~KEY_TOUCH) | (touching ? touch_button : 0);
    down = h & ~held;
    held = h;
}

uint32_t INPUT_ButtonsHeld(void)
{
    return held;
}
uint32_t INPUT_ButtonsDown(void)
{
    return down;
}
const char *INPUT_Source(void)
{
    return held || touching ? "DS" : "";
}

float INPUT_Stick(int which, float *x, float *y, const char **src)
{
    (void)which;
    if (x) *x = 0;
    if (y) *y = 0;
    if (src) *src = "DS";
    return 0;
}

/* the bottom screen, 256x192 -> the 640x480 view */
bool INPUT_Touch(int *x, int *y)
{
    if (!touching) return false;
    if (x) *x = tp.px * 5 / 2;
    if (y) *y = tp.py * 5 / 2;
    return true;
}
void INPUT_SetTouchButton(uint32_t b)
{
    touch_button = b;
}
bool INPUT_Pointer(float *x, float *y)
{
    (void)x;
    (void)y;
    return false;
}
void INPUT_MouseDelta(int *dx, int *dy, int *wheel)
{
    *dx = *dy = *wheel = 0;
}
uint32_t INPUT_MouseButtonsHeld(void)
{
    return 0;
}
bool INPUT_KeyPop(input_key_event *ev)
{
    (void)ev;
    return false;
}
uint8_t INPUT_KeyModifiers(void)
{
    return 0;
}
bool INPUT_KeyHeld(uint8_t k)
{
    (void)k;
    return false;
}
void INPUT_KeyboardMapClear(void) {}
