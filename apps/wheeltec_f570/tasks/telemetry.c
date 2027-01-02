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
#include <string.h>

#include "tick.h"
#include "subsys/tty.h"
#include "pal/uart.h"
#include "tasks/telemetry.h"
#include "tasks/imu.h"
#include "tasks/laser.h"
#include "tasks/oflow.h"
#include "tasks/rc.h"
#include "tasks/safety.h"
#include "lib/btull/bttlm.h"
#include "lib/btull/bttune.h"
#include "lib/gadget/util.h"
#include <errno.h>

#define	TLM_BW_PCT					60u
#define	TLM_INTERVAL_MIN_US			2000u
#define	TLM_FIELDS_MAX				256u
#define	TLM_OUT_MAX					280u
#define	TLM_STATUS_INTERVAL_CYC		(1000000u * tick_cyc_per_us())	//	1Hz

struct tlm_ch_def
{
	uint8_t					width;
	uint8_t					is_flt;
	int						(*feed_int)(uint8_t ch, int32_t val);
	int						(*feed_flt)(uint8_t ch, float val);
};

static uint64_t				mask;
static uint32_t				interval_cyc;
static uint32_t				deadline_cyc;
static uint8_t				seq;
static int32_t				slots[64];
static uint8_t				tlm_en = 1u;
static uint32_t				status_deadline_cyc;

static int tlm_feed_plain_int(uint8_t ch, int32_t val)
{
	slots[ch] = val;

	return 0;
}

static int tlm_feed_plain_flt(uint8_t ch, float val)
{
	memcpy(&slots[ch], &val, sizeof(val));

	return 0;
}

static int tlm_feed_cur_load(uint8_t ch, int32_t val)
{
	slots[ch] = val;

	if ((uint32_t)val > (uint32_t)slots[TLM_CH_MAX_LOAD])
	{
		slots[TLM_CH_MAX_LOAD] = val;
	}

	return 0;
}

static int tlm_feed_reject(uint8_t ch, int32_t val)
{
	(void)ch;
	(void)val;

	return -EINVAL;
}

static void tlm_health_gather(uint8_t *pl)
{
	const struct safety_snapshot	*ss;
	const struct rc_snapshot		*rc;
	const struct laser_snapshot	*ls;
	const struct oflow_snapshot	*of;
	uint32_t			bits;

	ss = safety_snapshot_peek();
	rc = rc_snapshot_peek();
	ls = laser_snapshot_peek();
	of = oflow_snapshot_peek();

	bits = (uint32_t)ss->armed
			| ((uint32_t)ss->fault << 1)
			| ((uint32_t)ss->mode_en << 4)
			| ((uint32_t)(imu_calib_ok() ? 1u : 0u) << 5)
			| ((uint32_t)ls->link_ok << 6)
			| ((uint32_t)of->link_ok << 7)
			| ((uint32_t)rc->link_ok << 8);

	put_le32(pl, (uint32_t)bits);
	pl[4] = imu_fail_event_cnt();
}

static const struct tlm_ch_def chans[64] =
{
	[TLM_CH_VBAT]					= { .width = 2u, .is_flt = 0u, .feed_int = tlm_feed_plain_int },
	[TLM_CH_CUR_LOAD]				= { .width = 4u, .is_flt = 0u, .feed_int = tlm_feed_cur_load },
	[TLM_CH_MAX_LOAD]				= { .width = 4u, .is_flt = 0u, .feed_int = tlm_feed_reject },
	[TLM_CH_OFLOW_FX_RAD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_OFLOW_FY_RAD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_LASER_DIST_MM]			= { .width = 2u, .is_flt = 0u, .feed_int = tlm_feed_plain_int },
	[TLM_CH_IMU_ROLL_RAD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_PITCH_RAD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_YAW_RAD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_GX_RADS]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_GY_RADS]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_GZ_RADS]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_AX_MS2]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_AY_MS2]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_IMU_AZ_MS2]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_Z_M]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_VZ_MPS]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_BAZ_MS2]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_ACCZW_MS2]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_VX_MPS]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_VY_MPS]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_PX_M]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_EST_PY_M]				= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_RC_ROLL_CMD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_RC_PITCH_CMD]			= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_RC_YAW_RATE_CMD]		= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_RC_CLIMB_RATE_CMD]		= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_CTL_ROLL_RATE_OUT]		= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_CTL_PITCH_RATE_OUT]		= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_CTL_YAW_RATE_OUT]		= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_CTL_ROLL_ANGLES_OUT]	= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
	[TLM_CH_CTL_PITCH_ANGLES_OUT]	= { .width = 4u, .is_flt = 1u, .feed_flt = tlm_feed_plain_flt },
};

