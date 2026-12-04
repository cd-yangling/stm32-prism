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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <bluetooth/bluetooth.h>
#include <bluetooth/rfcomm.h>

#include "../lib/btproto.h"
#include "lib/gadget/crc32.h"
#include "lib/gadget/util.h"

#define	ACK_TIMEOUT_MS		500
#define	HELLO_TIMEOUT_MS	2000
#define	DONE_TIMEOUT_MS		1500
#define	RETRY_MAX			3
#define	RECONNECT_TRY		30
#define	CHUNK				BTPROTO_BLOCK

static unsigned int elapsed_ms(const struct timeval *t0)
{
	struct timeval	now;

	gettimeofday(&now, NULL);
	return (unsigned int)((now.tv_sec - t0->tv_sec) * 1000u
		+ (now.tv_usec - t0->tv_usec) / 1000u);
}

static int rx_fill(int fd, struct btproto *p)
{
	unsigned char	buf[256];
	struct timeval	tv = { 0, 300 * 1000 };
	fd_set		rfds;
	int		n;

	FD_ZERO(&rfds);
	FD_SET(fd, &rfds);

	if (0 >= select(fd + 1, &rfds, NULL, NULL, &tv))
	{
		return 0;
	}

	n = (int)read(fd, buf, sizeof(buf));

	if (0 >= n)
	{
		return -1;
	}

	btproto_feed(p, buf, (unsigned short)n);
	return n;
}

static int frame_wait(int fd, struct btproto *p, unsigned char type,
		unsigned int timeout_ms, const struct btproto_rec **out)
{
	struct timeval	t0;

	gettimeofday(&t0, NULL);

	for (;;)
	{
		while (NULL == btproto_peek(p))
		{
			if (elapsed_ms(&t0) > timeout_ms)
			{
				return -1;
			}

			if (0 > rx_fill(fd, p))
			{
				return -1;
			}
		}

		if (type == btproto_peek(p)->type)
		{
			*out = btproto_peek(p);
			return 0;
		}

		btproto_advance(p);
	}
}

static int conn_open(const char *mac)
{
	struct sockaddr_rc	addr;
	bdaddr_t		bd;
	int			fd;
	int			i;

	str2ba(mac, &bd);

	for (i = 0; RECONNECT_TRY > i; i++)
	{
		fd = socket(AF_BLUETOOTH, SOCK_STREAM, BTPROTO_RFCOMM);

		if (0 > fd)
		{
			return -1;
		}

		memset(&addr, 0, sizeof(addr));
		addr.rc_family = AF_BLUETOOTH;
		addr.rc_channel = 1;
		addr.rc_bdaddr = bd;

		if (0 == connect(fd, (struct sockaddr *)&addr, sizeof(addr)))
		{
			return fd;
		}

		close(fd);
		sleep(1);
		printf("connect retry %d/%d\n", i + 1, RECONNECT_TRY);
	}

	return -1;
}

int main(int argc, char **argv)
{
	struct btproto		p;
	const struct btproto_rec	*rec;
	unsigned char		*img;
	unsigned char		out[BTPROTO_OUT_MAX];
	unsigned int		img_size;
	unsigned int		build_id;
	unsigned int		capacity;
	unsigned int		peer_build;
	unsigned int		seq = 0u;
	unsigned int		off = 0u;
	unsigned int		full_crc;
	int			fd;
	int			len;
	int			img_fd;
	int			try;
	int			force;

	if ((4 != argc) && (5 != argc))
	{
		printf("usage: btupload <mac> <firmware.bin> <build_id> [force]\n");
		return 1;
	}

	force = (5 == argc);
	build_id = (unsigned int)strtoul(argv[3], NULL, 16);

	signal(SIGPIPE, SIG_IGN);

	img_fd = open(argv[2], O_RDONLY);

	if (0 > img_fd)
	{
		printf("open %s failed\n", argv[2]);
		return 1;
	}

	img_size = (unsigned int)lseek(img_fd, 0, SEEK_END);
	lseek(img_fd, 0, SEEK_SET);
	img = malloc(img_size + 4u);

	if (NULL == img)
	{
		printf("oom\n");
		return 1;
	}

	if ((ssize_t)img_size != read(img_fd, img, img_size))
	{
		printf("read failed\n");
		return 1;
	}

	close(img_fd);
	printf("image %u bytes build=%08x\n", img_size, build_id);

	fd = conn_open(argv[1]);

	if (0 > fd)
	{
		printf("connect failed\n");
		return 1;
	}

	btproto_init(&p);
	len = btproto_hello_build(out, img_size);
	write(fd, out, (size_t)len);

	if (0 != frame_wait(fd, &p, BTPROTO_HELLO_ACK, HELLO_TIMEOUT_MS, &rec))
	{
		printf("no hello ack\n");
		return 1;
	}

	capacity = get_le32(rec->buf);
	peer_build = get_le32(rec->buf + 4);
	btproto_advance(&p);
	printf("peer capacity=%u build=%08x\n", capacity, peer_build);

	if ((build_id == peer_build) && !force)
	{
		printf("SKIP flash (build %08x on peer) - uncommitted changes need UPGRADE_FORCE=1\n",
			peer_build);
		close(fd);
		return 0;
	}

	if (capacity < img_size)
	{
		printf("image too big for peer\n");
		return 1;
	}

	while (img_size > off)
	{
		unsigned int	dlen = img_size - off;

		if (CHUNK < dlen)
		{
			dlen = CHUNK;
		}

		for (try = 0; RETRY_MAX > try; try++)
		{
			len = btproto_data_build(out, (unsigned short)seq,
				img + off, (unsigned short)dlen);
			write(fd, out, (size_t)len);
			btproto_init(&p);

			if (0 == frame_wait(fd, &p, BTPROTO_ACK,
				ACK_TIMEOUT_MS, &rec))
			{
				break;
			}
		}

		if (RETRY_MAX == try)
		{
			printf("block %u failed after retries\n", seq);
			return 1;
		}

		btproto_advance(&p);
		off += dlen;
		seq++;

		if (0u == (seq & 0xfu))
		{
			printf("sent %u/%u\n", off, img_size);
		}
	}

	full_crc = crc32_final(crc32_update(crc32_init(), img, img_size));
	len = btproto_done_build(out, full_crc);
	write(fd, out, (size_t)len);

	if (0 == frame_wait(fd, &p, BTPROTO_DONE, DONE_TIMEOUT_MS, &rec))
	{
		printf("device accepted, flashing\n");
		btproto_advance(&p);
	}
	else if ((NULL != btproto_peek(&p))
		&& (BTPROTO_ERR == btproto_peek(&p)->type))
	{
		printf("device refused err=%u\n", btproto_peek(&p)->buf[0]);
		return 1;
	}
	else
	{
		printf("no done echo, link may drop\n");
	}

	close(fd);
	sleep(2);

	fd = conn_open(argv[1]);

	if (0 > fd)
	{
		printf("reconnect failed\n");
		return 1;
	}

	btproto_init(&p);
	len = btproto_hello_build(out, 0u);
	write(fd, out, (size_t)len);

	if (0 != frame_wait(fd, &p, BTPROTO_HELLO_ACK, HELLO_TIMEOUT_MS, &rec))
	{
		printf("no hello ack after reboot\n");
		return 1;
	}

	peer_build = get_le32(rec->buf + 4);
	close(fd);

	if (build_id == peer_build)
	{
		printf("upgrade ok build=%08x\n", peer_build);
		return 0;
	}

	printf("build mismatch want=%08x got=%08x\n", build_id, peer_build);
	return 1;
}

