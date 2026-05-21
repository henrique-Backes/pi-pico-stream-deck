/** @file usb_hid.h
 *
 * @brief USB HID Keyboard and Consumer Control module.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#ifndef USB_HID_H
#define USB_HID_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @brief Enumeration of supported HID actions.
 */
typedef enum
{
    HID_ACTION_NONE = 0,
    HID_ACTION_F13,
    HID_ACTION_F14,
    HID_ACTION_F15,
    HID_ACTION_F16,
    HID_ACTION_F17,
    HID_ACTION_F18,
    HID_ACTION_F19,
    HID_ACTION_F20,
    HID_ACTION_F21,
    HID_ACTION_F22,
    HID_ACTION_F23,
    HID_ACTION_F24,
    HID_ACTION_COPY,
    HID_ACTION_PASTE,
    HID_ACTION_SAVE,
    HID_ACTION_TASK_MGR,
    HID_ACTION_PRINT_SCREEN,
    HID_ACTION_PLAY_PAUSE,
    HID_ACTION_NEXT_TRACK,
    HID_ACTION_PREV_TRACK,
    HID_ACTION_MUTE,
    HID_ACTION_VOL_UP,
    HID_ACTION_VOL_DOWN,
    HID_ACTION_COUNT
} hid_action_t;

/*!
 * @brief Initializes the TinyUSB stack.
 */
void usb_hid_init (void);

/*!
 * @brief Sends a command based on the action enum.
 *
 * @param[in] action Action index from hid_action_t.
 * @param[in] is_pressed true if pressed, false if released.
 */
void usb_hid_send_action (hid_action_t action, bool is_pressed);

/*!
 * @brief Directly sends a 16-bit HID code.
 *
 * @param[in] code 16-bit composite code (High: Mod/Flag,
 *                  Low: Key).
 * @param[in] is_pressed true if pressed, false if released.
 */
void usb_hid_send_code (uint16_t code, bool is_pressed);

#ifdef __cplusplus
}
#endif

#endif /* USB_HID_H */
/*** end of file ***/
