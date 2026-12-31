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
#include <errno.h>
#include "lib/app_math.h"
#include "lib/kf/kalman_filter_1d.h"
#include "lib/kf/kalman_filter_altitude.h"
#include "lib/kf/kalman_filter_position.h"
#include "lib/btull/bttune.h"
#include "tasks/imu.h"
#include "tasks/laser.h"
#include "tasks/oflow.h"
#include "tasks/telemetry.h"
#include "tasks/est.h"

#define	EST_G_MS2				9.80665f
#define	EST_RANGE_DELAY_S		0.03f
#define	EST_KF_1D_Q				2.5e-5f
#define	EST_KF_1D_R				2.5e-5f
#define	EST_KF_ALTITUDE_Q_VEL	0.05f
#define	EST_KF_ALTITUDE_Q_BIAS	0.001f
#define	EST_KF_ALTITUDE_R		0.02f
#define	EST_GYRO_WIN_N			7
#define	EST_GYRO_MAX			6.0f
#define	EST_KF_POSITION_Q_VEL	0.05f
#define	EST_KF_POSITION_R		0.03f
#define	EST_OFLOW_GATE_MPS		1.0f
#define	EST_OFLOW_REJECT_N		2u
#define	EST_OFLOW_MIN_ALT_M		0.08f

struct est_kf_state
{
	struct kalman_filter_1d			k1;
	struct kalman_filter_altitude	k2;
	struct kalman_filter_position	k3;
	uint8_t							oflow_reject;
};

struct est_startup_ref
{
	float							ceiling_dist_m;
	float							yaw_rad;
	uint8_t							ceiling_dist_locked;
	uint8_t							yaw_locked;
};

struct est_gyro_win
{
	float							win_x[EST_GYRO_WIN_N];
	float							win_y[EST_GYRO_WIN_N];
	float							sum_x;
	float							sum_y;
	uint8_t							cnt;
	uint8_t							idx;
};

struct est_lacc_ned
{
	float							x;
	float							y;
	float							z;
};

static struct est_kf_state s_kf;
static struct est_startup_ref s_ref;
static struct est_snapshot snap;
static struct est_gyro_win s_gwin;
static uint32_t imu_last_seq;
static uint32_t laser_last_seq;
static uint32_t oflow_last_seq;
static float range_delay_s = EST_RANGE_DELAY_S;
static uint8_t oflow_reset_cnt;
static float oflow_min_alt_m = EST_OFLOW_MIN_ALT_M;

static inline uint8_t est_ceiling_dist_locked(void)
{
	return s_ref.ceiling_dist_locked;
}

static inline void est_ceiling_dist_lock(float ceiling_dist_m)
{
	s_ref.ceiling_dist_m = ceiling_dist_m;
	s_ref.ceiling_dist_locked = 1u;
}

static inline float est_ceiling_dist_rel_startup(float ceiling_dist_flt_m)
{
	return s_ref.ceiling_dist_m - ceiling_dist_flt_m;
}

static inline uint8_t est_yaw_locked(void)
{
	return s_ref.yaw_locked;
}

static inline void est_yaw_lock(float yaw_rad)
{
	s_ref.yaw_rad = yaw_rad;
	s_ref.yaw_locked = 1u;
}

static inline float est_yaw_rel_startup(float yaw_rad)
{
	return yaw_rad - s_ref.yaw_rad;
}

static void est_lacc_ned_calc(const struct imu_snapshot *imu, struct est_lacc_ned * out)
{
	float	roll = imu->roll_rad;
	float	pitch = imu->pitch_rad;
	float	sr;
	float	cr;
	float	sp;
	float	cp;
	float	f_x = imu->ax_ms2;
	float	f_y = imu->ay_ms2;
	float	f_z = imu->az_ms2;

	app_sincos(roll, &sr, &cr);
	app_sincos(pitch, &sp, &cp);
	out->x = cp * f_x + sp * sr * f_y + sp * cr * f_z;
	out->y = cr * f_y - sr * f_z;
	out->z = sp * f_x - cp * sr * f_y - cp * cr * f_z - EST_G_MS2;
}

static void est_predict_altitude(const struct imu_snapshot *imu, const struct est_lacc_ned *la)
{
	kalman_filter_altitude_predict(&s_kf.k2, la->z, imu->dt_sec);
}

