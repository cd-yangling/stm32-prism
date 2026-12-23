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
#include <errno.h>
#include "tick.h"
#include "pal/pin.h"
#include "lib/gadget/fifo.h"
#include "tasks/buzzer.h"

#define	BUZZ_QUEUE_LEN		16u
#define	BUZZ_ALARM_ON_MS	500u
#define	BUZZ_ALARM_OFF_MS	500u

struct buzzer_pattern
{
	uint16_t	on_ms;
	uint16_t	off_ms;
	uint8_t		repeat;
};

static const struct buzzer_pattern boot_seq[] =
{
	{200u, 0u, 1u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern ok_seq[] =
{
	{50u, 50u, 1u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern fail_seq[] =
{
	{50u, 50u, 2u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern ota_in_seq[] =
{
	{50u, 50u, 2u},
	{200u, 0u, 1u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern ota_out_seq[] =
{
	{200u, 0u, 1u},
	{50u, 50u, 2u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern imu_fail_seq[] =
{
	{50u, 50u, 5u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern tune_seq[] =
{
	{300u, 0u, 1u},
	{0u, 0u, 0u},
};

static const struct buzzer_pattern *const buzz_tab[] =
{
	[BUZZ_BOOT]		= boot_seq,
	[BUZZ_OK]		= ok_seq,
	[BUZZ_FAIL]		= fail_seq,
	[BUZZ_OTA_IN]	= ota_in_seq,
	[BUZZ_OTA_OUT]	= ota_out_seq,
	[BUZZ_IMU_FAIL]	= imu_fail_seq,
	[BUZZ_TUNE]		= tune_seq,
};

enum buzzer_state
{
	BUZZ_STATE_IDLE,
	BUZZ_STATE_ON,
	BUZZ_STATE_OFF,
};

static struct fifo beep_que;
static uint8_t beep_buf[BUZZ_QUEUE_LEN];
static enum buzzer_state state;
static const struct buzzer_pattern *seg;
static uint8_t repeat_left;
static uint8_t alarm_latch;
static uint32_t deadline;

void buzzer_init(void)
{
	(void)fifo_init(&beep_que, beep_buf, BUZZ_QUEUE_LEN);
	state = BUZZ_STATE_IDLE;
	seg = NULL;
	alarm_latch = 0u;
	deadline = tick_get();
}

int buzzer_play(enum buzzer_beep b)
{
	if (alarm_latch)
	{
		return -EBUSY;
	}

	if (0 > fifo_putc(&beep_que, (uint8_t)b))
	{
		return -EAGAIN;
	}

	return 0;
}

void buzzer_alarm(void)
{
	(void)fifo_init(&beep_que, beep_buf, BUZZ_QUEUE_LEN);
	alarm_latch = 1u;
	state = BUZZ_STATE_IDLE;
	deadline = tick_get();
}

void buzzer_poll(const struct pin_desc *buzzer)
{
	if (!tick_expired(deadline))
	{
		return;
	}

	if (alarm_latch)
	{
		if (BUZZ_STATE_ON == state)
		{
			pin_set(buzzer, 0u);
			state = BUZZ_STATE_OFF;
			deadline = tick_get() + BUZZ_ALARM_OFF_MS;
		}
		else
		{
			pin_set(buzzer, 1u);
			state = BUZZ_STATE_ON;
			deadline = tick_get() + BUZZ_ALARM_ON_MS;
		}

		return;
	}

	switch (state)
	{
	case BUZZ_STATE_IDLE:
	{
		int c = fifo_getc(&beep_que);

		if (0 > c)
		{
			deadline = tick_get();
			break;
		}

		seg = buzz_tab[c];
		repeat_left = seg->repeat;
		pin_set(buzzer, 1u);
		state = BUZZ_STATE_ON;
		deadline = tick_get() + seg->on_ms;
		break;
	}

	case BUZZ_STATE_ON:
		pin_set(buzzer, 0u);
		repeat_left--;

		if (0u < repeat_left)
		{
			state = BUZZ_STATE_OFF;
			deadline = tick_get() + seg->off_ms;
			break;
		}

		seg++;

		if (0u == seg->on_ms)
		{
			state = BUZZ_STATE_IDLE;
			deadline = tick_get();
			break;
		}

		repeat_left = seg->repeat;
		pin_set(buzzer, 1u);
		state = BUZZ_STATE_ON;
		deadline = tick_get() + seg->on_ms;
		break;

	case BUZZ_STATE_OFF:
		pin_set(buzzer, 1u);
		state = BUZZ_STATE_ON;
		deadline = tick_get() + seg->on_ms;
		break;
	}
}

