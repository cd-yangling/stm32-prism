#ifndef __SOC_F4_USBH_CONF_HEADER__
#define __SOC_F4_USBH_CONF_HEADER__

#include <stdint.h>
#include <string.h>
#if defined(CONFIG_USBH_DEBUG)
#include <stdio.h>
#endif

#include "tick.h"
#include "stm32f4xx.h"

#define HOST_HS                   0U
#define HOST_FS                   1U

#define USBH_USE_OS               0U
#define USBH_MAX_NUM_ENDPOINTS    2U
#define USBH_MAX_NUM_INTERFACES   2U
#define USBH_MAX_DATA_BUFFER      1024U
#define USBH_MAX_NUM_SUPPORTED_CLASS 2U
#define USBH_MAX_SIZE_CONFIGURATION  256U

#define USBH_malloc(x)  ((void *)0)
#define USBH_free(x)  ((void)(x))
#define USBH_memset  memset

#define USBH_Delay   delay_ms

#if defined(CONFIG_USBH_DEBUG)
#define USBH_UsrLog(...)  do { printf(__VA_ARGS__); printf("\r\n"); } while (0)
#define USBH_DbgLog(...)  do { printf(__VA_ARGS__); printf("\r\n"); } while (0)
#define USBH_ErrLog(...)  do { printf(__VA_ARGS__); printf("\r\n"); } while (0)
#else
#define USBH_UsrLog(...)  ((void)0)
#define USBH_DbgLog(...)  ((void)0)
#define USBH_ErrLog(...)  ((void)0)
#endif

#endif
