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
#include "tick.h"
#include "pal/sensor.h"
#include "app_die.h"
#include "tasks/battery.h"
#include "tasks/buzzer.h"
#include "tasks/telemetry.h"

#define	BAT_VBAT_LOW_MV		10000u
#define	BAT_N_SAMPLE		8u
#define	BAT_SAMPLE_MS		100u
#define	BAT_SLEEP_MS		200u
#define	BAT_CONFIRM			3u

enum battery_state
{
	BAT_STATE_SLEEP,
	BAT_STATE_SUBMIT,
	BAT_STATE_WAIT,
};

static enum battery_state state;
static uint32_t deadline;
static uint32_t sum_mv;
static uint8_t n_try;
static uint8_t n_ok;
static uint32_t last_mv;
static uint8_t low_cnt;

static void group_clear(void)
{
	sum_mv = 0u;
	n_try = 0u;
	n_ok = 0u;
}

void battery_init(void)
{
	state = BAT_STATE_SUBMIT;
	deadline = tick_get();
	low_cnt = 0u;
	group_clear();
}

void battery_poll(const struct sensor *vbat)
{
	struct sensor_value sv;

	if (!tick_expired(deadline))
	{
		return;
	}

	switch (state)
	{
	case BAT_STATE_SUBMIT:
		(void)sensor_submit(vbat);
		state = BAT_STATE_WAIT;
		deadline = tick_get() + BAT_SAMPLE_MS;
		break;

	case BAT_STATE_WAIT:
		n_try++;

		if (0 == sensor_poll(vbat)
			&& 0 == sensor_channel_get(vbat, SENSOR_CHAN_VOLTAGE, &sv))
		{
			sum_mv += (uint32_t)sv.val1 * 1000u + (uint32_t)(sv.val2 / 1000);
			n_ok++;
		}

		if (BAT_N_SAMPLE > n_try)
		{
			state = BAT_STATE_SUBMIT;
			deadline = tick_get();
		}
		else if (0u == n_ok)
		{
			app_die();
		}
		else
		{
			last_mv = sum_mv / n_ok;
			(void)telemetry_feed_int(TLM_CH_VBAT, (int32_t)last_mv);

			if (last_mv < BAT_VBAT_LOW_MV)
			{
				if (BAT_CONFIRM > low_cnt)
				{
					low_cnt++;
				}

				if (BAT_CONFIRM == low_cnt)
				{
					buzzer_alarm();
				}
			}
			else
			{
				low_cnt = 0u;
			}

			state = BAT_STATE_SLEEP;
			deadline = tick_get() + BAT_SLEEP_MS;
		}
		break;

	case BAT_STATE_SLEEP:
		group_clear();
		state = BAT_STATE_SUBMIT;
		deadline = tick_get();
		break;
	}
}

uint32_t battery_get_mv(void)
{
	return last_mv;
}

int battery_vbat_low(void)
{
	return (last_mv < BAT_VBAT_LOW_MV);
}

