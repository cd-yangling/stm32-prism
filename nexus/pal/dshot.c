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

#include <errno.h>
#include <stddef.h>
#include "pal/dshot.h"

uint16_t dshot_frame(uint16_t value, uint32_t telem)
{
	uint16_t	packet;
	uint16_t	crc;

	if (DSHOT_THROTTLE_MAX < value)
	{
		value = DSHOT_THROTTLE_MAX;
	}

	packet = (uint16_t)(value << 1);
	if (0u != telem)
	{
		packet |= 1u;
	}

	crc = (uint16_t)((packet ^ (packet >> 4) ^ (packet >> 8)) & 0x0Fu);

	return (uint16_t)((packet << 4) | crc);
}

uint32_t dshot_fill(uint16_t *buf, uint32_t stride, uint16_t frame,
			uint32_t pulse0, uint32_t pulse1, uint32_t tail)
{
	uint32_t	i;

	for (i = 0u; i < DSHOT_FRAME_BITS; i++)
	{
		if (0u != (frame & 0x8000u))
		{
			buf[i * stride] = pulse1;
		}
		else
		{
			buf[i * stride] = pulse0;
		}
		frame = (uint16_t)(frame << 1);
	}

	for (; i < DSHOT_FRAME_BITS + tail; i++)
	{
		buf[i * stride] = 0u;
	}

	return i;
}

int dshot_init(const struct dshot_dev *d, const struct dshot_cfg *c)
{
	if ((NULL == d) || (NULL == d->ops) || (NULL == d->ops->init) || (NULL == c))
	{
		return -ENOSYS;
	}

	return d->ops->init(d, c);
}

int dshot_write(const struct dshot_dev *d, const uint16_t *v, uint32_t n)
{
	if ((NULL == d) || (NULL == d->ops) || (NULL == d->ops->write))
	{
		return -ENOSYS;
	}

	if ((NULL == v) || (0u == n))
	{
		return -EINVAL;
	}

	return d->ops->write(d, v, n);
}

int dshot_stop(const struct dshot_dev *d)
{
	if ((NULL == d) || (NULL == d->ops) || (NULL == d->ops->stop))
	{
		return -ENOSYS;
	}

	return d->ops->stop(d);
}
