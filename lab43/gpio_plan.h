#ifndef PX_GPIO_PLAN_H
#define PX_GPIO_PLAN_H
#include <stdint.h>
struct px_gpio_ops {
 void *ctx;
 void (*out_set)(void *,unsigned,uint32_t);
 void (*out_clear)(void *,unsigned,uint32_t);
 void (*oe_set)(void *,unsigned,uint32_t);
 void (*oe_clear)(void *,unsigned,uint32_t);
};
/* Only an emulator register diagnostic. No board capability is inferred. */
struct px_gpio {struct px_gpio_ops io; uint32_t bits[4],data,tl; unsigned bank; int active,ready;};
int px_gpio_init(struct px_gpio *,struct px_gpio_ops,unsigned port);
void px_gpio_release(struct px_gpio *);
int px_gpio_drive(struct px_gpio *,int grant,unsigned nibble);
int px_gpio_ack(struct px_gpio *,int grant,unsigned tr);
#endif
