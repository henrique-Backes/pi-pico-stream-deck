/** @file usb_hid.c
 *
 * @brief Implementation for USB HID Keyboard and Consumer Control.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#include <string.h>
#include "tusb.h"
#include "usb_hid.h"

/* --- Named Constants --- */

#define USB_VID                     0xCafeu
#define USB_PID                     0x0001u

#define REPORT_ID_KEYBOARD          1u
#define REPORT_ID_CONSUMER          2u

#define HID_CONSUMER_FLAG           0xE0u
#define HID_KB_REPORT_KEY_SLOTS     6u

#define DESC_STR_MAX_WORDS          32u
#define DESC_STR_PAYLOAD_MAX        31u

/* Interface numbers */
enum
{
    ITF_NUM_HID,
    ITF_NUM_CDC,
    ITF_NUM_CDC_DATA,
    ITF_NUM_TOTAL
};

/* HID Codes Mapping Array */
static const uint16_t g_hid_codes[HID_ACTION_COUNT] =
{
    [HID_ACTION_NONE]         = 0x0000u,
    [HID_ACTION_F13]          = 0x0068u,
    [HID_ACTION_F14]          = 0x0069u,
    [HID_ACTION_F15]          = 0x006Au,
    [HID_ACTION_F16]          = 0x006Bu,
    [HID_ACTION_F17]          = 0x006Cu,
    [HID_ACTION_F18]          = 0x006Du,
    [HID_ACTION_F19]          = 0x006Eu,
    [HID_ACTION_F20]          = 0x006Fu,
    [HID_ACTION_F21]          = 0x0070u,
    [HID_ACTION_F22]          = 0x0071u,
    [HID_ACTION_F23]          = 0x0072u,
    [HID_ACTION_F24]          = 0x0073u,
    [HID_ACTION_COPY]         = 0x0106u,
    [HID_ACTION_PASTE]        = 0x0119u,
    [HID_ACTION_SAVE]         = 0x0116u,
    [HID_ACTION_TASK_MGR]     = 0x0329u,
    [HID_ACTION_PRINT_SCREEN] = 0x0046u,
    [HID_ACTION_PLAY_PAUSE]   = 0xE0CDu,
    [HID_ACTION_NEXT_TRACK]   = 0xE0B5u,
    [HID_ACTION_PREV_TRACK]   = 0xE0B6u,
    [HID_ACTION_MUTE]         = 0xE0E2u,
    [HID_ACTION_VOL_UP]       = 0xE0E9u,
    [HID_ACTION_VOL_DOWN]     = 0xE0EAu
};

static tusb_desc_device_t const desc_device =
{
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200u,
    .bDeviceClass       = TUSB_CLASS_MISC,
    .bDeviceSubClass    = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol    = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = 0x0100u,
    .iManufacturer      = 0x01u,
    .iProduct           = 0x02u,
    .iSerialNumber      = 0x03u,
    .bNumConfigurations = 0x01u
};

#define CONFIG_DESC_TOTAL_LEN \
    (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN + \
     TUD_CDC_DESC_LEN)

static uint8_t const desc_hid_report[] =
{
    TUD_HID_REPORT_DESC_KEYBOARD(
        HID_REPORT_ID(REPORT_ID_KEYBOARD)),
    TUD_HID_REPORT_DESC_CONSUMER(
        HID_REPORT_ID(REPORT_ID_CONSUMER))
};

static uint8_t const desc_configuration[] =
{
    /* Config: num, itf count, str idx, len, attr, mA */
    TUD_CONFIG_DESCRIPTOR(1u, ITF_NUM_TOTAL, 0u,
        CONFIG_DESC_TOTAL_LEN,
        TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100u),

    /* Interface 0: HID */
    TUD_HID_DESCRIPTOR(ITF_NUM_HID, 0u,
        HID_ITF_PROTOCOL_NONE,
        sizeof(desc_hid_report), 0x81u,
        CFG_TUD_HID_EP_BUFSIZE, 10u),

    /* Interface 1 & 2: CDC */
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 4u, 0x82u,
        64u, 0x02u, 0x83u, 64u)
};

#define STRING_DESC_COUNT \
    (sizeof(string_desc_arr) / sizeof(string_desc_arr[0u]))

static char const * const string_desc_arr[] =
{
    /* Cast: compound literal for USB lang ID descriptor */
    (const char[]) { 0x09u, 0x04u },
    "TinyUSB",
    "Pico StreamDeck",
    "123456",
    "StreamDeck Config Port"
};

static uint16_t g_desc_str[DESC_STR_MAX_WORDS];

/* --- CDC Callbacks --- */

/*!
 * @brief Invoked when line state changes
 *        (e.g. connected/disconnected).
 */
