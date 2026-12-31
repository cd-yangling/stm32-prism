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
#include <errno.h>
#include <math.h>

#include "lib/btproto.h"
#include "lib/btull/bttune.h"

struct set_ctx
{
	const struct tune_key_def	*tab;
	unsigned int				tab_n;
};

typedef void (*bttune_cb)(uint8_t key, uint8_t len, const unsigned char *val, void *ctx);

static int bttune_walk(const struct btproto_rec *r, bttune_cb fn, void *ctx)
{
	unsigned short	pos = 0u;

	while (r->len > pos)
	{
		uint8_t		key;
		uint8_t		len;

		if ((2u + pos) > r->len)
		{
			return -EINVAL;
		}

		key = r->buf[pos];
		len = r->buf[pos + 1u];

		if (len > (r->len - pos - 2u))
		{
			return -EINVAL;
		}

		fn(key, len, r->buf + pos + 2u, ctx);

		pos = (unsigned short)(pos + 2u + len);
	}

	return 0;
}

int bttune_f32_decode(uint8_t len, const unsigned char *val, float lo, float hi, float *out)
{
	float	v;

	if (4u != len)
	{
		return -EINVAL;
	}

	memcpy(&v, val, sizeof(v));

	if (isnan(v) || v < lo || v > hi)
	{
		return -EINVAL;
	}

	*out = v;

	return 0;
}

int bttune_f32_encode(unsigned char *buf, unsigned int cap, float v)
{
	if (4u > cap)
	{
		return -EINVAL;
	}

	memcpy(buf, &v, sizeof(v));

	return (int)sizeof(v);
}

enum bttune_kind bttune_kind(const struct btproto_rec *r)
{
	switch (r->type)
	{
		case BTPROTO_TUNE_SET:
			return BTTUNE_KIND_SET;

		case BTPROTO_TUNE_GET:
			return BTTUNE_KIND_GET;

		default:
			return BTTUNE_KIND_OTHER;
	}
}

static void set_apply_cb(uint8_t key, uint8_t len, const unsigned char *val, void *ctx)
{
	struct set_ctx	*sc = ctx;
	unsigned int	i;

	for (i = 0u; sc->tab_n > i; i++)
	{
		if (sc->tab[i].key == key)
		{
			(void)sc->tab[i].apply(len, val);
			return;
		}
	}
}

int bttune_set_apply(const struct btproto_rec *r, const struct tune_key_def *tab, unsigned int n)
{
	struct set_ctx	sc = { tab, n };

	if (BTTUNE_KIND_SET != bttune_kind(r))
	{
		return -EINVAL;
	}

	return bttune_walk(r, set_apply_cb, &sc);
}

static int ack_build(unsigned char *out, unsigned char type, const struct tune_key_def *tab, unsigned int n)
{
	unsigned char	body[BTTUNE_PAYLOAD_MAX];
	unsigned int	pos = 0u;
	unsigned int	i;

	for (i = 0u; n > i; i++)
	{
		unsigned int	cap;
		int				len;

		if (BTTUNE_PAYLOAD_MAX < pos + 2u)
		{
			return -EINVAL;
		}

		cap = BTTUNE_PAYLOAD_MAX - pos - 2u;
		len = tab[i].query(body + pos + 2u, cap);

		if ((0 > len) || (cap < (unsigned int)len))
		{
			return -EINVAL;
		}

		body[pos] = tab[i].key;
		body[pos + 1u] = (unsigned char)len;
		pos += 2u + (unsigned int)len;
	}

	return btproto_build(out, type, body, (unsigned short)pos);
}

int bttune_set_ack_build(unsigned char *out, const struct tune_key_def *tab, unsigned int n)
{
	return ack_build(out, BTPROTO_TUNE_SET_ACK, tab, n);
}

int bttune_get_ack_build(unsigned char *out, const struct tune_key_def *tab, unsigned int n)
{
	return ack_build(out, BTPROTO_TUNE_GET_ACK, tab, n);
}
