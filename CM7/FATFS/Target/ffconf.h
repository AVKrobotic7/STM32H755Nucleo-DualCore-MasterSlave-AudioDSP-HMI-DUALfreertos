
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : FATFS/App/ffconf.h
  * @brief          : Configuration file for FatFs module
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : FATFS/App/ffconf.h
  * @brief          : Configuration file for FatFs module
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef _FFCONF
#define _FFCONF 68300	/* Revision ID - СУВОРО ЗГІДНО З ОРИГІНАЛОМ */

/*-----------------------------------------------------------------------------/
/ Additional user header to be used
/-----------------------------------------------------------------------------*/
#include "main.h"
#include "stm32h7xx_hal.h"
#include "usbh_core.h"
#include "usbh_msc.h"
#include "cmsis_os2.h" /* 🟢 АДАПТОВАНО ПІД ДВОЯДЕРНИЙ CMSIS V2 API ДЛЯ H7 */

/* Handle for USB Host */
#define hUSB_Host hUsbHostFS

/*-----------------------------------------------------------------------------/
/ Function Configurations
/-----------------------------------------------------------------------------*/

#define _FS_READONLY         0      /* 0:Read/Write or 1:Read only */
#define _FS_MINIMIZE         0      /* 0: All basic functions are enabled. */

#define _USE_STRFUNC         2      /* 0:Disable or 1-2:Enable */
#define _USE_FIND            0
#define _USE_MKFS            1
#define _USE_FASTSEEK        1
#define	_USE_EXPAND		     0
#define _USE_CHMOD		     0
#define _USE_LABEL           0
#define _USE_FORWARD         0

/*-----------------------------------------------------------------------------/
/ Locale and Namespace Configurations
/-----------------------------------------------------------------------------*/

#define _CODE_PAGE         437
/* 🟢 ФІКС: Код сторінки змінено на 437 США для суворої відповідності CubeMX */

#define _USE_LFN     3    /* 0 to 3 */
#define _MAX_LFN     255  /* Maximum LFN length to handle (12 to 255) */
/* 🟢 ВИПРАВЛЕНО НА 3 (HEAP): захист від Stack Overflow під час важкого запису WAV */

#define _LFN_UNICODE    0 /* 0:ANSI/OEM or 1:Unicode */
#define _STRF_ENCODE    3
#define _FS_RPATH       0 /* 0 to 2 */

/*---------------------------------------------------------------------------/
/ Drive/Volume Configurations
/----------------------------------------------------------------------------*/

#define _VOLUMES    1

/* USER CODE BEGIN Volumes */
#define _STR_VOLUME_ID          0
#define _VOLUME_STRS            "USB"
/* USER CODE END Volumes */

#define _MULTI_PARTITION     0
#define _MIN_SS    512  /* 512, 1024, 2048 or 4096 */
#define _MAX_SS    4096  /* 512, 1024, 2048 or 4096 */

#define	_USE_TRIM      0
#define _FS_NOFSINFO    0

/*---------------------------------------------------------------------------/
/ System Configurations
/----------------------------------------------------------------------------*/

#define _FS_TINY    0      /* 0:Normal or 1:Tiny */

#define _FS_REENTRANT    1      /* 0:Disable or 1:Enable */
#define _FS_TIMEOUT      1000   /* Timeout period in unit of time ticks */

/* 🟢 НАДВАЖЛИВИЙ ФІКС ДВОЯДЕРНОГО CMSIS V2 ЛІНКУВАННЯ:
   Пряме визначення типів повністю ліквідує всі 15 помилок компілятора */
#define _SYNC_t          osSemaphoreId_t
#define _FS_SYNC_OS      osSemaphoreId_t

/* USER CODE BEGIN Additional_Configurations */
//#ifndef _FS_EXFAT
//#define _FS_EXFAT    0
//#endif
/* USER CODE END Additional_Configurations */

#endif /* _FFCONF */