void
tud_cdc_line_state_cb (uint8_t itf, bool dtr, bool rts)
{
    (void) itf;
    (void) dtr;
    (void) rts;
}

/*!
 * @brief Invoked when line coding changes (baud, etc).
 */
void
tud_cdc_line_coding_cb (uint8_t itf,
    cdc_line_coding_t const * p_line_coding)
{
    (void) itf;
    (void) p_line_coding;
}

/* --- HID Callbacks --- */

/*!
 * @brief Device descriptor callback.
 */
uint8_t const *
tud_descriptor_device_cb (void)
{
    /* Cast: safe byte-level aliasing per USB spec */
    return ((uint8_t const *) &desc_device);
}

/*!
 * @brief Configuration descriptor callback.
 */
uint8_t const *
tud_descriptor_configuration_cb (uint8_t index)
{
    (void) index;
    return (desc_configuration);
}

/*!
 * @brief String descriptor callback.
 */
uint16_t const *
tud_descriptor_string_cb (uint8_t index, uint16_t langid)
{
    (void) langid;
    uint8_t chr_count;

    if (0u == index)
    {
        memcpy(&g_desc_str[1u], string_desc_arr[0u], 2u);
        chr_count = 1u;
    }
    else
    {
        if (STRING_DESC_COUNT <= index)
        {
            return (NULL);
        }

        const char * str = string_desc_arr[index];
        /* Cast: safe; strlen result clamped to 31 below */
        chr_count = (uint8_t) strlen(str);

        if (DESC_STR_PAYLOAD_MAX < chr_count)
        {
            chr_count = DESC_STR_PAYLOAD_MAX;
        }

        for (uint8_t i = 0u; i < chr_count; i++)
        {
            /* Cast: safe; ASCII char (0-127) fits uint16 */
            g_desc_str[1u + i] =
                (uint16_t) str[i];
        }
    }

    /* Cast: safe; packing USB string descriptor header
       into a single uint16_t word */
    g_desc_str[0u] = (uint16_t) (
        (TUSB_DESC_STRING << 8) |
        (2u * chr_count + 2u));
    return (g_desc_str);
}

/*!
 * @brief Report descriptor callback.
 */
uint8_t const *
tud_hid_descriptor_report_cb (uint8_t itf)
{
    (void) itf;
    return (desc_hid_report);
}

/*!
 * @brief HID Get Report callback.
 */
uint16_t
tud_hid_get_report_cb (uint8_t itf,
    uint8_t report_id,
    hid_report_type_t report_type,
    uint8_t * buffer,
    uint16_t reqlen)
{
    (void) itf;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) reqlen;

    return (0u);
}

/*!
 * @brief HID Set Report callback.
 */
void
tud_hid_set_report_cb (uint8_t itf,
    uint8_t report_id,
    hid_report_type_t report_type,
    uint8_t const * buffer,
    uint16_t bufsize)
{
    (void) itf;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) bufsize;
}

/*!
 * @brief Initializes the TinyUSB stack.
 */
void
usb_hid_init (void)
{
    tusb_init();
}

/*!
 * @brief Directly sends a 16-bit HID code.
 */
void
usb_hid_send_code (uint16_t code, bool is_pressed)
{
    /* Cast: safe; right-shifted 16-bit value fits uint8 */
    uint8_t high_byte = (uint8_t) (code >> 8u);
    /* Cast: safe; masked to lower 8 bits */
    uint8_t low_byte = (uint8_t) (code & 0xFFu);

    if (!tud_hid_ready())
    {
        return;
    }

    /* Check for Multimedia Flag */
    if (HID_CONSUMER_FLAG == high_byte)
    {
        /* Cast: safe; uint8_t widens to uint16_t */
        uint16_t consumer_report =
            (is_pressed) ? (uint16_t) low_byte : 0u;

        tud_hid_report(REPORT_ID_CONSUMER,
            &consumer_report,
            sizeof(consumer_report));
    }
    else
    {
        /* Standard Keyboard Report */
        if (is_pressed)
        {
            uint8_t key_arr[HID_KB_REPORT_KEY_SLOTS] =
                { low_byte, 0u, 0u, 0u, 0u, 0u };
            tud_hid_keyboard_report(
                REPORT_ID_KEYBOARD,
                high_byte, key_arr);
        }
        else
        {
            tud_hid_keyboard_report(
                REPORT_ID_KEYBOARD, 0u, NULL);
        }
    }
}

/*!
 * @brief Sends a command based on the action enum.
 */
void
usb_hid_send_action (hid_action_t action, bool is_pressed)
{
    if (HID_ACTION_COUNT > action)
    {
        usb_hid_send_code(g_hid_codes[action], is_pressed);
    }
}

/*** end of file ***/
