/** @file flash_storage.h
 *
 * @brief Interface for Append-Only non-volatile storage in Flash.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#ifndef FLASH_STORAGE_H
#define FLASH_STORAGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @brief Reads the last valid entry from Flash into RAM.
 *
 * @param[out] p_data Pointer to the destination buffer
 *                     in RAM.
 * @param[in] data_size Size of the user data structure
 *                      (payload).
 *
 * @return true if a valid record was found and copied,
 *         false otherwise.
 */
bool flash_storage_read (void * p_data, size_t data_size);

/*!
 * @brief Writes a new entry to the Flash in an
 *        append-only fashion.
 *
 * @param[in] p_data Pointer to the source data in RAM.
 * @param[in] data_size Size of the user data structure
 *                      (payload).
 *
 * @return true if the write was successful,
 *         false otherwise.
 */
bool flash_storage_write (void const * p_data, size_t data_size);

#ifdef __cplusplus
}
#endif

#endif /* FLASH_STORAGE_H */
/*** end of file ***/
