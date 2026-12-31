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

#include <errno.h>

#include "control/altitude_control.h"
#include "control/hover_thrust.h"
#include "tasks/est.h"
#include "tasks/imu.h"
#include "tasks/battery.h"
#include "lib/pid.h"
#include "lib/app_math.h"
#include "lib/btull/bttune.h"

#define	ALT_TARGET_MAX_M				1.5f
#define	ALT_DT_MAX_S					0.05f

static struct pid_config	cfg_altitude =
{
	.kp				= 3.8888889f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 1.33f,
};
static struct pid_config	cfg_vz =
{
	.kp				= 90.0f,
	.ki				= 12.0f,
	.integral_limit	= 3.75f,
	.output_limit	= 500.0f,
};

static struct pid_state	st_altitude;
static struct pid_state	st_vz;

static float	target_alt;

void altitude_control_reset(void)
{
	pid_reset(&st_altitude);
	pid_reset(&st_vz);
	target_alt = 0.0f;
}

float altitude_control_update(float climb_target_mps)
{
	const struct est_snapshot	*est = est_snapshot_peek();
	const struct imu_snapshot	*imu = imu_snapshot_peek();
	float			dt = imu->dt_sec;
	float			thrust;
	float			corr_vz;
	float			corr;

	if ((0.0f < dt) && (ALT_DT_MAX_S > dt))
	{
		target_alt = constrainf(
				target_alt + climb_target_mps * dt,
				0.0f, ALT_TARGET_MAX_M);
	}

	corr_vz = pid_update(&st_altitude, &cfg_altitude,
			target_alt, est->z_m, dt, 0);

	corr = pid_update(&st_vz, &cfg_vz,
			corr_vz, est->vz_mps, dt, 1);

	thrust = hover_thrust_update((float)battery_get_mv() / 1000.0f, dt)
			+ corr;

	return thrust;
}

int ctl_altitude_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_altitude.kp = v;

	return 0;
}

int ctl_altitude_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_altitude.kp);
}

int ctl_altitude_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_altitude_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_altitude_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_altitude_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_altitude_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_altitude_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_altitude_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_altitude.output_limit = v;

	return 0;
}

int ctl_altitude_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_altitude.output_limit);
}

int ctl_vz_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_vz.kp = v;

	return 0;
}

int ctl_vz_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_vz.kp);
}

int ctl_vz_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_vz.ki = v;

	return 0;
}

int ctl_vz_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_vz.ki);
}

int ctl_vz_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_vz_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_vz_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_vz.integral_limit = v;

	return 0;
}

int ctl_vz_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_vz.integral_limit);
}

int ctl_vz_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_vz.output_limit = v;

	return 0;
}

int ctl_vz_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_vz.output_limit);
}
