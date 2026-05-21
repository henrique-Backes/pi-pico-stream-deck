/** @file json_protocol.c
 *
 * @brief Serial JSON protocol implementation for
 *        keymap configuration over USB CDC.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#include <string.h>
#include <stdlib.h>
#include "tusb.h"
#include "cJSON.h"
#include "configs.h"
#include "json_protocol.h"

/* Max value for a 16-bit HID code */
#define HID_CODE_MAX            65535u

/* RX buffer size in bytes */
#define RX_BUFFER_SIZE          512u

/* Shared application state (from stream_deck.c) */
typedef struct __attribute__((packed))
{
    uint16_t keys[KEYMAP_SIZE];
} keymap_t;

extern keymap_t g_app_keymap;
extern void app_flash_save (void);

/* Local buffer for incoming serial data */
static char g_rx_buffer[RX_BUFFER_SIZE];
static uint16_t g_rx_index = 0u;

/*!
 * @brief Sends a JSON string via USB CDC.
 */
static void
send_json_response (cJSON const * p_response)
{
    char * p_out = cJSON_PrintUnformatted(p_response);

    if (NULL != p_out)
    {
        tud_cdc_write_str(p_out);
        tud_cdc_write_str("\r\n");
        tud_cdc_write_flush();
        free(p_out);
    }
}

/*!
 * @brief Handles the "set_keys" command.
 */
static void
handle_set_keys (cJSON const * p_root)
{
    cJSON * p_keys =
        cJSON_GetObjectItemCaseSensitive(p_root, "keys");
    bool error = false;

    if (cJSON_IsArray(p_keys) &&
        /* Cast: safe; array size bounded to 16 */
        (KEYMAP_SIZE == (uint16_t) cJSON_GetArraySize(p_keys)))
    {
        for (uint8_t i = 0u; i < KEYMAP_SIZE; i++)
        {
            /* Cast: cJSON API requires int index;
               safe as i < 16 */
            cJSON * p_item =
                cJSON_GetArrayItem(p_keys, (int) i);

            if (cJSON_IsNumber(p_item))
            {
                double val = p_item->valuedouble;

                if ((0.0 <= val) &&
                    (HID_CODE_MAX >= val))
                {
                    /* Cast: safe; range validated above */
                    g_app_keymap.keys[i] =
                        (uint16_t) val;
                }
                else
                {
                    error = true;
                    break;
                }
            }
            else
            {
                error = true;
                break;
            }
        }

        if (!error)
        {
            app_flash_save();

            cJSON * p_ack = cJSON_CreateObject();

            if (NULL != p_ack)
            {
                cJSON_AddStringToObject(
                    p_ack, "status", "ack");
                cJSON_AddStringToObject(
                    p_ack, "cmd", "set_keys");
                send_json_response(p_ack);
                cJSON_Delete(p_ack);
            }
        }
    }
    else
    {
        error = true;
    }

    if (error)
    {
        cJSON * p_nack = cJSON_CreateObject();

        if (NULL != p_nack)
        {
            cJSON_AddStringToObject(
                p_nack, "status", "error");
            cJSON_AddStringToObject(
                p_nack, "msg", "invalid_payload");
            send_json_response(p_nack);
            cJSON_Delete(p_nack);
        }
    }
}

/*!
 * @brief Handles the "get_keys" command.
 */
static void
handle_get_keys (void)
{
    cJSON * p_root = cJSON_CreateObject();

    if (NULL == p_root)
    {
        return;
    }

    cJSON_AddStringToObject(p_root, "status", "ack");
    cJSON_AddStringToObject(p_root, "cmd", "get_keys");

    cJSON * p_keys = cJSON_CreateArray();

    if (NULL == p_keys)
    {
        cJSON_Delete(p_root);
        return;
    }

    for (uint8_t i = 0u; i < KEYMAP_SIZE; i++)
    {
        cJSON_AddItemToArray(p_keys,
            cJSON_CreateNumber(g_app_keymap.keys[i]));
    }

    cJSON_AddItemToObject(p_root, "keys", p_keys);

    send_json_response(p_root);
    cJSON_Delete(p_root);
}

/*!
 * @brief Processes a complete JSON command string.
 */
static void
process_json_string (char const * p_json)
{
    cJSON * p_root = cJSON_Parse(p_json);

    if (NULL == p_root)
    {
        cJSON * p_err = cJSON_CreateObject();

        if (NULL != p_err)
        {
            cJSON_AddStringToObject(
                p_err, "status", "error");
            cJSON_AddStringToObject(
                p_err, "msg", "parse_error");
            send_json_response(p_err);
            cJSON_Delete(p_err);
        }
        return;
    }

    cJSON * p_cmd =
        cJSON_GetObjectItemCaseSensitive(p_root, "cmd");

    if (cJSON_IsString(p_cmd) &&
        (NULL != p_cmd->valuestring))
    {
        if (0 == strcmp(p_cmd->valuestring, "set_keys"))
        {
            handle_set_keys(p_root);
        }
        else if (0 == strcmp(
            p_cmd->valuestring, "get_keys"))
        {
            handle_get_keys();
        }
        else
        {
            cJSON * p_nack = cJSON_CreateObject();

            if (NULL != p_nack)
            {
                cJSON_AddStringToObject(
                    p_nack, "status", "error");
                cJSON_AddStringToObject(
                    p_nack, "msg", "unknown_cmd");
                send_json_response(p_nack);
                cJSON_Delete(p_nack);
            }
        }
    }

    cJSON_Delete(p_root);
}

/*!
 * @brief Polls the USB CDC interface for new data.
 */
void
json_protocol_task (void)
{
    while (tud_cdc_available())
    {
        uint8_t ch;
        uint32_t count = tud_cdc_read(&ch, 1u);

        if (count > 0u)
        {
            if (('\n' == ch) || ('\r' == ch))
            {
                if (g_rx_index > 0u)
                {
                    g_rx_buffer[g_rx_index] = '\0';
                    process_json_string(g_rx_buffer);
                    g_rx_index = 0u;
                }
            }
            else
            {
                if (g_rx_index <
                    (sizeof(g_rx_buffer) - 1u))
                {
                    /* Cast: safe; ch is ASCII (0-127),
                       fits in char */
                    g_rx_buffer[g_rx_index++] =
                        (char) ch;
                }
                else
                {
                    g_rx_index = 0u;
                }
            }
        }
    }
}

/*** end of file ***/
