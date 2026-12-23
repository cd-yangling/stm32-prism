/*                            _ooOoo_
                            o8888888o
                             88" . "88
                             (| -_- |)
                              O\ = /O
                          ____/`---'\____
                        .   ' \\| |// `.
                         / \\||| : |||// \
                       / _||||| -:- |||||- \
                         | | \\\ - /// | |
                       | \_| ''\---/'' | |
                        \ .-\__ `-` ___/-. /
                     ___`. .' /--.--\ `. . __
                  ."" '< `.___\_<|>_/___.' >'"".
                 | | : `- \`.;`\ _ /`;.`/ - ` : | |
                   \ \ `-. \_ __\ /__ _/ .-` / /
           ======`-.____`-.___\_____/___.-`____.-'======
                              `=---='

           .............................................
                    佛祖保佑             永无BUG
            佛曰:
                    写字楼里写字间,写字间里程序员;
                    程序人员写程序,又拿程序换酒钱.
                    酒醒只在网上坐,酒醉还来网下眠;
                    酒醉酒醒日复日,网上网下年复年.
                    但愿老死电脑间,不愿鞠躬老板前;
                    奔驰宝马贵者趣,公交自行程序员.
                    别人笑我忒疯癫,我笑自己命太贱;
                    不见满街漂亮妹,哪个归得程序员?
*/

/* Copyright (C) 2026 YangLing */

#if 0
#include <stddef.h>
#include "board.h"
#include "pal/led.h"
#include "pal/button.h"
#include "subsys/input.h"
#include "die.h"

static const struct led_dev *cycle[3];
static unsigned int idx;
static unsigned int lit = 1;

static void apply(void)
{
	unsigned int i;

	for (i = 0; i < 3; i++)
	{
		if (lit && i == idx)
		{
			led_on(cycle[i]);
		}
		else
		{
			led_off(cycle[i]);
		}
	}
}

static void on_key(const struct input_event *ev, void *user)
{
	(void)user;

	if (INPUT_KEY_1 == ev->code && 0 != ev->value)
	{
		idx = (idx + 1u) % 3u;
		apply();
	}
	else if (INPUT_KEY_2 == ev->code && 0 == ev->value)
	{
		lit = !lit;
		apply();
	}
}

int main(void)
{
	const struct board *bd = &board;
	static struct input_callback cb;

	if (!bd->led_r || !bd->led_g || !bd->led_b || !bd->key1 || !bd->key2)
		die();

	cycle[0] = bd->led_r;
	cycle[1] = bd->led_g;
	cycle[2] = bd->led_b;


	input_callback_init(&cb, on_key, NULL, NULL);
	input_register_callback(&cb);
	apply();

	for (;;)
	{
		button_poll(bd->key1);
		button_poll(bd->key2);
		__asm volatile("wfi");
	}
}
#endif

#include <stdint.h>
#include <stdio.h>
#include "board.h"
#include "pal/button.h"
#include "subsys/console.h"
#include "lib/gadget/key_event.h"
#include "subsys/tty.h"
#include "tick.h"
#include "die.h"

static const struct key_event_cfg ev_cfg =
{
	.double_ms			= 400u,
	.long_ms			= 1000u,
};

static struct key_event_det k1;
static struct key_event_det k2;

static const char *const ev_names[KEY_EVENT_LONG_PRESS + 1u] =
{
	[KEY_EVENT_SINGLE_CLICK]	= "SINGLE_CLICK",
	[KEY_EVENT_DOUBLE_CLICK]	= "DOUBLE_CLICK",
	[KEY_EVENT_LONG_PRESS]		= "LONG_PRESS",
};

static void dispatch(unsigned int key_no, enum key_event ev)
{
	if (KEY_EVENT_NONE == ev)
	{
		return;
	}

	printf("[%u] K%u %s\r\n", tick_get(), key_no, ev_names[ev]);
}

static void feed(struct key_event_det *d, const struct button_dev *btn, unsigned int key_no)
{
	enum key_event ev = key_event_update(d, button_pressed(btn), tick_get());

	dispatch(key_no, ev);
}

int main(void)
{
	const struct board *bd = &board;
	struct tty *con = board.console;

	if (!bd->key1 || !bd->key2 || !con)
		die();

	tty_init(con);
	console_attach(con);
	printf("key_event accept\r\n");

	key_event_init(&k1, &ev_cfg);
	key_event_init(&k2, &ev_cfg);

	for (;;)
	{
		button_poll(bd->key1);
		button_poll(bd->key2);
		feed(&k1, bd->key1, 1u);
		feed(&k2, bd->key2, 2u);
		__asm volatile("wfi");
	}
}
