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

#include <assert.h>
#include <string.h>
#include <errno.h>

#include "../btproto.h"
#include "../btull/bttune.h"
#include "lib/gadget/util.h"

struct cap
{
	unsigned char	buf[32];
	unsigned char	keys[8];
	unsigned char	lens[8];
	unsigned int	nk;
	unsigned int	nb;
};

static unsigned char	app_val[16];
static unsigned char	app_len;
static unsigned int	app_n;

static const uint64_t	qmask = 0x300000007ULL;

static void rec(uint8_t key, uint8_t len, const unsigned char *val, void *ctx)
{
	struct cap	*c = ctx;

	c->keys[c->nk] = key;
	c->lens[c->nk] = len;
	c->nk++;
	memcpy(c->buf + c->nb, val, len);
	c->nb += len;
}

static int cap_fill(const struct btproto_rec *r, struct cap *c)
{
	unsigned int	pos = 0u;

	while (r->len > pos)
	{
		uint8_t		key;
		uint8_t		len;

		if ((2u + pos) > r->len)
		{
			return -1;
		}

		key = r->buf[pos];
		len = r->buf[pos + 1u];

		if (len > (r->len - pos - 2u))
		{
			return -1;
		}

		rec(key, len, r->buf + pos + 2u, c);

		pos += 2u + len;
	}

	return 0;
}

static int cap_apply(uint8_t len, const unsigned char *val)
{
	memcpy(app_val, val, len);
	app_len = len;
	app_n++;

	return 0;
}

static int cap_query(unsigned char *buf, unsigned int cap)
{
	if (8u > cap)
	{
		return -EINVAL;
	}

	put_le32(buf, (unsigned int)qmask);
	put_le32(buf + 4, (unsigned int)(qmask >> 32));

	return 8;
}

static const struct tune_func_key cap_keys[] =
{
	TUNE_FUNC_KEY_DATA(0x22u, cap_apply, cap_query),
};

static const struct tune_tab cap_tab = { .func_key = cap_keys, .func_num = 1u };

static const struct tune_tab *const cap_tabs[] = { &cap_tab };

static int q_big(unsigned char *buf, unsigned int cap)
{
	if ((BTTUNE_PAYLOAD_MAX - 2u) > cap)
	{
		return -EINVAL;
	}

	memset(buf, 0x5Au, BTTUNE_PAYLOAD_MAX - 2u);

	return BTTUNE_PAYLOAD_MAX - 2u;
}

static int qneg(unsigned char *buf, unsigned int cap)
{
	(void)buf;
	(void)cap;

	return -EINVAL;
}

static int qlie(unsigned char *buf, unsigned int cap)
{
	(void)cap;

	memcpy(buf, "\x01\x02\x03\x04\x05\x06\x07\x08", 8);

	return BTTUNE_PAYLOAD_MAX;
}

