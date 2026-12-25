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
#include <math.h>

#include "tick.h"
#include "pal/usbh.h"
#include "dev/rc/gamepad_usb.h"
#include "lib/gadget/key_debounce.h"
#include "lib/gadget/key_event.h"
#include "tasks/buzzer.h"
#include "tasks/rc.h"
#include "tasks/safety.h"
#include "tasks/telemetry.h"

#define	RC_SCAN_PERIOD_MS		10u
#define	OTA_BEACON_PERIOD_MS	3000u
#define	RC_KEY_WIDTH			16u
#define	RC_DEADZONE				0.10f
#define	RC_LINK_FRESH_CYC		(500000u * tick_cyc_per_us())

enum rc_key_bit
{
	RC_KEY_SELECT	= (1u << 0),
	RC_KEY_START	= (1u << 3),
};

struct rc_key_def
{
	uint16_t	bit;
	void		(*long_cb)(void);
	void		(*click_cb)(void);
	void		(*double_cb)(void);
};

static const struct key_debounce_cfg db_cfg =
{
	.debounce_press_ms = 50u,
	.debounce_release_ms = 50u,
};

static const struct key_event_cfg ev_cfg =
{
	.double_ms = 400u,
	.long_ms = 2000u,
};

static struct key_debounce_det db_det[RC_KEY_WIDTH];
static struct key_event_det ev_det[RC_KEY_WIDTH];
static uint16_t key_mask;
static int ota_mode;
static uint32_t key_scan_deadline;
static uint32_t ota_beacon_deadline;
static struct rc_snapshot snap;

int ota_enabled(void)
{
	return ota_mode;
}

static void ota_toggle(void)
{
	if (ota_mode)
	{
		ota_mode = 0;
	}
	else
	{
		if (safety_ever_armed())
		{
			return;
		}

		ota_mode = 1;
		ota_beacon_deadline = tick_get();
	}
}

static const struct rc_key_def key_def[RC_KEY_WIDTH] =
{
	[0] = { .bit = RC_KEY_SELECT,	.long_cb = ota_toggle },
	[3] = { .bit = RC_KEY_START,	.long_cb = safety_arm_request,	.click_cb = safety_disarm_request },
};

void rc_init(void)
{
	uint8_t i;

	key_mask = 0u;

	for (i = 0u; RC_KEY_WIDTH > i; i++)
	{
		key_debounce_init(&db_det[i], &db_cfg);
		key_event_init(&ev_det[i], &ev_cfg);

		if ((NULL != key_def[i].long_cb) || (NULL != key_def[i].click_cb) || (NULL != key_def[i].double_cb))
		{
			key_mask |= key_def[i].bit;
		}
	}

	snap.roll_cmd = 0.0f;
	snap.pitch_cmd = 0.0f;
	snap.yaw_rate_cmd = 0.0f;
	snap.climb_rate_cmd = 0.0f;
	snap.attached = 0u;
	snap.link_ok = 0u;
	snap.sequence = 0u;
	snap.ts_cyc = 0u;

	ota_mode = 0;
	key_scan_deadline = tick_get();
	ota_beacon_deadline = tick_get();
}

static void key_scan(uint16_t keys)
{
	uint32_t now = tick_get();
	uint16_t m = key_mask;

	while (m)
	{
		uint8_t idx = (uint8_t)__builtin_ctz(m);
		int raw = (int)((keys >> idx) & 1u);
		//	手柄按键消抖
		int stable = key_debounce_update(&db_det[idx], raw, now);
		//	手柄按键事件序列化
		enum key_event ev = key_event_update(&ev_det[idx], stable, now);

		switch (ev)
		{
		case KEY_EVENT_SINGLE_CLICK:
			if (NULL != key_def[idx].click_cb)
			{
				key_def[idx].click_cb();
			}
			break;

		case KEY_EVENT_DOUBLE_CLICK:
			if (NULL != key_def[idx].double_cb)
			{
				key_def[idx].double_cb();
			}
			break;

		case KEY_EVENT_LONG_PRESS:
			if (NULL != key_def[idx].long_cb)
			{
				key_def[idx].long_cb();
			}
			break;

		default:
			break;
		}

		m &= (uint16_t)(m - 1u);
	}
}

static void key_reset(void)
{
	uint8_t i;

	for (i = 0u; RC_KEY_WIDTH > i; i++)
	{
		key_debounce_init(&db_det[i], &db_cfg);
		key_event_init(&ev_det[i], &ev_cfg);
	}
}

static float rc_axis_shape(float v)
{
	float	a = fabsf(v);

	if (RC_DEADZONE >= a)
	{
		return 0.0f;
	}

	a = (a - RC_DEADZONE) / (1.0f - RC_DEADZONE);

	return (v < 0.0f) ? -a : a;
}

void rc_poll(const struct usbh_bus *b)
{
	const struct gamepad_usb_snapshot *gs;

	if (ota_mode && tick_expired(ota_beacon_deadline))
	{
		(void)buzzer_play(BUZZ_OTA_BEACON);
		ota_beacon_deadline = tick_get() + OTA_BEACON_PERIOD_MS;
	}

	usbh_bus_poll(b);

	if (!tick_expired(key_scan_deadline))
	{
		return;
	}

	key_scan_deadline = tick_get() + RC_SCAN_PERIOD_MS;

	gs = gamepad_usb_snapshot_peek();

	snap.attached = gs->attached;
	snap.sequence = gs->sequence;
	snap.ts_cyc = gs->ts_cyc;

	snap.link_ok = (0u != snap.sequence)
		&& (0u != snap.attached)
		&& (RC_LINK_FRESH_CYC > (tick_get_cyc() - snap.ts_cyc));

	if (snap.link_ok)
	{
		key_scan(gs->dat.keys);
	}
	else
	{
		key_reset();
	}

	snap.roll_cmd = snap.link_ok ? rc_axis_shape(((float)gs->dat.lx - 127.0f) / 128.0f) : 0.0f;
	snap.pitch_cmd = snap.link_ok ? rc_axis_shape(((float)gs->dat.ly - 127.0f) / 128.0f) : 0.0f;
	snap.yaw_rate_cmd = snap.link_ok ? rc_axis_shape(((float)gs->dat.rx - 127.0f) / 128.0f) : 0.0f;
	snap.climb_rate_cmd = snap.link_ok ? rc_axis_shape((127.0f - (float)gs->dat.ry) / 128.0f) : 0.0f;

	(void)telemetry_feed_flt(TLM_CH_RC_ROLL_CMD, snap.roll_cmd);
	(void)telemetry_feed_flt(TLM_CH_RC_PITCH_CMD, snap.pitch_cmd);
	(void)telemetry_feed_flt(TLM_CH_RC_YAW_RATE_CMD, snap.yaw_rate_cmd);
	(void)telemetry_feed_flt(TLM_CH_RC_CLIMB_RATE_CMD, snap.climb_rate_cmd);
}

const struct rc_snapshot *rc_snapshot_peek(void)
{
	return &snap;
}
