#include "traffic_light.h"
#include "main.h"


/* ---------- Конфигурация ---------- */
#define T_RED_MS          30000u
#define T_RED_YELLOW_MS   2000u
#define T_GREEN_MS        120000u
#define T_GREEN_BLINK_MS  3000u   /* длительность мигающего зелёного */
#define T_YELLOW_MS       3000u

#define T_FLASH_HALF_MS   500u    /* полупериод мигания (аварийный жёлтый) */
#define T_GREEN_HALF_MS   500u    /* полупериод мигания зелёного */
#define T_GREEN_BLINK_TAIL_MS 10u /* чтобы зелёный гарантированно погас к концу */


typedef struct {
    bool       red;
    bool       yellow;
    bool       green;
    bool       blink;         /* мигать ли основным цветом */
    uint32_t   duration_ms;
    tl_state_t next;
} tl_state_desc_t;

static const tl_state_desc_t kStateTable[TL_STATE_COUNT] = {
    /* TL_STATE_RED         */ { true,  false, false, false, T_RED_MS,         TL_STATE_RED_YELLOW },
    /* TL_STATE_RED_YELLOW  */ { true,  true,  false, false, T_RED_YELLOW_MS,  TL_STATE_GREEN      },
    /* TL_STATE_GREEN       */ { false, false, true,  false, T_GREEN_MS,       TL_STATE_GREEN_BLINK},
    /* TL_STATE_GREEN_BLINK */ { false, false, true,  true,  T_GREEN_BLINK_MS, TL_STATE_YELLOW     },
    /* TL_STATE_YELLOW      */ { false, true,  false, false, T_YELLOW_MS,      TL_STATE_RED        },

};


void TL_SetOutputs(bool r, bool y, bool g);
uint32_t HAL_GetTick(void);


static void TL_EnterState(traffic_light_t *tl, tl_state_t s, uint32_t now_ms)
{
    const tl_state_desc_t *d = &kStateTable[s];

    tl->state          = s;
    tl->state_start_ms = now_ms;
    tl->blink_last_ms  = now_ms;
    tl->blink_on       = false;

    if (d->blink) {
        /* начинаем с "погашено", затем TL_UpdateNormal зажжёт */
        TL_SetOutputs(d->red, d->yellow, false);
    } else {
        TL_SetOutputs(d->red, d->yellow, d->green);
    }
}


static void TL_EnterMode(traffic_light_t *tl, tl_mode_t mode, uint32_t now_ms)
{
    tl->mode           = mode;
    tl->blink_last_ms  = now_ms;
    tl->blink_on       = false;

    if (mode == TL_MODE_FLASH_YELLOW) {
        TL_SetOutputs(false, false, false);

    }
}


static void TL_UpdateFlashYellow(traffic_light_t *tl, uint32_t now_ms)
{
    if ((now_ms - tl->blink_last_ms) >= T_FLASH_HALF_MS) {
        tl->blink_last_ms = now_ms;
        tl->blink_on      = !tl->blink_on;
        TL_SetOutputs(false, tl->blink_on, false);
    }
}


static void TL_UpdateNormal(traffic_light_t *tl, uint32_t now_ms)
{
    const tl_state_desc_t *d = &kStateTable[tl->state];
    uint32_t elapsed = now_ms - tl->state_start_ms;

    uint32_t duration_ms = d->duration_ms; 

    if (tl->force_red == 1) {
        if (tl->state == TL_STATE_RED){
            duration_ms = 5*60000;
        }
        if (tl->state == TL_STATE_GREEN) {
            duration_ms = 200;
        }        
    }

    if (tl->force_green == 1) {
        if (tl->state == TL_STATE_GREEN) {
            duration_ms = 5*60000;
        }
        if (tl->state == TL_STATE_RED){
            duration_ms = 200;
        }        
    }

    if (tl->force_change == 1) {
        if ((tl->state == TL_STATE_GREEN) || (tl->state == TL_STATE_RED)){
            duration_ms = 200;
            tl->force_change = 0;
        }        
    }

    if (d->blink) {
        if ((now_ms - tl->blink_last_ms) >= T_GREEN_HALF_MS) {
            tl->blink_last_ms = now_ms;
            tl->blink_on      = !tl->blink_on;
            TL_SetOutputs(d->red, d->yellow, tl->blink_on);
        }
        if ((tl->blink_on == 0) && (elapsed + T_GREEN_BLINK_TAIL_MS >= duration_ms)) {
            TL_EnterState(tl, d->next, now_ms);
        }

    } else if (elapsed >= duration_ms) {
        if (tl->force_red == 1) {
            tl->force_red = 0;
        }

        if (tl->force_green == 1) {
            tl->force_green = 0;
        }        
        TL_EnterState(tl, d->next, now_ms);
    }
}




void TL_Init(traffic_light_t *tl)
{
    uint32_t now_ms = HAL_GetTick();
    TL_EnterMode(tl, TL_MODE_NORMAL, now_ms);
    TL_EnterState(tl, TL_STATE_RED, now_ms);
}

void TL_SetMode(traffic_light_t *tl, tl_mode_t mode, uint32_t now_ms)
{
    if (tl->mode == mode) {
        return;
    }

    if (mode == TL_MODE_RED)  {
        tl->force_red = 1;
        tl->force_green = 0;    
    } else if (mode == TL_MODE_GREEN) {
        tl->force_red = 0;
        tl->force_green = 1;     
    } else {
        if ((tl->mode == TL_MODE_GREEN) || (tl->mode == TL_MODE_RED)) {
            tl->force_change = 1;
        }
    }
    TL_EnterMode(tl, mode, now_ms);
}

void TL_Update(traffic_light_t *tl, uint32_t now_ms)
{
    switch (tl->mode) {
        case TL_MODE_NORMAL:
        case TL_MODE_GREEN:
        case TL_MODE_RED:
            TL_UpdateNormal(tl, now_ms);     
            break;

        case TL_MODE_FLASH_YELLOW: 
            TL_UpdateFlashYellow(tl, now_ms); 
            break;
        

        default:
        break;
    }
}