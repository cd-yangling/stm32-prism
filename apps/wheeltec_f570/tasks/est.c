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
#include "lib/app_math.h"
#include "lib/kf/kalman_filter_1d.h"
#include "lib/kf/kalman_filter_altitude.h"
#include "tasks/imu.h"
#include "tasks/laser.h"
#include "tasks/telemetry.h"
#include "tasks/est.h"

#define	EST_G_MS2				9.80665f
#define	EST_RANGE_DELAY_S		0.03f
#define	EST_KF_1D_Q				2.5e-5f
#define	EST_KF_1D_R				2.5e-5f
#define	EST_KF_ALT_Q_VEL		0.05f
#define	EST_KF_ALT_Q_BIAS		0.001f
#define	EST_KF_ALT_R			0.02f

struct est_kf_state
{
	struct kalman_filter_1d			k1;
	struct kalman_filter_altitude	k2;
	float							z_zero_m;
	uint8_t							z_locked;
};

static struct est_kf_state s_kf;
static struct est_snapshot snap;
static uint32_t imu_last_seq;
static uint32_t laser_last_seq;
static float acczw_ms2;
static float accxw_ms2;
static float accyw_ms2;

static void est_predict(const struct imu_snapshot *imu)
{
	float	roll = imu->roll_rad;
	float	pitch = imu->pitch_rad;
	float	sr = app_sinf(roll);
	float	cr = app_cosf(roll);
	float	sp = app_sinf(pitch);
	float	cp = app_cosf(pitch);
	float	f_x = imu->ax_ms2;
	float	f_y = imu->ay_ms2;
	float	f_z = imu->az_ms2;
	float	a_wx = cp * f_x + sp * sr * f_y + sp * cr * f_z;
	float	a_wy = cr * f_y - sr * f_z;
	float	a_wz = sp * f_x - cp * sr * f_y - cp * cr * f_z - EST_G_MS2;

	kalman_filter_altitude_predict(&s_kf.k2, a_wz, imu->dt_sec);

	acczw_ms2 = a_wz;
	accxw_ms2 = a_wx;
	accyw_ms2 = a_wy;
}

static void est_update_laser(const struct laser_snapshot *ls)
{
	float	raw_m = (float)ls->median_mm / 1000.0f;

	if (!s_kf.z_locked)
	{
		s_kf.z_zero_m = raw_m;
		s_kf.z_locked = 1u;
		kalman_filter_1d_init(&s_kf.k1, raw_m, 1.0f, EST_KF_1D_Q, EST_KF_1D_R);
		kalman_filter_altitude_init(&s_kf.k2, 0.0f,
							EST_KF_ALT_Q_VEL, EST_KF_ALT_Q_BIAS, EST_KF_ALT_R);
	}
	else
	{
		float z_flt = kalman_filter_1d_update(&s_kf.k1, raw_m);
		float z_obs = s_kf.z_zero_m - z_flt
					+ s_kf.k2.vz * EST_RANGE_DELAY_S;

		kalman_filter_altitude_update(&s_kf.k2, z_obs);
	}
}

void est_init(void)
{
}

void est_poll(void)
{
	const struct imu_snapshot *imu = imu_snapshot_peek();
	const struct laser_snapshot *ls = laser_snapshot_peek();

	if (s_kf.z_locked && (imu->sequence != imu_last_seq))
	{
		imu_last_seq = imu->sequence;
		est_predict(imu);
	}

	if (ls->sequence != laser_last_seq)
	{
		laser_last_seq = ls->sequence;
		est_update_laser(ls);
	}

	snap.z_m = s_kf.k2.z;
	snap.vz_mps = s_kf.k2.vz;
	snap.baz_ms2 = s_kf.k2.baz;

	(void)telemetry_feed_flt(TLM_CH_EST_Z_M, snap.z_m);
	(void)telemetry_feed_flt(TLM_CH_EST_VZ_MPS, snap.vz_mps);
	(void)telemetry_feed_flt(TLM_CH_EST_BAZ_MS2, snap.baz_ms2);
	(void)telemetry_feed_flt(TLM_CH_EST_ACCZW_MS2, acczw_ms2);
}

const struct est_snapshot *est_snapshot_peek(void)
{
	return &snap;
}
