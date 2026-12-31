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

static const struct tune_key_def key_tab[] =
{
	{ TUNE_K_TLM_MASK,					telemetry_mask_apply,			telemetry_mask_query },
	{ TUNE_K_TLM_EN,					telemetry_en_apply,				telemetry_en_query },
	{ TUNE_K_IMU_MAHONY_KP,				imu_mahony_kp_apply,			imu_mahony_kp_query },
	{ TUNE_K_IMU_MAHONY_KI,				imu_mahony_ki_apply,			imu_mahony_ki_query },
	{ TUNE_K_EST_RANGE_DELAY_S,			est_range_delay_apply,			est_range_delay_query },
	{ TUNE_K_EST_K1_Q,					est_k1_q_apply,					est_k1_q_query },
	{ TUNE_K_EST_K1_R,					est_k1_r_apply,					est_k1_r_query },
	{ TUNE_K_EST_K2_Q_VEL,				est_k2_q_vel_apply,				est_k2_q_vel_query },
	{ TUNE_K_EST_K2_Q_BIAS,				est_k2_q_bias_apply,			est_k2_q_bias_query },
	{ TUNE_K_EST_K2_R,					est_k2_r_apply,					est_k2_r_query },
	{ TUNE_K_EST_K3_Q_VEL,				est_k3_q_vel_apply,				est_k3_q_vel_query },
	{ TUNE_K_EST_K3_R,					est_k3_r_apply,					est_k3_r_query },
	{ TUNE_K_EST_OFLOW_RESET,			est_oflow_reset_apply,			est_oflow_reset_query },
	{ TUNE_K_IMU_PT2_BIQUAD_FILTER_EN,	imu_pt2_biquad_filter_en_apply,	imu_pt2_biquad_filter_en_query },
	{ TUNE_K_EST_OFLOW_MIN_ALT,			est_oflow_min_alt_apply,		est_oflow_min_alt_query },
	{ TUNE_K_CTL_ROLL_RATE_KP,			ctl_roll_rate_kp_apply,			ctl_roll_rate_kp_query },
	{ TUNE_K_CTL_ROLL_RATE_KI,			ctl_roll_rate_ki_apply,			ctl_roll_rate_ki_query },
	{ TUNE_K_CTL_ROLL_RATE_KD,			ctl_roll_rate_kd_apply,			ctl_roll_rate_kd_query },
	{ TUNE_K_CTL_ROLL_RATE_INT_LMT,		ctl_roll_rate_int_lmt_apply,	ctl_roll_rate_int_lmt_query },
	{ TUNE_K_CTL_ROLL_RATE_OUT_LMT,		ctl_roll_rate_out_lmt_apply,	ctl_roll_rate_out_lmt_query },
	{ TUNE_K_CTL_PITCH_RATE_KP,			ctl_pitch_rate_kp_apply,		ctl_pitch_rate_kp_query },
	{ TUNE_K_CTL_PITCH_RATE_KI,			ctl_pitch_rate_ki_apply,		ctl_pitch_rate_ki_query },
	{ TUNE_K_CTL_PITCH_RATE_KD,			ctl_pitch_rate_kd_apply,		ctl_pitch_rate_kd_query },
	{ TUNE_K_CTL_PITCH_RATE_INT_LMT,	ctl_pitch_rate_int_lmt_apply,	ctl_pitch_rate_int_lmt_query },
	{ TUNE_K_CTL_PITCH_RATE_OUT_LMT,	ctl_pitch_rate_out_lmt_apply,	ctl_pitch_rate_out_lmt_query },
	{ TUNE_K_CTL_YAW_RATE_KP,			ctl_yaw_rate_kp_apply,			ctl_yaw_rate_kp_query },
	{ TUNE_K_CTL_YAW_RATE_KI,			ctl_yaw_rate_ki_apply,			ctl_yaw_rate_ki_query },
	{ TUNE_K_CTL_YAW_RATE_KD,			ctl_yaw_rate_kd_apply,			ctl_yaw_rate_kd_query },
	{ TUNE_K_CTL_YAW_RATE_INT_LMT,		ctl_yaw_rate_int_lmt_apply,		ctl_yaw_rate_int_lmt_query },
	{ TUNE_K_CTL_YAW_RATE_OUT_LMT,		ctl_yaw_rate_out_lmt_apply,		ctl_yaw_rate_out_lmt_query },
	{ TUNE_K_CTL_ROLL_ANGLES_KP,		ctl_roll_angles_kp_apply,		ctl_roll_angles_kp_query },
	{ TUNE_K_CTL_ROLL_ANGLES_KI,		ctl_roll_angles_ki_apply,		ctl_roll_angles_ki_query },
	{ TUNE_K_CTL_ROLL_ANGLES_KD,		ctl_roll_angles_kd_apply,		ctl_roll_angles_kd_query },
	{ TUNE_K_CTL_ROLL_ANGLES_INT_LMT,	ctl_roll_angles_int_lmt_apply,	ctl_roll_angles_int_lmt_query },
	{ TUNE_K_CTL_ROLL_ANGLES_OUT_LMT,	ctl_roll_angles_out_lmt_apply,	ctl_roll_angles_out_lmt_query },
	{ TUNE_K_CTL_PITCH_ANGLES_KP,		ctl_pitch_angles_kp_apply,		ctl_pitch_angles_kp_query },
	{ TUNE_K_CTL_PITCH_ANGLES_KI,		ctl_pitch_angles_ki_apply,		ctl_pitch_angles_ki_query },
	{ TUNE_K_CTL_PITCH_ANGLES_KD,		ctl_pitch_angles_kd_apply,		ctl_pitch_angles_kd_query },
	{ TUNE_K_CTL_PITCH_ANGLES_INT_LMT,	ctl_pitch_angles_int_lmt_apply,	ctl_pitch_angles_int_lmt_query },
	{ TUNE_K_CTL_PITCH_ANGLES_OUT_LMT,	ctl_pitch_angles_out_lmt_apply,	ctl_pitch_angles_out_lmt_query },
	{ TUNE_K_CTL_ALTITUDE_KP,			ctl_altitude_kp_apply,			ctl_altitude_kp_query },
	{ TUNE_K_CTL_ALTITUDE_KI,			ctl_altitude_ki_apply,			ctl_altitude_ki_query },
	{ TUNE_K_CTL_ALTITUDE_KD,			ctl_altitude_kd_apply,			ctl_altitude_kd_query },
	{ TUNE_K_CTL_ALTITUDE_INT_LMT,		ctl_altitude_int_lmt_apply,		ctl_altitude_int_lmt_query },
	{ TUNE_K_CTL_ALTITUDE_OUT_LMT,		ctl_altitude_out_lmt_apply,		ctl_altitude_out_lmt_query },
	{ TUNE_K_CTL_VZ_KP,					ctl_vz_kp_apply,				ctl_vz_kp_query },
	{ TUNE_K_CTL_VZ_KI,					ctl_vz_ki_apply,				ctl_vz_ki_query },
	{ TUNE_K_CTL_VZ_KD,					ctl_vz_kd_apply,				ctl_vz_kd_query },
	{ TUNE_K_CTL_VZ_INT_LMT,			ctl_vz_int_lmt_apply,			ctl_vz_int_lmt_query },
	{ TUNE_K_CTL_VZ_OUT_LMT,			ctl_vz_out_lmt_apply,			ctl_vz_out_lmt_query },
#if defined(CONFIG_MOTOR_TEST)
	{ TUNE_K_MOTOR_TEST_EN,				motor_test_en_apply,			motor_test_en_query },
	{ TUNE_K_MOTOR_TEST_SEL,			motor_test_sel_apply,			motor_test_sel_query },
	{ TUNE_K_MOTOR_TEST_THR,			motor_test_thr_apply,			motor_test_thr_query },
#endif
};

static void tune_set_handle(const struct btproto_rec *r, struct tty *bt)
{
	unsigned char	out[BTTUNE_OUT_MAX];
	int				len;

	(void)bttune_set_apply(r, key_tab, ARRAY_SIZE(key_tab));
	(void)buzzer_play(BUZZ_TUNE);
	len = bttune_set_ack_build(out, key_tab, ARRAY_SIZE(key_tab));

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
	len = bttune_get_ack_build(out, key_tab, ARRAY_SIZE(key_tab));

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