static void est_gyro_win_push(const struct imu_snapshot *imu)
{
	s_gwin.sum_x -= s_gwin.win_x[s_gwin.idx];
	s_gwin.sum_y -= s_gwin.win_y[s_gwin.idx];
	s_gwin.win_x[s_gwin.idx] = imu->gx_rads;
	s_gwin.win_y[s_gwin.idx] = imu->gy_rads;
	s_gwin.sum_x += s_gwin.win_x[s_gwin.idx];
	s_gwin.sum_y += s_gwin.win_y[s_gwin.idx];
	s_gwin.idx++;
	if (EST_GYRO_WIN_N <= s_gwin.idx)
	{
		s_gwin.idx = 0u;
	}
	if (s_gwin.cnt < EST_GYRO_WIN_N)
	{
		s_gwin.cnt++;
	}
}

static void est_predict_position(const struct imu_snapshot *imu, const struct est_lacc_ned *la)
{
	float	psi;
	float	cy;
	float	sy;
	float	a_fx;
	float	a_fy;

	if (!est_yaw_locked())
	{
		est_yaw_lock(imu->yaw_rad);
	}
	psi = est_yaw_rel_startup(imu->yaw_rad);
	app_sincos(psi, &sy, &cy);
	a_fx = cy * la->x - sy * la->y;
	a_fy = sy * la->x + cy * la->y;
	kalman_filter_position_predict(&s_kf.k3, imu->dt_sec, a_fx, a_fy);
}

static void est_update_altitude(const struct laser_snapshot *ls)
{
	float	raw_m = (float)ls->median_mm / 1000.0f;

	if (!est_ceiling_dist_locked())
	{
		est_ceiling_dist_lock(raw_m);
		kalman_filter_1d_init(&s_kf.k1, raw_m, 1.0f, EST_KF_1D_Q, EST_KF_1D_R);
		kalman_filter_altitude_init(&s_kf.k2, 0.0f,
							EST_KF_ALTITUDE_Q_VEL, EST_KF_ALTITUDE_Q_BIAS, EST_KF_ALTITUDE_R);
	}
	else
	{
		float	z_flt = kalman_filter_1d_update(&s_kf.k1, raw_m);
		float	z_obs = est_ceiling_dist_rel_startup(z_flt)
					+ s_kf.k2.vz * range_delay_s;

		kalman_filter_altitude_update(&s_kf.k2, z_obs);
	}
}

static void est_update_position(const struct oflow_snapshot *of, const struct imu_snapshot *imu)
{
	float	psi;
	float	gx;
	float	gy;
	float	cy;
	float	sy;
	float	vx_mps;
	float	vy_mps;
	float	innov_sq;

	if (snap.z_m < oflow_min_alt_m)
	{
		return;
	}

	if (0u == s_gwin.cnt)
	{
		return;
	}

	psi = est_yaw_rel_startup(imu->yaw_rad);
	gx = s_gwin.sum_x / (float)s_gwin.cnt;
	gy = s_gwin.sum_y / (float)s_gwin.cnt;
	gx = constrainf(gx, -EST_GYRO_MAX, EST_GYRO_MAX);
	gy = constrainf(gy, -EST_GYRO_MAX, EST_GYRO_MAX);
	app_sincos(psi, &sy, &cy);
	kalman_filter_position_meas(of->fx_rads, of->fy_rads, gx, gy, s_kf.k2.z, cy, sy, &vx_mps, &vy_mps);
	innov_sq = (vx_mps - s_kf.k3.vx) * (vx_mps - s_kf.k3.vx)
			+ (vy_mps - s_kf.k3.vy) * (vy_mps - s_kf.k3.vy);
	if ((EST_OFLOW_GATE_MPS * EST_OFLOW_GATE_MPS < innov_sq)
		&& (EST_OFLOW_REJECT_N > s_kf.oflow_reject))
	{
		s_kf.oflow_reject++;
		return;
	}
	s_kf.oflow_reject = 0u;
	(void)kalman_filter_position_update(&s_kf.k3, of->fx_rads, of->fy_rads, gx, gy,
		s_kf.k2.z, cy, sy);
}

