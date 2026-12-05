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

#include "ota.h"
#include "subsys/tty.h"
#include "lib/btproto.h"
#include "lib/btull/btota.h"
#include "lib/gadget/crc32.h"
#include "lib/gadget/util.h"
#include "ramflash.h"

#define	OTA_BUF_SIZE		(64u * 1024u)
#define	OTA_PROTO_VER		1u
#define	ERR_BAD_VER			1u
#define	ERR_TOO_BIG			2u
#define	ERR_BAD_SEQ			3u
#define	ERR_BAD_CRC			4u

static struct btproto		proto;
static unsigned char		img[OTA_BUF_SIZE + 4u] __attribute__((aligned(4)));
static unsigned int			img_size;
static unsigned short		seq_expect;

static void reply(struct tty *bt, const unsigned char *raw, int len)
{
	tty_write(bt, (const char *)raw, (unsigned int)len);
}

static void frame_handle(struct tty *bt, const struct btproto_rec *r)
{
	unsigned char	out[BTPROTO_OUT_MAX];
	int		len;

	switch (r->type)
	{
	case BTPROTO_OTA_HELLO:
	{
		unsigned int	size;

		if ((5u != r->len) || (OTA_PROTO_VER != r->buf[0]))
		{
			break;
		}

		size = get_le32(r->buf + 1);

		if (OTA_BUF_SIZE < size)
		{
			out[0] = ERR_TOO_BIG;
			len = btproto_build(out + 1, BTPROTO_OTA_ERR, out, 1u);
			reply(bt, out + 1, len);
			break;
		}

		img_size = 0u;
		seq_expect = 0u;
		len = btota_hello_ack_build(out, OTA_BUF_SIZE, BUILD_ID);
		reply(bt, out, len);
		break;
	}

	case BTPROTO_OTA_DATA:
	{
		unsigned short	seq;
		unsigned int	dlen;

		if ((2u + 1u) > r->len)
		{
			break;
		}

		seq = get_le16(r->buf);
		dlen = (unsigned int)r->len - 2u;

		if (seq != seq_expect)
		{
			if (((unsigned short)(seq_expect - 1u) == seq)
				&& (dlen <= img_size))
			{
				len = btota_ack_build(out, seq,
					crc32_final(crc32_update(crc32_init(),
						img + (img_size - dlen), dlen)));
				reply(bt, out, len);
			}
			else
			{
				out[0] = ERR_BAD_SEQ;
				len = btproto_build(out + 1, BTPROTO_OTA_ERR, out, 1u);
				reply(bt, out + 1, len);
			}
			break;
		}

		if (OTA_BUF_SIZE < (img_size + dlen))
		{
			out[0] = ERR_TOO_BIG;
			len = btproto_build(out + 1, BTPROTO_OTA_ERR, out, 1u);
			reply(bt, out + 1, len);
			break;
		}

		for (unsigned int i = 0u; dlen > i; i++)
		{
			img[img_size + i] = r->buf[2u + i];
		}

		img_size += dlen;
		seq_expect++;
		len = btota_ack_build(out, seq,
			crc32_final(crc32_update(crc32_init(), r->buf + 2, dlen)));
		reply(bt, out, len);
		break;
	}

	case BTPROTO_OTA_DONE:
	{
		unsigned int	want;

		if (4u != r->len)
		{
			break;
		}

		want = get_le32(r->buf);

		if (crc32_final(crc32_update(crc32_init(), img, img_size)) != want)
		{
			out[0] = ERR_BAD_CRC;
			len = btproto_build(out + 1, BTPROTO_OTA_ERR, out, 1u);
			reply(bt, out + 1, len);
			break;
		}

		out[0] = 0u;
		len = btproto_build(out + 1, BTPROTO_OTA_DONE, out, 1u);
		reply(bt, out + 1, len);

		while (0u != (img_size & 3u))
		{
			img[img_size] = 0xffu;
			img_size++;
		}

		ramflash_selfwrite((const unsigned int *)(void *)img, img_size,
			APP_OFFSET);
		break;
	}

	default:
		break;
	}
}

void ota_init(void)
{
	btproto_init(&proto);
	img_size = 0u;
	seq_expect = 0u;
}

void ota_poll(struct tty *bt)
{
	unsigned char	chunk[64];
	unsigned int	n = 0u;
	int		c;

	while (0 <= (c = tty_getc(bt)))
	{
		chunk[n] = (unsigned char)c;
		n++;

		if ((unsigned int)sizeof(chunk) <= n)
		{
			btproto_feed(&proto, chunk, (unsigned short)n);
			n = 0u;
		}
	}

	if (0u != n)
	{
		btproto_feed(&proto, chunk, (unsigned short)n);
	}

	while (NULL != btproto_peek(&proto))
	{
		frame_handle(bt, btproto_peek(&proto));
		btproto_advance(&proto);
	}
}

