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

#include "control/attitude_control.h"
#include "tasks/imu.h"
#include "tasks/telemetry.h"
#include "lib/pid.h"
#include "lib/btull/bttune.h"

static struct pid_config	cfg_roll_rate =
{
	.kp				= 85.0f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 700.0f,
};
static struct pid_config	cfg_pitch_rate =
{
	.kp				= 85.0f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 700.0f,
};
static struct pid_config	cfg_yaw_rate =
{
	.kp				= 200.0f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 500.0f,
};
static struct pid_config	cfg_roll_angles =
{
	.kp				= 4.2f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 1.7f,
};
static struct pid_config	cfg_pitch_angles =
{
	.kp				= 4.2f,
	.ki				= 0.0f,
	.integral_limit	= 0.0f,
	.output_limit	= 1.7f,
};

static struct pid_state	st_roll_rate;
static struct pid_state	st_pitch_rate;
static struct pid_state	st_yaw_rate;
static struct pid_state	st_roll_angles;
static struct pid_state	st_pitch_angles;

void attitude_control_reset(void)
{
	pid_reset(&st_roll_rate);
	pid_reset(&st_pitch_rate);
	pid_reset(&st_yaw_rate);
	pid_reset(&st_roll_angles);
	pid_reset(&st_pitch_angles);
}

void attitude_control_update(float roll_target_rad, float pitch_target_rad,
		float yaw_rate_target_rad_s, float *roll, float *pitch, float *yaw)
{
	const struct imu_snapshot *imu = imu_snapshot_peek();
	float	roll_angles_out;
	float	pitch_angles_out;

	roll_angles_out = pid_update(&st_roll_angles, &cfg_roll_angles,
			roll_target_rad, imu->roll_rad, imu->dt_sec, 0);

	pitch_angles_out = pid_update(&st_pitch_angles, &cfg_pitch_angles,
			pitch_target_rad, imu->pitch_rad, imu->dt_sec, 0);

	*roll = pid_update(&st_roll_rate, &cfg_roll_rate,
			roll_angles_out, imu->gx_rads, imu->dt_sec, 0);

	*pitch = pid_update(&st_pitch_rate, &cfg_pitch_rate,
			pitch_angles_out, imu->gy_rads, imu->dt_sec, 0);

	*yaw = pid_update(&st_yaw_rate, &cfg_yaw_rate,
			yaw_rate_target_rad_s, imu->gz_rads, imu->dt_sec, 0);

	(void)telemetry_feed_flt(TLM_CH_CTL_ROLL_RATE_OUT, *roll);
	(void)telemetry_feed_flt(TLM_CH_CTL_PITCH_RATE_OUT, *pitch);
	(void)telemetry_feed_flt(TLM_CH_CTL_YAW_RATE_OUT, *yaw);
	(void)telemetry_feed_flt(TLM_CH_CTL_ROLL_ANGLES_OUT, roll_angles_out);
	(void)telemetry_feed_flt(TLM_CH_CTL_PITCH_ANGLES_OUT, pitch_angles_out);
}

int ctl_roll_rate_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_rate.kp = v;

	return 0;
}

int ctl_roll_rate_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_rate.kp);
}

int ctl_roll_rate_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_rate.output_limit = v;

	return 0;
}

int ctl_roll_rate_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_rate.output_limit);
}

int ctl_pitch_rate_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_rate.kp = v;

	return 0;
}

int ctl_pitch_rate_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_rate.kp);
}

int ctl_pitch_rate_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_rate.output_limit = v;

	return 0;
}

int ctl_pitch_rate_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_rate.output_limit);
}

int ctl_yaw_rate_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_yaw_rate.kp = v;

	return 0;
}

int ctl_yaw_rate_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_yaw_rate.kp);
}

int ctl_yaw_rate_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_yaw_rate.output_limit = v;

	return 0;
}

int ctl_yaw_rate_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_yaw_rate.output_limit);
}

int ctl_roll_angles_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_angles.kp = v;

	return 0;
}

int ctl_roll_angles_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_angles.kp);
}

int ctl_roll_angles_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_angles.output_limit = v;

	return 0;
}

int ctl_roll_angles_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_angles.output_limit);
}

int ctl_pitch_angles_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_angles.kp = v;

	return 0;
}

int ctl_pitch_angles_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_angles.kp);
}

int ctl_pitch_angles_out_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_angles.output_limit = v;

	return 0;
}

int ctl_pitch_angles_out_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_angles.output_limit);
}
int ctl_roll_rate_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_rate.ki = v;

	return 0;
}

int ctl_roll_rate_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_rate.ki);
}

int ctl_roll_rate_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_rate.integral_limit = v;

	return 0;
}

int ctl_roll_rate_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_rate.integral_limit);
}

int ctl_pitch_rate_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_rate.ki = v;

	return 0;
}

int ctl_pitch_rate_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_rate.ki);
}

int ctl_pitch_rate_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_rate.integral_limit = v;

	return 0;
}

int ctl_pitch_rate_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_rate.integral_limit);
}

int ctl_yaw_rate_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_yaw_rate.ki = v;

	return 0;
}

int ctl_yaw_rate_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_yaw_rate.ki);
}

int ctl_yaw_rate_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_yaw_rate.integral_limit = v;

	return 0;
}

int ctl_yaw_rate_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_yaw_rate.integral_limit);
}

int ctl_roll_angles_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_angles.ki = v;

	return 0;
}

int ctl_roll_angles_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_angles.ki);
}

int ctl_roll_angles_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_roll_angles.integral_limit = v;

	return 0;
}

int ctl_roll_angles_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_roll_angles.integral_limit);
}

int ctl_pitch_angles_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_angles.ki = v;

	return 0;
}

int ctl_pitch_angles_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_angles.ki);
}

int ctl_pitch_angles_int_lmt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v))
	{
		return -EINVAL;
	}

	cfg_pitch_angles.integral_limit = v;

	return 0;
}

int ctl_pitch_angles_int_lmt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, cfg_pitch_angles.integral_limit);
}

int ctl_roll_rate_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_roll_rate_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_pitch_rate_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_pitch_rate_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_yaw_rate_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_yaw_rate_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_roll_angles_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_roll_angles_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}

int ctl_pitch_angles_kd_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	return bttune_f32_decode(len, val, 0.0f, 1.0e4f, &v);
}

int ctl_pitch_angles_kd_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, 0.0f);
}