void est_init(void)
{
	kalman_filter_position_init(&s_kf.k3, EST_KF_POSITION_Q_VEL, EST_KF_POSITION_R);
}

void est_poll(void)
{
	const struct imu_snapshot *imu = imu_snapshot_peek();
	const struct laser_snapshot *ls = laser_snapshot_peek();
	const struct oflow_snapshot *of = oflow_snapshot_peek();

	if (est_ceiling_dist_locked() && (imu->sequence != imu_last_seq))
	{
		struct est_lacc_ned lacc;

		imu_last_seq = imu->sequence;
		est_lacc_ned_calc(imu, &lacc);
		est_predict_altitude(imu, &lacc);
		est_gyro_win_push(imu);
		est_predict_position(imu, &lacc);

		(void)telemetry_feed_flt(TLM_CH_EST_ACCZW_MS2, lacc.z);
	}

	if (est_ceiling_dist_locked() && (of->sequence != oflow_last_seq))
	{
		oflow_last_seq = of->sequence;
		est_update_position(of, imu);
	}

	if (ls->sequence != laser_last_seq)
	{
		laser_last_seq = ls->sequence;
		est_update_altitude(ls);
	}

	snap.z_m = s_kf.k2.z;
	snap.vz_mps = s_kf.k2.vz;
	snap.baz_ms2 = s_kf.k2.baz;
	snap.vx_mps = s_kf.k3.vx;
	snap.vy_mps = s_kf.k3.vy;
	snap.px_m = s_kf.k3.px;
	snap.py_m = s_kf.k3.py;
	snap.oflow_ok = of->link_ok && (snap.z_m >= oflow_min_alt_m);

	(void)telemetry_feed_flt(TLM_CH_EST_Z_M, snap.z_m);
	(void)telemetry_feed_flt(TLM_CH_EST_VZ_MPS, snap.vz_mps);
	(void)telemetry_feed_flt(TLM_CH_EST_BAZ_MS2, snap.baz_ms2);
	(void)telemetry_feed_flt(TLM_CH_EST_VX_MPS, snap.vx_mps);
	(void)telemetry_feed_flt(TLM_CH_EST_VY_MPS, snap.vy_mps);
	(void)telemetry_feed_flt(TLM_CH_EST_PX_M, snap.px_m);
	(void)telemetry_feed_flt(TLM_CH_EST_PY_M, snap.py_m);
}

const struct est_snapshot *est_snapshot_peek(void)
{
	return &snap;
}

int est_range_delay_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, -1.0f, 0.1f, &v))
	{
		return -EINVAL;
	}

	range_delay_s = v;

	return 0;
}

int est_range_delay_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, range_delay_s);
}

int est_k1_q_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k1.q = v;

	return 0;
}

int est_k1_q_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k1.q);
}

int est_k1_r_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k1.r = v;

	return 0;
}

int est_k1_r_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k1.r);
}

int est_k2_q_vel_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k2.q_vel = v;

	return 0;
}

int est_k2_q_vel_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k2.q_vel);
}

int est_k2_q_bias_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k2.q_bias = v;

	return 0;
}

int est_k2_q_bias_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k2.q_bias);
}

int est_k2_r_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k2.r_laser = v;

	return 0;
}

int est_k2_r_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k2.r_laser);
}

int est_k3_q_vel_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k3.q_vel = v;

	return 0;
}

int est_k3_q_vel_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k3.q_vel);
}

int est_k3_r_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	s_kf.k3.r_oflow = v;

	return 0;
}

int est_k3_r_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, s_kf.k3.r_oflow);
}

int est_oflow_reset_apply(uint8_t len, const uint8_t *val)
{
	(void)len;
	(void)val;
	oflow_reset_cnt++;
	kalman_filter_position_reset(&s_kf.k3);

	return 0;
}

int est_oflow_reset_query(uint8_t *buf, unsigned int cap)
{
	if (1u > cap)
	{
		return -EINVAL;
	}

	buf[0] = oflow_reset_cnt;

	return 1;
}

int est_oflow_min_alt_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, 0.02f, 1.0f, &v))
	{
		return -EINVAL;
	}

	oflow_min_alt_m = v;

	return 0;
}

int est_oflow_min_alt_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, oflow_min_alt_m);
}
