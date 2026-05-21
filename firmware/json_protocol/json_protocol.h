/** @file json_protocol.h
 *
 * @brief Serial JSON protocol handler for keymap configuration.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#ifndef JSON_PROTOCOL_H
#define JSON_PROTOCOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @brief Polls the USB CDC interface for new data and
 *        processes JSON commands.
 */
void json_protocol_task (void);

#ifdef __cplusplus
}
#endif

#endif /* JSON_PROTOCOL_H */
/*** end of file ***/
