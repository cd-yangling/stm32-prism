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
#include "lib/gadget/util.h"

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

static const struct tune_f32_key tune_f32_keys[] =
{
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_RATE_KP, cfg_roll_rate.kp),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_RATE_KI, cfg_roll_rate.ki),
	TUNE_F32_KEY_FAKE(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_RATE_KD),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_RATE_INT_LMT, cfg_roll_rate.integral_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_RATE_OUT_LMT, cfg_roll_rate.output_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_RATE_KP, cfg_pitch_rate.kp),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_RATE_KI, cfg_pitch_rate.ki),
	TUNE_F32_KEY_FAKE(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_RATE_KD),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_RATE_INT_LMT, cfg_pitch_rate.integral_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_RATE_OUT_LMT, cfg_pitch_rate.output_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_YAW_RATE_KP, cfg_yaw_rate.kp),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_YAW_RATE_KI, cfg_yaw_rate.ki),
	TUNE_F32_KEY_FAKE(0.0f, 1.0e4f, TUNE_K_CTL_YAW_RATE_KD),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_YAW_RATE_INT_LMT, cfg_yaw_rate.integral_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_YAW_RATE_OUT_LMT, cfg_yaw_rate.output_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_ANGLES_KP, cfg_roll_angles.kp),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_ANGLES_KI, cfg_roll_angles.ki),
	TUNE_F32_KEY_FAKE(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_ANGLES_KD),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_ANGLES_INT_LMT, cfg_roll_angles.integral_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_ROLL_ANGLES_OUT_LMT, cfg_roll_angles.output_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_ANGLES_KP, cfg_pitch_angles.kp),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_ANGLES_KI, cfg_pitch_angles.ki),
	TUNE_F32_KEY_FAKE(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_ANGLES_KD),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_ANGLES_INT_LMT, cfg_pitch_angles.integral_limit),
	TUNE_F32_KEY_DATA(0.0f, 1.0e4f, TUNE_K_CTL_PITCH_ANGLES_OUT_LMT, cfg_pitch_angles.output_limit),
};

const struct tune_tab attitude_tune_tab =
{
	.f32_key = tune_f32_keys, .f32_num = ARRAY_SIZE(tune_f32_keys),
};
