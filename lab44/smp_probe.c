/* Pixsel Link Lab44: stock SDK dual-core positive control, emulator only. */
#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#if CONFIG_FREERTOS_UNICORE
#error "Lab44 positive control requires normal dual-core FreeRTOS"
#endif

typedef struct {
    TaskHandle_t parent;
    int observed;
} probe_t;

static void probe_task(void *arg)
{
    probe_t *p = arg;
    p->observed = xPortGetCoreID();
    xTaskNotifyGive(p->parent);
    vTaskDelete(NULL);
}

void app_main(void)
{
    static probe_t p[2];
    for (int core = 0; core < 2; ++core) {
        p[core].parent = xTaskGetCurrentTaskHandle();
        p[core].observed = -1;
        if (xTaskCreatePinnedToCore(probe_task, "pl44_probe", 2048,
                                   &p[core], 5, NULL, core) != pdPASS) {
            printf("PL44 SMP FAIL create core %d\n", core);
            return;
        }
        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(3000)) == 0 ||
            p[core].observed != core) {
            printf("PL44 SMP FAIL expected %d observed %d\n", core, p[core].observed);
            return;
        }
        printf("PL44 SMP PASS core %d\n", core);
    }
    printf("PL44 SMP SELFTEST PASS\n");
}