static uint32_t tlm_interval_calc(uint64_t m, uint32_t baud)
{
	uint32_t	plen = BTTLM_FRAME_OVERHEAD;
	uint32_t	budget;
	uint64_t	b = m;

	if (0u == m)
	{
		return 0u;
	}

	while (0u != b)
	{
		uint8_t		bit = (uint8_t)__builtin_ctzll(b);

		plen += chans[bit].width;
		b &= b - 1u;
	}

	budget = baud / 100u * TLM_BW_PCT / 10u;

	return (plen * 1000000u + budget - 1u) / budget;
}

static uint8_t tlm_fields_build(uint8_t *buf)
{
	uint64_t	m = mask;
	uint8_t		pos = 0u;

	while (0u != m)
	{
		uint8_t		bit = (uint8_t)__builtin_ctzll(m);
		uint32_t	v = (uint32_t)slots[bit];
		uint8_t		w;

		for (w = 0u; chans[bit].width > w; w++)
		{
			buf[pos] = (uint8_t)(v >> (8u * w));
			pos++;
		}

		m &= m - 1u;
	}

	return pos;
}

static int telemetry_mask_apply(uint8_t len, const uint8_t *val)
{
	if (8u != len)
	{
		return -EINVAL;
	}

	mask = (uint64_t)get_le32(val) | ((uint64_t)get_le32(val + 4) << 32);
	interval_cyc = 0u;

	return 0;
}

static int telemetry_mask_query(uint8_t *buf, unsigned int cap)
{
	if (8u > cap)
	{
		return -EINVAL;
	}

	put_le32(buf, (uint32_t)mask);
	put_le32(buf + 4, (uint32_t)(mask >> 32));

	return 8;
}

void telemetry_init(void)
{
	mask = 0u;
	interval_cyc = 0u;
	deadline_cyc = 0u;
	seq = 0u;
}

int telemetry_feed_int(uint8_t ch, int32_t val)
{
	if (TLM_CH_N > ch)
	{
		return chans[ch].feed_int ? chans[ch].feed_int(ch, val) : -EINVAL;
	}

	return -EINVAL;
}

int telemetry_feed_flt(uint8_t ch, float val)
{
	if (TLM_CH_N > ch)
	{
		return chans[ch].feed_flt ? chans[ch].feed_flt(ch, val) : -EINVAL;
	}

	return -EINVAL;
}

void telemetry_push(struct tty *bt)
{
	uint8_t			out[TLM_OUT_MAX];
	uint8_t			fields_buf[TLM_FIELDS_MAX];
	uint32_t		iv;
	uint8_t			flen;
	int				len;
	uint8_t			spl[5];

	if (!tlm_en)
	{
		return;
	}

	if (tick_expired_cyc(status_deadline_cyc))
	{
		tlm_health_gather(spl);
		len = bttlm_status_psh_build(out, spl, (uint16_t)sizeof(spl));
		if (0 < len)
		{
			tty_write(bt, out, len);
		}
		status_deadline_cyc = tick_get_cyc() + TLM_STATUS_INTERVAL_CYC;
	}

	if ((0u != mask) && (0u == interval_cyc))
	{
		iv = tlm_interval_calc(mask, bt->dev->cfg->baud);

		if ((0u != iv) && (TLM_INTERVAL_MIN_US > iv))
		{
			iv = TLM_INTERVAL_MIN_US;
		}

		interval_cyc = iv * tick_cyc_per_us();
		deadline_cyc = tick_get_cyc() + interval_cyc;
	}

	if (0u == interval_cyc)
	{
		return;
	}

	if (!tick_expired_cyc(deadline_cyc))
	{
		return;
	}

	flen = tlm_fields_build(fields_buf);
	len = bttlm_dat_psh_build(out, seq,
			tick_get_cyc() / tick_cyc_per_us(), fields_buf, flen);
	tty_write(bt, out, len);

	seq++;
	deadline_cyc = tick_get_cyc() + interval_cyc;
}

static const struct tune_func_key tune_func_keys[] =
{
	TUNE_FUNC_KEY_DATA(TUNE_K_TLM_MASK, telemetry_mask_apply, telemetry_mask_query),
};

static const struct tune_u8_key tune_u8_keys[] =
{
	TUNE_U8_KEY_DATA(0u, 1u, TUNE_K_TLM_EN, tlm_en),
};

const struct tune_tab telemetry_tune_tab =
{
	.u8_key = tune_u8_keys, .u8_num = ARRAY_SIZE(tune_u8_keys),
	.func_key = tune_func_keys, .func_num = ARRAY_SIZE(tune_func_keys),
};
