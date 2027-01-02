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
#include <errno.h>
#include "tick.h"
#include "dev/esc.h"
#include "lib/btull/bttune.h"
#include "lib/gadget/util.h"
#include "tasks/motor_test.h"
#include "tasks/safety.h"

#if defined(CONFIG_MOTOR_TEST)

#define	MOTOR_TEST_THR_DEFAULT	100u
#define	MOTOR_TEST_PERIOD_MS	5u
#define	MOTOR_TEST_SEL_FR		0u
#define	MOTOR_TEST_SEL_BR		1u
#define	MOTOR_TEST_SEL_FL		2u
#define	MOTOR_TEST_SEL_BL		3u
#define	MOTOR_TEST_SEL_STOP		4u

static uint8_t test_en;
static uint8_t test_sel = MOTOR_TEST_SEL_STOP;
static uint16_t test_thr = MOTOR_TEST_THR_DEFAULT;
static uint32_t test_deadline;
static uint8_t prev_en;
static uint8_t stop_sent = 1u;

static int motor_test_en_apply(uint8_t len, const uint8_t *val)
{
	if ((1u != len) || (1u < val[0]))
	{
		return -EINVAL;
	}

	if ((0u != val[0]) && safety_armed())
	{
		return -EACCES;
	}

	test_en = val[0];
	test_sel = MOTOR_TEST_SEL_STOP;

	return 0;
}

static int motor_test_en_query(uint8_t *buf, unsigned int cap)
{
	if (1u > cap)
	{
		return -EINVAL;
	}

	buf[0] = test_en;

	return 1;
}

void motor_test_init(void)
{
	test_en = 0u;
	test_sel = MOTOR_TEST_SEL_STOP;
	test_thr = MOTOR_TEST_THR_DEFAULT;
	prev_en = 0u;
	stop_sent = 1u;
	test_deadline = tick_get();
}

void motor_test_poll(const struct esc_desc *e)
{
	uint16_t	fr;
	uint16_t	br;
	uint16_t	fl;
	uint16_t	bl;

	if (safety_armed())
	{
		test_en = 0u;
		test_sel = MOTOR_TEST_SEL_STOP;
	}

	if (0u == test_en)
	{
		if ((0u != prev_en) && (0u == stop_sent))
		{
			(void)esc_motors_stop(e);
			stop_sent = 1u;
		}

		prev_en = 0u;

		return;
	}

	prev_en = 1u;
	stop_sent = 0u;

	if (!tick_expired(test_deadline))
	{
		return;
	}

	test_deadline = tick_get() + MOTOR_TEST_PERIOD_MS;

	fr = (MOTOR_TEST_SEL_FR == test_sel) ? test_thr : 0u;
	br = (MOTOR_TEST_SEL_BR == test_sel) ? test_thr : 0u;
	fl = (MOTOR_TEST_SEL_FL == test_sel) ? test_thr : 0u;
	bl = (MOTOR_TEST_SEL_BL == test_sel) ? test_thr : 0u;

	(void)esc_write(e, fr, br, fl, bl);
}

static const struct tune_func_key tune_func_keys[] =
{
	TUNE_FUNC_KEY_DATA(TUNE_K_MOTOR_TEST_EN, motor_test_en_apply, motor_test_en_query),
};

static const struct tune_u8_key tune_u8_keys[] =
{
	TUNE_U8_KEY_DATA(0u, 4u, TUNE_K_MOTOR_TEST_SEL, test_sel),
};

static const struct tune_u16_key tune_u16_keys[] =
{
	TUNE_U16_KEY_DATA(48u, 500u, TUNE_K_MOTOR_TEST_THR, test_thr),
};

const struct tune_tab motor_test_tune_tab =
{
	.u8_key = tune_u8_keys, .u8_num = ARRAY_SIZE(tune_u8_keys),
	.u16_key = tune_u16_keys, .u16_num = ARRAY_SIZE(tune_u16_keys),
	.func_key = tune_func_keys, .func_num = ARRAY_SIZE(tune_func_keys),
};

#endif
