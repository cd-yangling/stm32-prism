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

#include "subsys/tty.h"
#include "tasks/tuning.h"
#include "tasks/telemetry.h"
#include "tasks/est.h"
#include "tasks/imu.h"
#include "tasks/buzzer.h"
#include "tasks/motor_test.h"
#include "control/attitude_control.h"
#include "control/altitude_control.h"
#include "lib/btproto.h"
#include "lib/btull/bttune.h"
#include "lib/gadget/util.h"

static struct btproto	proto;

static const struct tune_tab *const tune_tabs[] =
{
	&telemetry_tune_tab,
	&imu_tune_tab,
	&est_tune_tab,
	&attitude_tune_tab,
	&altitude_tune_tab,
#if defined(CONFIG_MOTOR_TEST)
	&motor_test_tune_tab,
#endif
};


static void tune_set_handle(const struct btproto_rec *r, struct tty *bt)
{
	unsigned char	out[BTTUNE_OUT_MAX];
	int				len;

	(void)bttune_set_apply(r, tune_tabs, ARRAY_SIZE(tune_tabs));
	(void)buzzer_play(BUZZ_TUNE);
	len = bttune_set_ack_build(out, tune_tabs, ARRAY_SIZE(tune_tabs));

	if (0 < len)
	{
		tty_write(bt, out, len);
	}
}

static void tune_get_handle(const struct btproto_rec *r, struct tty *bt)
{
	unsigned char	out[BTTUNE_OUT_MAX];
	int				len;

	(void)r;
	len = bttune_get_ack_build(out, tune_tabs, ARRAY_SIZE(tune_tabs));

	if (0 < len)
	{
		tty_write(bt, out, len);
	}
}

void tuning_init(void)
{
	btproto_init(&proto);
}

void tuning_poll(struct tty *bt)
{
	unsigned char	chunk[64];
	int				n;

	while (0 < (n = tty_read(bt, chunk, sizeof(chunk))))
	{
		btproto_feed(&proto, chunk, (unsigned short)n);
	}

	while (NULL != btproto_peek(&proto))
	{
		const struct btproto_rec	*r = btproto_peek(&proto);

		switch (bttune_kind(r))
		{
			case BTTUNE_KIND_SET:
				tune_set_handle(r, bt);
				break;

			case BTTUNE_KIND_GET:
				tune_get_handle(r, bt);
				break;

			default:
				break;
		}

		btproto_advance(&proto);
	}
}
