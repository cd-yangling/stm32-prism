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
	const struct tune_tab *const	*tabs;
	unsigned int					tabs_n;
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

static int f32_apply(const struct tune_f32_key *k, uint8_t len, const unsigned char *val)
{
	float	v;

	if (NULL == k->addr)
	{
		return bttune_f32_decode(len, val, k->lo, k->hi, &v);
	}

	if (0 != bttune_f32_decode(len, val, k->lo, k->hi, &v))
	{
		return -EINVAL;
	}

	*k->addr = v;

	return 0;
}

static int f32_query(const struct tune_f32_key *k, unsigned char *buf, unsigned int cap)
{
	return bttune_f32_encode(buf, cap, (NULL != k->addr) ? *k->addr : 0.0f);
}

static int u8_apply(const struct tune_u8_key *k, uint8_t len, const unsigned char *val)
{
	if (1u != len || k->lo > val[0] || k->hi < val[0])
	{
		return -EINVAL;
	}

	*k->addr = val[0];

	return 0;
}

static int u8_query(const struct tune_u8_key *k, unsigned char *buf, unsigned int cap)
{
	if (1u > cap)
	{
		return -EINVAL;
	}

	buf[0] = *k->addr;

	return 1;
}

static int u16_apply(const struct tune_u16_key *k, uint8_t len, const unsigned char *val)
{
	uint16_t	v;

	if (2u != len)
	{
		return -EINVAL;
	}

	v = (uint16_t)(val[0] | ((uint16_t)val[1] << 8));

	if (k->lo > v || k->hi < v)
	{
		return -EINVAL;
	}

	*k->addr = v;

	return 0;
}

static int u16_query(const struct tune_u16_key *k, unsigned char *buf, unsigned int cap)
{
	if (2u > cap)
	{
		return -EINVAL;
	}

	buf[0] = (unsigned char)*k->addr;
	buf[1] = (unsigned char)(*k->addr >> 8);

	return 2;
}

static int u32_apply(const struct tune_u32_key *k, uint8_t len, const unsigned char *val)
{
	uint32_t	v;

	if (4u != len)
	{
		return -EINVAL;
	}

	v = (uint32_t)val[0] | ((uint32_t)val[1] << 8) | ((uint32_t)val[2] << 16)
		| ((uint32_t)val[3] << 24);

	if (k->lo > v || k->hi < v)
	{
		return -EINVAL;
	}

	*k->addr = v;

	return 0;
}

static int u32_query(const struct tune_u32_key *k, unsigned char *buf, unsigned int cap)
{
	if (4u > cap)
	{
		return -EINVAL;
	}

	buf[0] = (unsigned char)*k->addr;
	buf[1] = (unsigned char)(*k->addr >> 8);
	buf[2] = (unsigned char)(*k->addr >> 16);
	buf[3] = (unsigned char)(*k->addr >> 24);

	return 4;
}

static int tab_apply(const struct tune_tab *t, uint8_t key, uint8_t len, const unsigned char *val)
{
	unsigned int	i;

	for (i = 0u; t->func_num > i; i++)
	{
		if (t->func_key[i].key == key)
		{
			return t->func_key[i].apply(len, val);
		}
	}

	for (i = 0u; t->f32_num > i; i++)
	{
		if (t->f32_key[i].key == key)
		{
			return f32_apply(&t->f32_key[i], len, val);
		}
	}

	for (i = 0u; t->u8_num > i; i++)
	{
		if (t->u8_key[i].key == key)
		{
			return u8_apply(&t->u8_key[i], len, val);
		}
	}

	for (i = 0u; t->u16_num > i; i++)
	{
		if (t->u16_key[i].key == key)
		{
			return u16_apply(&t->u16_key[i], len, val);
		}
	}

	for (i = 0u; t->u32_num > i; i++)
	{
		if (t->u32_key[i].key == key)
		{
			return u32_apply(&t->u32_key[i], len, val);
		}
	}

	return -ENOENT;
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

	for (i = 0u; sc->tabs_n > i; i++)
	{
		if (0 == tab_apply(sc->tabs[i], key, len, val))
		{
			return;
		}
	}
}

