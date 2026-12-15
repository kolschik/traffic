#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    TL_STATE_RED = 0,
    TL_STATE_RED_YELLOW,
    TL_STATE_GREEN,
    TL_STATE_GREEN_BLINK,   /* новый: мигающий зелёный */
    TL_STATE_YELLOW,
    TL_STATE_COUNT
} tl_state_t;

typedef enum {
    TL_MODE_NORMAL = 0,
    TL_MODE_FLASH_YELLOW,
    TL_MODE_RED,
    TL_MODE_GREEN,        
} tl_mode_t;

typedef struct {
    tl_mode_t  mode;
    tl_state_t state;
    uint32_t   state_start_ms;

    /* общий таймер мигания — используется и в FLASH_YELLOW, и в GREEN_BLINK */
    uint32_t   blink_last_ms;
    bool       blink_on;

    bool force_change;
    bool force_red;
    bool force_green;
} traffic_light_t;

void TL_Init(traffic_light_t *tl);
void TL_SetMode(traffic_light_t *tl, tl_mode_t mode, uint32_t now_ms);
void TL_Update(traffic_light_t *tl, uint32_t now_ms);