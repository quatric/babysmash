/* The part of libwiiinput's calls that BabySmash uses, on the 3DS: buttons, both sticks and the
 * touch screen (bottom screen, mapped to the 640x480 view). The Wii button names are kept so the
 * shared input code does not change. START stands in for HOME. */
#ifndef INPUT_3DS_H
#define INPUT_3DS_H
#include <stdbool.h>
#include <stdint.h>

#define WPAD_BUTTON_2      0x0001
#define WPAD_BUTTON_1      0x0002
#define WPAD_BUTTON_B      0x0004
#define WPAD_BUTTON_A      0x0008
#define WPAD_BUTTON_MINUS  0x0010
#define WPAD_BUTTON_HOME   0x0080
#define WPAD_BUTTON_LEFT   0x0100
#define WPAD_BUTTON_RIGHT  0x0200
#define WPAD_BUTTON_DOWN   0x0400
#define WPAD_BUTTON_UP     0x0800
#define WPAD_BUTTON_PLUS   0x1000
#define INPUT_BUTTON_Z     (1u << 28)
#define INPUT_BUTTON_C     (1u << 29)
#define INPUT_MOUSE_LEFT   (1 << 0)
#define INPUT_MOUSE_RIGHT  (1 << 1)
#define INPUT_MOUSE_MIDDLE (1 << 2)
#define INPUT_STICK_LEFT   0
#define INPUT_STICK_RIGHT  1
#define INPUT_MOD_SHIFT    (1 << 0)
#define INPUT_MOD_CTRL     (1 << 1)
#define INPUT_MOD_ALT      (1 << 2)

typedef struct {
    uint8_t code;
    char ch;
    uint8_t mods;
} input_key_event;

int32_t INPUT_Init(void);
void INPUT_Shutdown(void);
void INPUT_Update(void);
uint32_t INPUT_ButtonsHeld(void);
uint32_t INPUT_ButtonsDown(void);
const char *INPUT_Source(void);
float INPUT_Stick(int which, float *x, float *y, const char **src);
bool INPUT_Touch(int *x, int *y);
void INPUT_SetTouchButton(uint32_t button);
bool INPUT_Pointer(float *x, float *y);
void INPUT_MouseDelta(int *dx, int *dy, int *wheel);
uint32_t INPUT_MouseButtonsHeld(void);
bool INPUT_KeyPop(input_key_event *ev);
uint8_t INPUT_KeyModifiers(void);
bool INPUT_KeyHeld(uint8_t keycode);
void INPUT_KeyboardMapClear(void);
#endif
