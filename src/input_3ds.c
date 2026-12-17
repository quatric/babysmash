#include <3ds.h>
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
    if (k & (KEY_R | KEY_ZR)) r |= WPAD_BUTTON_PLUS;
    if (k & (KEY_L | KEY_ZL | KEY_SELECT)) r |= WPAD_BUTTON_MINUS;
    if (k & KEY_START) r |= WPAD_BUTTON_HOME;
    if (k & KEY_DUP) r |= WPAD_BUTTON_UP;
    if (k & KEY_DDOWN) r |= WPAD_BUTTON_DOWN;
    if (k & KEY_DLEFT) r |= WPAD_BUTTON_LEFT;
    if (k & KEY_DRIGHT) r |= WPAD_BUTTON_RIGHT;
    return r;
}

int32_t INPUT_Init(void)
{
    return 0;
}
void INPUT_Shutdown(void) {}

void INPUT_Update(void)
{
    hidScanInput();
    touching = (hidKeysHeld() & KEY_TOUCH) != 0;
    if (touching) hidTouchRead(&tp);
    uint32_t h = fold(hidKeysHeld() & ~KEY_TOUCH) | (touching ? touch_button : 0);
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
    return held || touching ? "3DS" : "";
}

float INPUT_Stick(int which, float *x, float *y, const char **src)
{
    circlePosition cp;
    if (which == INPUT_STICK_LEFT)
        hidCircleRead(&cp);
    else
        hidCstickRead(&cp);
    float fx = cp.dx / 156.0f, fy = cp.dy / 156.0f, l = fx * fx + fy * fy;
    l = l > 0 ? __builtin_sqrtf(l) : 0;
    if (l > 1) {
        fx /= l;
        fy /= l;
        l = 1;
    }
    if (x) *x = fx;
    if (y) *y = fy;
    if (src) *src = "3DS";
    return l;
}

/* bottom screen 320x240 -> the 640x480 view */
bool INPUT_Touch(int *x, int *y)
{
    if (!touching) return false;
    if (x) *x = tp.px * 2;
    if (y) *y = tp.py * 2;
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