int main(void)
{
	struct btproto	p;
	struct cap		c;
	unsigned char	raw[64];
	unsigned char	pl[32];
	int				len;

	btproto_init(&p);

	len = bttune_set_ack_build(raw, cap_tabs, 1u);
	assert(0 < len);
	btproto_feed(&p, raw, (unsigned short)len);
	assert(NULL != btproto_peek(&p));
	assert(BTPROTO_TUNE_SET_ACK == btproto_peek(&p)->type);
	assert(BTTUNE_KIND_OTHER == bttune_kind(btproto_peek(&p)));
	assert(10u == btproto_peek(&p)->len);

	memset(&c, 0, sizeof(c));
	assert(0 == cap_fill(btproto_peek(&p), &c));
	assert(1u == c.nk);
	assert(0x22u == c.keys[0] && 8u == c.lens[0]);
	assert(0x300000007ULL == ((uint64_t)get_le32(c.buf)
			| ((uint64_t)get_le32(c.buf + 4) << 32)));
	btproto_advance(&p);
	assert(NULL == btproto_peek(&p));

	btproto_init(&p);

	len = bttune_get_ack_build(raw, cap_tabs, 1u);
	assert(0 < len);
	btproto_feed(&p, raw, (unsigned short)len);
	assert(NULL != btproto_peek(&p));
	assert(BTPROTO_TUNE_GET_ACK == btproto_peek(&p)->type);

	memset(&c, 0, sizeof(c));
	assert(0 == cap_fill(btproto_peek(&p), &c));
	assert(1u == c.nk);
	assert(0x22u == c.keys[0] && 8u == c.lens[0]);
	assert(0x300000007ULL == ((uint64_t)get_le32(c.buf)
			| ((uint64_t)get_le32(c.buf + 4) << 32)));
	btproto_advance(&p);

	btproto_init(&p);

	{
		unsigned char	pl2[21] =
		{
			0x22u, 8u, 0x88u, 0x77u, 0x66u, 0x55u,
			0x44u, 0x33u, 0x22u, 0x11u,
			0x40u, 3u, 1u, 2u, 3u,
			0x99u, 0u,
			0x22u, 2u, 0xdcu, 0x00u,
		};

		len = btproto_build(raw, BTPROTO_TUNE_SET, pl2, 21u);
		assert(0 < len);
		btproto_feed(&p, raw, (unsigned short)len);

		app_n = 0u;
		assert(0 == bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));
		assert(2u == app_n);
		assert(2u == app_len);
		assert(0xdcu == app_val[0] && 0u == app_val[1]);
	}

	btproto_init(&p);

	{
		unsigned char	bad1[4] = { 0x22u, 8u, 0u, 0u };
		unsigned char	bad2[1] = { 0x22u };

		len = btproto_build(raw, BTPROTO_TUNE_SET, bad1, 4u);
		btproto_feed(&p, raw, (unsigned short)len);
		app_n = 0u;
		assert(0 != bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));
		assert(0u == app_n);
		btproto_advance(&p);

		len = btproto_build(raw, BTPROTO_TUNE_SET, bad2, 1u);
		btproto_feed(&p, raw, (unsigned short)len);
		app_n = 0u;
		assert(0 != bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));
		assert(0u == app_n);
		btproto_advance(&p);
	}

	btproto_init(&p);

	{
		const struct tune_func_key big_keys[2] =
		{
			TUNE_FUNC_KEY_DATA(0x22u, NULL, q_big),
			TUNE_FUNC_KEY_DATA(0x02u, NULL, q_big),
		};

		const struct tune_tab big_tab = { .func_key = big_keys, .func_num = 2u };
		const struct tune_tab *const big_tabs[] = { &big_tab };

		assert(0 > bttune_set_ack_build(raw, big_tabs, 1u));
		assert(0 > bttune_get_ack_build(raw, big_tabs, 1u));
	}

	{
		const struct tune_func_key neg_keys[1] =
		{
			TUNE_FUNC_KEY_DATA(0x22u, NULL, qneg),
		};

		const struct tune_tab neg_tab = { .func_key = neg_keys, .func_num = 1u };
		const struct tune_tab *const neg_tabs[] = { &neg_tab };

		assert(0 > bttune_set_ack_build(raw, neg_tabs, 1u));
	}

	{
		const struct tune_func_key lie_keys[1] =
		{
			TUNE_FUNC_KEY_DATA(0x22u, NULL, qlie),
		};

		const struct tune_tab lie_tab = { .func_key = lie_keys, .func_num = 1u };
		const struct tune_tab *const lie_tabs[] = { &lie_tab };

		assert(0 > bttune_set_ack_build(raw, lie_tabs, 1u));
	}

	btproto_init(&p);

	len = btproto_build(raw, BTPROTO_TUNE_SET, pl, 0u);
	btproto_feed(&p, raw, (unsigned short)len);
	assert(BTTUNE_KIND_SET == bttune_kind(btproto_peek(&p)));
	app_n = 0u;
	assert(0 == bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));
	assert(0u == app_n);
	btproto_advance(&p);

	btproto_init(&p);

	len = btproto_build(raw, BTPROTO_TUNE_GET, pl, 0u);
	btproto_feed(&p, raw, (unsigned short)len);
	assert(BTTUNE_KIND_GET == bttune_kind(btproto_peek(&p)));
	assert(0 != bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));

	btproto_init(&p);

	len = btproto_build(raw, BTPROTO_LOG, pl, 0u);
	btproto_feed(&p, raw, (unsigned short)len);
	assert(BTTUNE_KIND_OTHER == bttune_kind(btproto_peek(&p)));
	assert(0 != bttune_set_apply(btproto_peek(&p), cap_tabs, 1u));

	return 0;
}
