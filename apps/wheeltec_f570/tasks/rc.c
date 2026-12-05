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


#include <stdint.h>
#include <stddef.h>

#include "tick.h"
#include "pal/usbh.h"
#include "dev/rc/gamepad_usb.h"
#include "tasks/buzzer.h"
#include "tasks/rc.h"

#define	RC_SCAN_MS		10u
#define	RC_LONG_CNT		100u
#define	RC_KEY_WIDTH	16u

enum rc_key_bit
{
	RC_KEY_SELECT = (1u << 0),
};

struct rc_key_def
{
	uint16_t	bit;
	void		(*long_cb)(void);
};

struct rc_key_state
{
	uint8_t		hold;
	uint8_t		fired;
};

static struct rc_key_state key_state[RC_KEY_WIDTH];
static uint16_t key_mask;
static int ota_mode;
static uint32_t scan_deadline;

int ota_enabled(void)
{
	return ota_mode;
}

static void ota_toggle(void)
{
	if (ota_mode)
	{
		ota_mode = 0;
		(void)buzzer_play(BUZZ_OTA_OUT);
	}
	else
	{
		ota_mode = 1;
		(void)buzzer_play(BUZZ_OTA_IN);
	}
}

static const struct rc_key_def key_def[RC_KEY_WIDTH] =
{
	[0] = { .bit = RC_KEY_SELECT, .long_cb = ota_toggle },
};

void rc_init(void)
{
	uint8_t i;

	key_mask = 0u;

	for (i = 0u; RC_KEY_WIDTH > i; i++)
	{
		key_state[i].hold = 0u;
		key_state[i].fired = 0u;

		if (NULL != key_def[i].long_cb)
		{
			key_mask |= key_def[i].bit;
		}
	}

	ota_mode = 0;
	scan_deadline = tick_get();
}

static void key_scan(uint16_t keys)
{
	uint16_t live = (uint16_t)(keys & key_mask);
	uint16_t dead = (uint16_t)(~keys & key_mask);

	while (live)
	{
		uint8_t idx = (uint8_t)__builtin_ctz(live);
		struct rc_key_state *k = &key_state[idx];

		if (RC_LONG_CNT > k->hold)
		{
			k->hold++;
		}

		if ((RC_LONG_CNT == k->hold) && !k->fired)
		{
			k->fired = 1u;
			key_def[idx].long_cb();
		}

		live &= (uint16_t)(live - 1u);
	}

	while (dead)
	{
		uint8_t idx = (uint8_t)__builtin_ctz(dead);

		key_state[idx].hold = 0u;
		key_state[idx].fired = 0u;
		dead &= (uint16_t)(dead - 1u);
	}
}

void rc_poll(const struct usbh_bus *b)
{
	struct gamepad_usb_dat dat;

	usbh_bus_poll(b);

	if (!tick_expired(scan_deadline))
	{
		return;
	}

	scan_deadline = tick_get() + RC_SCAN_MS;

	dat = gamepad_usb_get();
	key_scan(dat.keys);
}
