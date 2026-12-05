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

#include <stddef.h>

#include "btproto.h"

#include "lib/gadget/crc32.h"
#include "lib/gadget/util.h"

enum btproto_state
{
	BTPROTO_STATE_MAGIC,
	BTPROTO_STATE_TYPE,
	BTPROTO_STATE_LEN0,
	BTPROTO_STATE_LEN1,
	BTPROTO_STATE_PAYLOAD,
	BTPROTO_STATE_CRC0,
	BTPROTO_STATE_CRC1,
	BTPROTO_STATE_CRC2,
	BTPROTO_STATE_CRC3,
};

static void reset_rx(struct btproto *p)
{
	p->state = BTPROTO_STATE_MAGIC;
	p->pos = 0u;
}

static void emit(struct btproto *p)
{
	if (0u != p->rdy)
	{
		p->fail++;
		return;
	}

	p->ready.type = p->type;
	p->ready.len = p->len;

	for (unsigned int i = 0u; p->len > i; i++)
	{
		p->ready.buf[i] = p->asm_buf[i];
	}

	p->rdy = 1u;
}

void btproto_init(struct btproto *p)
{
	p->state = BTPROTO_STATE_MAGIC;
	p->type = 0u;
	p->len = 0u;
	p->pos = 0u;
	p->crc = 0u;
	p->rx_crc = 0u;
	p->fail = 0u;
	p->rdy = 0u;
}

int btproto_feed(struct btproto *p, const unsigned char *data, unsigned short len)
{
	unsigned int	fed = 0u;

	for (unsigned short i = 0u; len > i; i++)
	{
		unsigned char	ch = data[i];

		switch (p->state)
		{
		case BTPROTO_STATE_MAGIC:

			if (BTPROTO_MAGIC == ch)
			{
				p->state = BTPROTO_STATE_TYPE;
			}

			break;

		case BTPROTO_STATE_TYPE:
			p->type = ch;
			p->crc = crc32_update(crc32_init(), &ch, 1u);
			p->state = BTPROTO_STATE_LEN0;
			break;

		case BTPROTO_STATE_LEN0:
			p->len = (unsigned short)ch;
			p->crc = crc32_update(p->crc, &ch, 1u);
			p->state = BTPROTO_STATE_LEN1;
			break;

		case BTPROTO_STATE_LEN1:
			p->len = (unsigned short)(p->len | ((unsigned short)ch << 8));
			p->crc = crc32_update(p->crc, &ch, 1u);

			if (BTPROTO_LEN_MAX < p->len)
			{
				p->fail++;
				reset_rx(p);
				break;
			}

			p->pos = 0u;

			if (0u == p->len)
			{
				p->state = BTPROTO_STATE_CRC0;
			}
			else
			{
				p->state = BTPROTO_STATE_PAYLOAD;
			}

			break;

		case BTPROTO_STATE_PAYLOAD:
			p->asm_buf[p->pos] = ch;
			p->pos++;
			p->crc = crc32_update(p->crc, &ch, 1u);

			if (p->len == p->pos)
			{
				p->state = BTPROTO_STATE_CRC0;
			}

			break;

		case BTPROTO_STATE_CRC0:
			p->rx_crc = (unsigned int)ch;
			p->state = BTPROTO_STATE_CRC1;
			break;

		case BTPROTO_STATE_CRC1:
			p->rx_crc |= (unsigned int)ch << 8;
			p->state = BTPROTO_STATE_CRC2;
			break;

		case BTPROTO_STATE_CRC2:
			p->rx_crc |= (unsigned int)ch << 16;
			p->state = BTPROTO_STATE_CRC3;
			break;

		case BTPROTO_STATE_CRC3:
			p->rx_crc |= (unsigned int)ch << 24;

			if (crc32_final(p->crc) == p->rx_crc)
			{
				emit(p);
			}
			else
			{
				p->fail++;
			}

			reset_rx(p);
			break;

		default:
			reset_rx(p);
			break;
		}

		fed++;
	}

	return (int)fed;
}

const struct btproto_rec *btproto_peek(const struct btproto *p)
{
	if (0u == p->rdy)
	{
		return NULL;
	}

	return &p->ready;
}

void btproto_advance(struct btproto *p)
{
	p->rdy = 0u;
}

unsigned int btproto_fail_get(const struct btproto *p)
{
	return p->fail;
}

int btproto_build(unsigned char *out, unsigned char type, const unsigned char *payload, unsigned short len)
{
	unsigned int	crc;

	out[0] = BTPROTO_MAGIC;
	out[1] = type;
	put_le16(out + 2, len);

	for (unsigned short i = 0u; len > i; i++)
	{
		out[4u + i] = payload[i];
	}

	crc = crc32_final(crc32_update(crc32_init(), out + 1,
		(unsigned int)(3u + len)));
	put_le32(out + 4u + len, crc);

	return (int)(4u + len + 4u);
}

