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
#include "dev/sensor/stp23l.h"
#include "tasks/telemetry.h"
#include "tasks/laser.h"

void laser_init(void)
{
}

void laser_poll(struct stp23l *s)
{
	const struct stp23l_rec *rec;

	stp23l_feed(s);

	while (NULL != (rec = stp23l_peek(s)))
	{
		long sum = 0;
		unsigned int n;

		for (n = 0u; 12u > n; n++)
		{
			sum += rec->dist_mm[n];
		}

		telemetry_feed_int(TLM_CH_LASER_DIST_MM, (int32_t)(sum / 12));
		stp23l_advance(s);
	}
}
