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
#include "control/motor_alloc.h"
#include "dev/esc.h"
#include "lib/app_math.h"

static float motor_front(int id)
{
	switch (id)
	{
	case MOTOR_FR:
	case MOTOR_FL:
		return 1.0f;

	default:
		return -1.0f;
	}
}

static float motor_right(int id)
{
	switch (id)
	{
	case MOTOR_FR:
	case MOTOR_BR:
		return 1.0f;

	default:
		return -1.0f;
	}
}

static float motor_cw(int id, const struct esc_desc *e)
{
	switch (id)
	{
	case MOTOR_FR:
		return esc_motor_fr_cw(e);

	case MOTOR_BR:
		return esc_motor_br_cw(e);

	case MOTOR_FL:
		return esc_motor_fl_cw(e);

	default:
		return esc_motor_bl_cw(e);
	}
}

static float motor_rp(int id, float roll, float pitch)
{
	return motor_front(id) * pitch - motor_right(id) * roll;
}

static float motor_yaw(int id, const struct esc_desc *e, float yaw)
{
	return -motor_cw(id, e) * yaw;
}

void motor_alloc_apply(const struct esc_desc *e, float throttle, float roll,
		float pitch, float yaw, float minimum, float maximum, float margin,
		float motor[])
{
	float	rp[MOTOR_COUNT];
	float	rp_scale	= 1.0f;
	float	yaw_scale	= 1.0f;
	float	room_up;
	float	room_dn;
	float	rp_up;
	float	rp_dn;

	throttle = constrainf(throttle, minimum, maximum);

	room_up = maximum - throttle;
	room_dn = throttle - minimum;
	rp_up = fminf(room_up, margin);
	rp_dn = fminf(room_dn, margin);

	for (int i = 0; MOTOR_COUNT > i; i++)
	{
		rp[i] = motor_rp(i, roll, pitch);

		if ((0.0f < rp[i]) && (rp[i] * rp_scale > rp_up))
		{
			rp_scale = rp_up / rp[i];
		}
		else if ((0.0f > rp[i]) && (-rp[i] * rp_scale > rp_dn))
		{
			rp_scale = rp_dn / -rp[i];
		}
	}

	for (int i = 0; MOTOR_COUNT > i; i++)
	{
		float	yaw_delta	= motor_yaw(i, e, yaw);
		float	used		= rp_scale * rp[i];
		float	left;

		if (0.0f < yaw_delta)
		{
			left = rp_up - used;

			if (0.0f > left)
			{
				left = 0.0f;
			}

			if (yaw_delta * yaw_scale > left)
			{
				yaw_scale = left / yaw_delta;
			}
		}
		else if (0.0f > yaw_delta)
		{
			left = rp_dn + used;

			if (0.0f > left)
			{
				left = 0.0f;
			}

			if (-yaw_delta * yaw_scale > left)
			{
				yaw_scale = left / -yaw_delta;
			}
		}
	}

	for (int i = 0; MOTOR_COUNT > i; i++)
	{
		motor[i] = constrainf(throttle + rp_scale * rp[i]
				+ yaw_scale * motor_yaw(i, e, yaw), minimum, maximum);
	}
}
