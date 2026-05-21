/** @file stream_deck.c
 *
 * @brief Main application for the Raspberry Pi Pico
 *        Stream Deck.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#include "pico/stdlib.h"
#include "tusb.h"
#include "configs.h"
#include "keypad/keypad.h"
#include "usb_hid/usb_hid.h"
#include "flash_storage/flash_storage.h"
#include "json_protocol/json_protocol.h"

/*!
 * @brief Keymap structure for persistence.
 *
 * @note Shared via extern with json_protocol.c.
 *       Non-static access is intentional.
 */
typedef struct __attribute__((packed))
{
    uint16_t keys[KEYMAP_SIZE];
} keymap_t;

keymap_t g_app_keymap;

/*!
 * @brief Saves the current RAM keymap to Flash.
 */
void
app_flash_save (void)
{
    /* Cast (void): return value intentionally discarded
       for fire-and-forget write */
    (void) flash_storage_write(
        &g_app_keymap, sizeof(keymap_t));
}

/*!
 * @brief Loads the keymap from Flash or sets defaults
 *        if invalid.
 */
static void
app_flash_load (void)
{
    bool success = flash_storage_read(
        &g_app_keymap, sizeof(keymap_t));

    if (!success)
    {
        /* Factory Reset: populate with defaults */
        for (uint8_t i = 0u; i < KEYMAP_SIZE; i++)
        {
            g_app_keymap.keys[i] = 0u;
        }

        /* Default media keys for the first 3 keys */
        g_app_keymap.keys[0u] =
            HID_USAGE_CONSUMER_VOLUME_INCREMENT;
        g_app_keymap.keys[1u] =
            HID_USAGE_CONSUMER_VOLUME_DECREMENT;
        g_app_keymap.keys[2u] =
            HID_USAGE_CONSUMER_PLAY_PAUSE;

        app_flash_save();
    }
}

/*!
 * @brief Main loop for the Stream Deck application.
 *
 * @return Standard exit code (never returns).
 */
int
main (void)
{
    uint16_t current_mask;
    uint16_t previous_mask = KEY_MASK_NONE;

    stdio_init_all();

    app_flash_load();
    keypad_init();
    usb_hid_init();

    for (;;)
    {
        tud_task();
        json_protocol_task();

        current_mask = keypad_scan();

        /* Process all keys dynamically on change */
        if (current_mask != previous_mask)
        {
            for (uint8_t i = 0u; i < KEYMAP_SIZE; i++)
            {
                uint16_t key_bit = (1u << i);
                bool is_now_pressed =
                    (0u != (current_mask & key_bit));
                bool was_pressed =
                    (0u != (previous_mask & key_bit));

                if (is_now_pressed != was_pressed)
                {
                    usb_hid_send_code(
                        g_app_keymap.keys[i],
                        is_now_pressed);
                }
            }

            previous_mask = current_mask;
        }

        sleep_ms(10u);
    }
}

/*** end of file ***/