int bttune_set_apply(const struct btproto_rec *r, const struct tune_tab *const *tabs, unsigned int n)
{
	struct set_ctx	sc = { tabs, n };

	if (BTTUNE_KIND_SET != bttune_kind(r))
	{
		return -EINVAL;
	}

	return bttune_walk(r, set_apply_cb, &sc);
}

static int ack_put(unsigned char *body, unsigned int *pos, uint8_t key, int len)
{
	unsigned int	cap;

	if (BTTUNE_PAYLOAD_MAX < *pos + 2u)
	{
		return -EINVAL;
	}

	cap = BTTUNE_PAYLOAD_MAX - *pos - 2u;

	if ((0 > len) || (cap < (unsigned int)len))
	{
		return -EINVAL;
	}

	body[*pos] = key;
	body[*pos + 1u] = (unsigned char)len;
	*pos += 2u + (unsigned int)len;

	return 0;
}

static int ack_build(unsigned char *out, unsigned char type, const struct tune_tab *const *tabs, unsigned int n)
{
	unsigned char	body[BTTUNE_PAYLOAD_MAX];
	unsigned int	pos = 0u;
	unsigned int	i;

	for (i = 0u; n > i; i++)
	{
		const struct tune_tab	*t = tabs[i];
		unsigned int			j;

		for (j = 0u; t->func_num > j; j++)
		{
			int	len;

			if (BTTUNE_PAYLOAD_MAX < pos + 2u)
			{
				return -EINVAL;
			}

			len = t->func_key[j].query(body + pos + 2u, BTTUNE_PAYLOAD_MAX - pos - 2u);

			if (0 != ack_put(body, &pos, t->func_key[j].key, len))
			{
				return -EINVAL;
			}
		}

		for (j = 0u; t->f32_num > j; j++)
		{
			int	len;

			if (BTTUNE_PAYLOAD_MAX < pos + 2u)
			{
				return -EINVAL;
			}

			len = f32_query(&t->f32_key[j], body + pos + 2u, BTTUNE_PAYLOAD_MAX - pos - 2u);

			if (0 != ack_put(body, &pos, t->f32_key[j].key, len))
			{
				return -EINVAL;
			}
		}

		for (j = 0u; t->u8_num > j; j++)
		{
			int	len;

			if (BTTUNE_PAYLOAD_MAX < pos + 2u)
			{
				return -EINVAL;
			}

			len = u8_query(&t->u8_key[j], body + pos + 2u, BTTUNE_PAYLOAD_MAX - pos - 2u);

			if (0 != ack_put(body, &pos, t->u8_key[j].key, len))
			{
				return -EINVAL;
			}
		}

		for (j = 0u; t->u16_num > j; j++)
		{
			int	len;

			if (BTTUNE_PAYLOAD_MAX < pos + 2u)
			{
				return -EINVAL;
			}

			len = u16_query(&t->u16_key[j], body + pos + 2u, BTTUNE_PAYLOAD_MAX - pos - 2u);

			if (0 != ack_put(body, &pos, t->u16_key[j].key, len))
			{
				return -EINVAL;
			}
		}

		for (j = 0u; t->u32_num > j; j++)
		{
			int	len;

			if (BTTUNE_PAYLOAD_MAX < pos + 2u)
			{
				return -EINVAL;
			}

			len = u32_query(&t->u32_key[j], body + pos + 2u, BTTUNE_PAYLOAD_MAX - pos - 2u);

			if (0 != ack_put(body, &pos, t->u32_key[j].key, len))
			{
				return -EINVAL;
			}
		}
	}

	return btproto_build(out, type, body, (unsigned short)pos);
}

int bttune_set_ack_build(unsigned char *out, const struct tune_tab *const *tabs, unsigned int n)
{
	return ack_build(out, BTPROTO_TUNE_SET_ACK, tabs, n);
}

int bttune_get_ack_build(unsigned char *out, const struct tune_tab *const *tabs, unsigned int n)
{
	return ack_build(out, BTPROTO_TUNE_GET_ACK, tabs, n);
}
