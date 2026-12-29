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

#include <math.h>
#include "lib/pid.h"
#include "lib/app_math.h"

void pid_reset(struct pid_state *st)
{
	st->integral = 0.0f;
	st->output = 0.0f;
}

float pid_update(struct pid_state *st, const struct pid_config *cfg,
		float target, float measured, float dt_s, int integrating)
{
	float	err;
	float	out;

	if (isnan(dt_s) || dt_s <= 0.0f)
	{
		return st->output;
	}

	err = target - measured;

	if (integrating)
	{
		st->integral = constrainf(st->integral + err * dt_s,
				-cfg->integral_limit, cfg->integral_limit);
	}
	else
	{
		st->integral = 0.0f;
	}

	out = constrainf(cfg->kp * err + cfg->ki * st->integral,
			-cfg->output_limit, cfg->output_limit);
	st->output = out;

	return out;
}
