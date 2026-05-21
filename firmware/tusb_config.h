/** @file tusb_config.h
 *
 * @brief TinyUSB stack configuration.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026. All rights reserved.
 */
#ifndef TUSB_CONFIG_H_
#define TUSB_CONFIG_H_

#ifdef __cplusplus
 extern "C" {
#endif

/* Mode */
#define CFG_TUSB_RHPORT0_MODE    (OPT_MODE_DEVICE)

/* OS */
#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS              OPT_OS_NONE
#endif

/* USB Device */
#define CFG_TUD_ENDPOINT0_SIZE   64u

/* HID Device */
#define CFG_TUD_HID              1u
#define CFG_TUD_HID_EP_BUFSIZE   16u

/* CDC Device */
#define CFG_TUD_CDC              1u
#define CFG_TUD_CDC_RX_BUFSIZE   256u
#define CFG_TUD_CDC_TX_BUFSIZE   256u
#define CFG_TUD_CDC_EP_BUFSIZE   64u

#ifdef __cplusplus
 }
#endif

#endif /* TUSB_CONFIG_H_ */
/*** end of file ***/
