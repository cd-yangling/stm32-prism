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



#include <stddef.h>
#include <stdint.h>
#include "tick.h"
#include "dev/sensor/stp23l.h"
#include "tasks/telemetry.h"
#include "tasks/laser.h"

#define	LASER_FRESH_CYC		(300000u * tick_cyc_per_us())

static struct laser_snapshot snap;

static short median_of_12(const short *v)
{
	short	t[12];
	unsigned int	i;
	unsigned int	j;

	for (i = 0u; 12u > i; i++)
	{
		t[i] = v[i];
	}

	for (i = 1u; 12u > i; i++)
	{
		short	key = t[i];

		for (j = i; (0u < j) && (key < t[j - 1u]); j--)
		{
			t[j] = t[j - 1u];
		}

		t[j] = key;
	}

	return t[5];
}

void laser_init(void)
{
}

void laser_poll(struct stp23l *s)
{
	const struct stp23l_rec *rec;

	stp23l_feed(s);

	while (NULL != (rec = stp23l_peek(s)))
	{
		snap.median_mm = median_of_12(rec->dist_mm);
		snap.ts_cyc = rec->ts;
		snap.sequence++;

		(void)telemetry_feed_int(TLM_CH_LASER_DIST_MM, (int32_t)snap.median_mm);
		stp23l_advance(s);
	}

	snap.link_ok = (0u != snap.sequence)
		&& (LASER_FRESH_CYC > (tick_get_cyc() - snap.ts_cyc));
}

const struct laser_snapshot *laser_snapshot_peek(void)
{
	return &snap;
}
