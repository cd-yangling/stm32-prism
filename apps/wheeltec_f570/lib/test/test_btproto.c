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

#include "../btproto.h"

int main(void)
{
	struct btproto		p;
	unsigned char		raw[1200];
	unsigned char		payload[300];
	int			len;
	const struct btproto_rec *r;
	unsigned int		i;

	btproto_init(&p);

	for (i = 0u; 300u > i; i++)
	{
		payload[i] = (unsigned char)(i & 0xffu);
	}

	len = btproto_build(raw, BTPROTO_LOG, payload, 300u);
	assert((4u + 300u + 4u) == (unsigned int)len);

	btproto_feed(&p, raw, (unsigned short)len);
	r = btproto_peek(&p);
	assert((NULL != r) && (BTPROTO_LOG == r->type)
		&& (300u == r->len) && (0 == memcmp(r->buf, payload, 300u)));
	btproto_advance(&p);
	assert(NULL == btproto_peek(&p));

	btproto_init(&p);

	for (i = 0u; (unsigned int)len > i; i++)
	{
		btproto_feed(&p, &raw[i], 1u);
	}

	r = btproto_peek(&p);
	assert((NULL != r) && (BTPROTO_LOG == r->type)
		&& (0 == memcmp(r->buf, payload, 300u)));

	btproto_init(&p);

	{
		unsigned char	garbage[8] = { 0x00, 0x11, 0x22, 0xa5, 0x99, 0x88, 0x77, 0x66 };

		btproto_feed(&p, garbage, 8u);
		assert(NULL == btproto_peek(&p));

		btproto_feed(&p, raw, (unsigned short)len);
		r = btproto_peek(&p);
		assert((NULL != r) && (BTPROTO_LOG == r->type));
		assert(0u != btproto_fail_get(&p));
	}

	btproto_init(&p);

	{
		unsigned char	bad[1200];
		int		blen = btproto_build(bad, BTPROTO_LOG, payload, 300u);

		bad[blen - 1u] ^= 0xffu;
		btproto_feed(&p, bad, (unsigned short)blen);
		assert(NULL == btproto_peek(&p));

		btproto_feed(&p, raw, (unsigned short)len);
		r = btproto_peek(&p);
		assert((NULL != r) && (BTPROTO_LOG == r->type));
	}

	btproto_init(&p);

	{
		unsigned char	lax[8] = { BTPROTO_MAGIC, BTPROTO_LOG, 0xffu, 0xffu, 0, 0, 0, 0 };

		btproto_feed(&p, lax, 8u);
		assert(NULL == btproto_peek(&p));

		btproto_feed(&p, raw, (unsigned short)len);
		r = btproto_peek(&p);
		assert((NULL != r) && (BTPROTO_LOG == r->type));
	}

	btproto_init(&p);
	btproto_feed(&p, raw, (unsigned short)len);
	btproto_feed(&p, raw, (unsigned short)len);
	r = btproto_peek(&p);
	assert((NULL != r) && (BTPROTO_LOG == r->type));
	assert(0u != btproto_fail_get(&p));
	btproto_advance(&p);
	assert(NULL == btproto_peek(&p));

	btproto_init(&p);

	{
		unsigned char	data[1024];

		for (i = 0u; 1024u > i; i++)
		{
			data[i] = (unsigned char)(i * 7u);
		}

		len = btproto_data_build(raw, 5u, data, 1024u);
		assert((6u + 1024u + 4u) == (unsigned int)len);
		btproto_feed(&p, raw, (unsigned short)len);
		r = btproto_peek(&p);
		assert((NULL != r) && (BTPROTO_DATA == r->type)
			&& (1026u == r->len) && (0 == memcmp(r->buf + 2, data, 1024u))
			&& (0x05u == r->buf[0]) && (0x00u == r->buf[1]));
		btproto_advance(&p);

		len = btproto_hello_build(raw, 12345u);
		btproto_feed(&p, raw, (unsigned short)len);
		r = btproto_peek(&p);
		assert((NULL != r) && (BTPROTO_HELLO == r->type)
			&& (5u == r->len));

		len = btproto_ack_build(raw, 5u, 0xdeadbeefu);
		assert(14 == len);
	}

	btproto_init(&p);
	len = btproto_build(raw, BTPROTO_LOG, payload, 300u);
	btproto_feed(&p, raw, 3u);
	btproto_feed(&p, raw + 3, (unsigned short)(len - 3));
	r = btproto_peek(&p);
	assert((NULL != r) && (BTPROTO_LOG == r->type)
		&& (0 == memcmp(r->buf, payload, 300u)));

	return 0;
}

