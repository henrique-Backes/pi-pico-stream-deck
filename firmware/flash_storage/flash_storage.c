/** @file flash_storage.c
 *
 * @brief Append-only Flash storage using RP2040 hardware
 *        APIs with volatile XIP pointers.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#include <string.h>
#include "flash_storage.h"
#include "hardware/flash.h"
#include "hardware/sync.h"

/* Marker to identify a valid programmed slot */
#define ENTRY_MARKER            0xAAu

/* Erased Flash byte value */
#define FLASH_ERASED_BYTE       0xFFu

/* Total Flash size: 2 MB */
#define FLASH_TOTAL_SIZE        (2048u * 1024u)

/* Last sector offset for user data storage */
#define FLASH_TARGET_OFFSET \
    (FLASH_TOTAL_SIZE - FLASH_SECTOR_SIZE)

/* Number of page-sized slots per sector */
#define FLASH_SLOTS_PER_SECTOR \
    (FLASH_SECTOR_SIZE / FLASH_PAGE_SIZE)

/*!
 * @brief Reads the last valid entry from Flash into RAM.
 */
bool
flash_storage_read (void * p_data, size_t data_size)
{
    bool success = false;
    int32_t last_valid_idx = -1;

    /*
     * Use volatile to force the processor to fetch data
     * from physical Flash hardware every time, bypassing
     * cache/optimizations.
     */
    /* Cast: XIP_BASE maps Flash to address space; volatile
       bypasses XIP cache for byte-level probing */
    volatile const uint8_t * p_flash =
        (volatile const uint8_t *)
            (XIP_BASE + FLASH_TARGET_OFFSET);

    /* Size check: payload must fit in one page (minus marker) */
    if (data_size >= FLASH_PAGE_SIZE)
    {
        return (false);
    }

    /* Seek Logic: Scan all slots in the sector */
    for (uint32_t i = 0u; i < FLASH_SLOTS_PER_SECTOR; i++)
    {
        uint32_t offset = i * FLASH_PAGE_SIZE;

        if (ENTRY_MARKER == p_flash[offset])
        {
            /* Cast: safe; slot index <= 15 fits int32 */
            last_valid_idx = (int32_t) i;
        }
        else if (FLASH_ERASED_BYTE == p_flash[offset])
        {
            /* Virgin slot; latest data is previous */
            break;
        }
    }

    /* Copy payload if a valid marker was found */
    if (0 <= last_valid_idx)
    {
        /* Cast: safe; index >= 0 and <= 15, product
           fits uint32_t */
        uint32_t final_addr =
            (uint32_t) last_valid_idx * FLASH_PAGE_SIZE;

        /*
         * Byte-by-byte copy preserving volatile qualifier.
         * memcpy would discard volatile, risking stale XIP
         * cache data after erase/program operations.
         */
        uint8_t * p_dst = (uint8_t *) p_data;
        uint32_t read_offset = final_addr + 1u;

        for (uint32_t j = 0u; j < data_size; j++)
        {
            p_dst[j] = p_flash[read_offset + j];
        }

        success = true;
    }

    return (success);
}

/*!
 * @brief Writes a new entry to the Flash in an
 *        append-only fashion.
 */
bool
flash_storage_write (void const * p_data, size_t data_size)
{
    uint8_t write_buffer[FLASH_PAGE_SIZE];
    int32_t target_slot = -1;

    /* Cast: same XIP mapping rationale as read */
    volatile const uint8_t * p_flash =
        (volatile const uint8_t *)
            (XIP_BASE + FLASH_TARGET_OFFSET);

    /* Size check */
    if (data_size >= FLASH_PAGE_SIZE)
    {
        return (false);
    }

    /* Find the first empty slot (erased byte) */
    for (uint32_t i = 0u; i < FLASH_SLOTS_PER_SECTOR; i++)
    {
        if (FLASH_ERASED_BYTE ==
            p_flash[i * FLASH_PAGE_SIZE])
        {
            /* Cast: safe; slot index <= 15 fits int32 */
            target_slot = (int32_t) i;
            break;
        }
    }

    /* Sector Full: Erase and restart at Slot 0 */
    if (-1 == target_slot)
    {
        uint32_t ints = save_and_disable_interrupts();
        flash_range_erase(FLASH_TARGET_OFFSET,
                          FLASH_SECTOR_SIZE);
        restore_interrupts(ints);

        target_slot = 0;
    }

    /* Prepare 256-byte page buffer */
    memset(write_buffer, FLASH_ERASED_BYTE,
           FLASH_PAGE_SIZE);
    write_buffer[0u] = ENTRY_MARKER;
    memcpy(&write_buffer[1u], p_data, data_size);

    /* Atomic Flash Programming at the identified offset */
    /* Cast: safe; target_slot >= 0 and <= 15 */
    uint32_t write_addr = FLASH_TARGET_OFFSET +
        ((uint32_t) target_slot * FLASH_PAGE_SIZE);

    uint32_t ints = save_and_disable_interrupts();
    flash_range_program(write_addr, write_buffer,
                        FLASH_PAGE_SIZE);
    restore_interrupts(ints);

    return (true);
}

/*** end of file ***/
