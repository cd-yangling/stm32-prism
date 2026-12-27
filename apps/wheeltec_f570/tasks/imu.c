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
#include "tick.h"
#include "pal/sensor.h"
#include "lib/gadget/algo/mahony_float.h"
#include "tasks/imu.h"
#include "control/control.h"
#include "tasks/telemetry.h"
#include "lib/biquad.h"
#include "lib/pt2.h"
#include "lib/btull/bttune.h"

#if defined(CONFIG_IMU_PT2) || defined(CONFIG_IMU_BIQUAD)
#define	IMU_NOTCH_CENTER_HZ		60.0f
#define	IMU_NOTCH_Q				0.8f
#define	IMU_PT2_CUTOFF_HZ		20.0f
#endif

struct imu_sample_dat
{
	float ax;
	float ay;
	float az;
	float gx;
	float gy;
	float gz;
};

static struct mahony_filter mf;
static struct imu_snapshot snap;
static uint8_t calib_ok;
static uint8_t fail_count;
static float mahony_kp = MAHONY_DEFAULT_KP;
static float mahony_ki = MAHONY_DEFAULT_KI;
static uint8_t pt2_biquad_filter_en = 1u;

#if defined(CONFIG_IMU_PT2)
static struct pt2_filter pt2_ax, pt2_ay, pt2_az;
static float pt2_gain;
#endif
#if defined(CONFIG_IMU_BIQUAD)
static struct biquad_filter notch_gx, notch_gy;
#endif

#if defined(CONFIG_ICM20948_INT)
static volatile uint32_t drdy_flag;
static volatile uint32_t drdy_ts_cyc;
static uint32_t drdy_prev_cyc;
static uint8_t drdy_have_prev;
static const struct sensor_trigger drdy_trig =
{
	.type	= SENSOR_TRIG_DATA_READY,
	.chan	= SENSOR_CHAN_ALL,
};
#define	IMU_DRDY_MAX_US			50000u
#else
static uint32_t sample_deadline_cyc;
#define	IMU_SAMPLE_HZ			225u
#endif

static void imu_fail_inc(void)
{
	if (UINT8_MAX > fail_count)
	{
		fail_count++;
	}
}

static void imu_bias_set(const struct sensor *imu)
{
	const uint32_t	IMU_BIAS_N			= 500u;
	const uint32_t	IMU_BIAS_PERIOD_MS	= 2u;

	struct sensor_raw_value g[3];
	struct sensor_raw_value b[3];
	int32_t sum[3] = { 0, 0, 0 };

	for (uint32_t i = 0u; IMU_BIAS_N > i; i++)
	{
		if (sensor_sample_fetch(imu)
			|| sensor_channel_get_raw(imu, SENSOR_CHAN_GYRO_XYZ, g))
		{
			imu_fail_inc();
			return;
		}

		for (int j = 0; 3 > j; j++)
		{
			sum[j] += g[j].data.i16;
		}

		delay_ms(IMU_BIAS_PERIOD_MS);
	}

	for (int j = 0; 3 > j; j++)
	{
		b[j].type = SENSOR_RAW_INT16;
		b[j].data.i16 = (int16_t)(-sum[j] / (int32_t)IMU_BIAS_N);
	}

	sensor_attr_set_raw(imu, SENSOR_CHAN_GYRO_XYZ, SENSOR_ATTR_OFFSET, b);
	calib_ok = 1u;
}

#if defined(CONFIG_ICM20948_INT)
static void drdy_isr(const struct sensor *s, const struct sensor_trigger *trig)
{
	(void)s; (void)trig;
	drdy_ts_cyc = tick_get_cyc();
	drdy_flag = 1u;
}
#endif

//	采样触发判断: 并返回 dt 单位: 秒
static int imu_sample_due(float *dt)
{
#if defined(CONFIG_ICM20948_INT)
	if (!drdy_flag)
	{
		return 0;
	}

	{
		uint32_t ts = drdy_ts_cyc;

		drdy_flag = 0u;

		if (!drdy_have_prev)
		{
			drdy_prev_cyc = ts;
			drdy_have_prev = 1u;
			return 0;
		}

		{
			uint32_t diff_cyc = ts - drdy_prev_cyc;
			uint32_t diff_us = diff_cyc / tick_cyc_per_us();

			drdy_prev_cyc = ts;

			if ((0u == diff_cyc) || (IMU_DRDY_MAX_US < diff_us))
			{
				imu_fail_inc();

				return 0;
			}

			*dt = (float)diff_cyc / (float)(tick_cyc_per_us() * 1000000u);

			return 1;
		}
	}
#else
	if (!tick_expired_cyc(sample_deadline_cyc))
	{
		return 0;
	}

	sample_deadline_cyc += (tick_cyc_per_us() * 1000000u + IMU_SAMPLE_HZ / 2u) / IMU_SAMPLE_HZ;
	*dt = (1.0f / (float)IMU_SAMPLE_HZ);

	return 1;
#endif
}

static int imu_fetch(const struct sensor *imu, struct imu_sample_dat *isd)
{
	struct sensor_value g[3];
	struct sensor_value a[3];

	if (sensor_sample_fetch(imu)
		|| sensor_channel_get(imu, SENSOR_CHAN_GYRO_XYZ, g)
		|| sensor_channel_get(imu, SENSOR_CHAN_ACCEL_XYZ, a))
	{
		imu_fail_inc();

		return -EIO;
	}

	isd->ax = sensor_value_to_float(&a[0]);
	isd->ay = sensor_value_to_float(&a[1]);
	isd->az = sensor_value_to_float(&a[2]);

	isd->gx = sensor_value_to_float(&g[0]);
	isd->gy = sensor_value_to_float(&g[1]);
	isd->gz = sensor_value_to_float(&g[2]);

	return 0;
}

