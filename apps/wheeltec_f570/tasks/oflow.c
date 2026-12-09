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
#include "dev/sensor/lc307.h"
#include "tasks/telemetry.h"
#include "tasks/oflow.h"

void oflow_init(void)
{
}

void oflow_poll(struct lc307 *s)
{
	const struct lc307_rec *rec;

	lc307_feed(s);

	while (NULL != (rec = lc307_peek(s)))
	{
		telemetry_feed(TLM_CH_OFLOW_FX_RAD, (int32_t)(lc307_flow_rad(rec->flowx, rec->dt_us) * 1000.0f));
		telemetry_feed(TLM_CH_OFLOW_FY_RAD, (int32_t)(lc307_flow_rad(rec->flowy, rec->dt_us) * 1000.0f));
		lc307_advance(s);
	}
}
