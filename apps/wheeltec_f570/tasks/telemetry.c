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

#include "tick.h"
#include "subsys/tty.h"
#include "pal/uart.h"
#include "tasks/telemetry.h"
#include "lib/btull/bttlm.h"
#include "lib/gadget/util.h"
#include <errno.h>

#define	TLM_BW_PCT				60u
#define	TLM_INTERVAL_MIN_US		2000u
#define	TLM_FIELDS_MAX			256u
#define	TLM_OUT_MAX				280u

struct tlm_ch_def
{
	uint8_t					width;
	int						(*feed)(uint8_t ch, int32_t val);
};

static uint64_t				mask;
static uint32_t				interval_cyc;
static uint32_t				deadline_cyc;
static uint8_t				seq;
static int32_t				slots[64];

static int tlm_feed_plain(uint8_t ch, int32_t val)
{
	slots[ch] = val;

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

static const struct tlm_ch_def chans[64] =
{
	[TLM_CH_VBAT]			= { .width = 2u, .feed = tlm_feed_plain },
	[TLM_CH_CUR_LOAD]		= { .width = 4u, .feed = tlm_feed_cur_load },
	[TLM_CH_MAX_LOAD]		= { .width = 4u, .feed = tlm_feed_reject },
	[TLM_CH_OFLOW_FX_RAD]	= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_OFLOW_FY_RAD]	= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_LASER_DIST_MM]	= { .width = 2u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_ROLL_CD]	= { .width = 2u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_PITCH_CD]	= { .width = 2u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_YAW_CD]		= { .width = 2u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_GX_MRADS]	= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_GY_MRADS]	= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_GZ_MRADS]	= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_AX_M2S]		= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_AY_M2S]		= { .width = 4u, .feed = tlm_feed_plain },
	[TLM_CH_IMU_AZ_M2S]		= { .width = 4u, .feed = tlm_feed_plain },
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

static uint8_t tlm_fields_build(unsigned char *buf)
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
			buf[pos] = (unsigned char)(v >> (8u * w));
			pos++;
		}

		m &= m - 1u;
	}

	return pos;
}

int telemetry_mask_apply(uint8_t len, const unsigned char *val)
{
	if (8u != len)
	{
		return -EINVAL;
	}

	mask = (uint64_t)get_le32(val) | ((uint64_t)get_le32(val + 4) << 32);
	interval_cyc = 0u;

	return 0;
}

int telemetry_mask_query(unsigned char *buf, unsigned int cap)
{
	if (8u > cap)
	{
		return -EINVAL;
	}

	put_le32(buf, (unsigned int)mask);
	put_le32(buf + 4, (unsigned int)(mask >> 32));

	return 8;
}

void telemetry_init(void)
{
	mask = 0u;
	interval_cyc = 0u;
	deadline_cyc = 0u;
	seq = 0u;
}

int telemetry_feed(uint8_t ch, int32_t val)
{
	if (TLM_CH_N > ch)
	{
		return chans[ch].feed(ch, val);
	}

	return -EINVAL;
}

void telemetry_push(struct tty *bt)
{
	unsigned char	out[TLM_OUT_MAX];
	unsigned char	fields_buf[TLM_FIELDS_MAX];
	uint32_t		iv;
	uint8_t			flen;
	int				len;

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