static void imu_sample_filter(struct imu_sample_dat *isd)
{
	(void)isd;

#if defined(CONFIG_IMU_PT2)
	float ax_f = pt2_filter_apply(&pt2_ax, isd->ax, pt2_gain);
	float ay_f = pt2_filter_apply(&pt2_ay, isd->ay, pt2_gain);
	float az_f = pt2_filter_apply(&pt2_az, isd->az, pt2_gain);

	if (pt2_biquad_filter_en)
	{
		isd->ax = ax_f;
		isd->ay = ay_f;
		isd->az = az_f;
	}
#endif
#if defined(CONFIG_IMU_BIQUAD)
	float gx_f = biquad_filter_apply(&notch_gx, isd->gx);
	float gy_f = biquad_filter_apply(&notch_gy, isd->gy);

	if (pt2_biquad_filter_en)
	{
		isd->gx = gx_f;
		isd->gy = gy_f;
	}
#endif
}

static void attitude_update(const struct imu_sample_dat *isd, float dt)
{
	struct mahony_angles angles;

	mahony_filter_update(&mf,
			-isd->ax, -isd->ay, -isd->az,
			 isd->gx,  isd->gy,  isd->gz,
			 dt, mahony_kp, mahony_ki);

	mahony_filter_get_euler(&mf,
		MAHONY_AXIS_PITCH | MAHONY_AXIS_ROLL | MAHONY_AXIS_YAW, &angles);

	snap.roll_rad	= angles.roll_rad;
	snap.pitch_rad	= angles.pitch_rad;
	snap.yaw_rad	= angles.yaw_rad;
	snap.gx_rads	= isd->gx;
	snap.gy_rads	= isd->gy;
	snap.gz_rads	= isd->gz;
	snap.ax_ms2		= isd->ax;
	snap.ay_ms2		= isd->ay;
	snap.az_ms2		= isd->az;
	snap.dt_sec		= dt;
	snap.sequence++;

	control_perform(&snap);
}

void imu_init(const struct sensor *imu)
{
	imu_bias_set(imu);
	mahony_filter_init(&mf);
#if defined(CONFIG_IMU_PT2)
	pt2_gain = pt2_filter_gain(IMU_PT2_CUTOFF_HZ, 1.0f / (float)IMU_SAMPLE_HZ);
#endif
#if defined(CONFIG_IMU_BIQUAD)
	biquad_filter_init_notch(&notch_gx, (float)IMU_SAMPLE_HZ, IMU_NOTCH_CENTER_HZ, IMU_NOTCH_Q);
	biquad_filter_init_notch(&notch_gy, (float)IMU_SAMPLE_HZ, IMU_NOTCH_CENTER_HZ, IMU_NOTCH_Q);
#endif
#if defined(CONFIG_ICM20948_INT)
	if (sensor_trigger_set(imu, &drdy_trig, drdy_isr))
	{
		imu_fail_inc();
	}
#else
	sample_deadline_cyc = tick_get_cyc();
#endif
}

void imu_poll(const struct sensor *imu)
{
	struct imu_sample_dat dat;
	float dt;

	if (!imu_sample_due(&dt))
	{
		return;
	}

	if (imu_fetch(imu, &dat))
	{
		return;
	}

	imu_sample_filter(&dat);

	attitude_update(&dat, dt);

	(void)telemetry_feed_flt(TLM_CH_IMU_ROLL_RAD,	snap.roll_rad);
	(void)telemetry_feed_flt(TLM_CH_IMU_PITCH_RAD,	snap.pitch_rad);
	(void)telemetry_feed_flt(TLM_CH_IMU_YAW_RAD,	snap.yaw_rad);
	(void)telemetry_feed_flt(TLM_CH_IMU_GX_RADS,	snap.gx_rads);
	(void)telemetry_feed_flt(TLM_CH_IMU_GY_RADS,	snap.gy_rads);
	(void)telemetry_feed_flt(TLM_CH_IMU_GZ_RADS,	snap.gz_rads);
	(void)telemetry_feed_flt(TLM_CH_IMU_AX_MS2,		snap.ax_ms2);
	(void)telemetry_feed_flt(TLM_CH_IMU_AY_MS2,		snap.ay_ms2);
	(void)telemetry_feed_flt(TLM_CH_IMU_AZ_MS2,		snap.az_ms2);
}

const struct imu_snapshot *imu_snapshot_peek(void)
{
	return &snap;
}

int imu_calib_ok(void)
{
	return (0u != calib_ok);
}

uint8_t imu_fail_event_cnt(void)
{
	return fail_count;
}

int imu_mahony_kp_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, -1.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	mahony_kp = v;

	return 0;
}

int imu_mahony_kp_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, mahony_kp);
}

int imu_mahony_ki_apply(uint8_t len, const uint8_t *val)
{
	float	v;

	if (0 != bttune_f32_decode(len, val, -1.0f, 1.0e30f, &v))
	{
		return -EINVAL;
	}

	mahony_ki = v;

	return 0;
}

int imu_mahony_ki_query(uint8_t *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, mahony_ki);
}

int imu_pt2_biquad_filter_en_apply(uint8_t len, const uint8_t *val)
{
	if (1u != len || 1u < val[0])
	{
		return -EINVAL;
	}

	pt2_biquad_filter_en = val[0];

	return 0;
}

int imu_pt2_biquad_filter_en_query(uint8_t *buf, unsigned int cap)
{
	if (1u > cap)
	{
		return -EINVAL;
	}

	buf[0] = pt2_biquad_filter_en;

	return 1;
}
