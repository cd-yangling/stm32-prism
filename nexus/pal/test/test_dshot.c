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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pal/dshot.h"

static uint16_t decode(uint16_t val, uint32_t telem)
{
	uint16_t	packet = (uint16_t)((val << 1) | (telem ? 1u : 0u));
	uint8_t		crc = (uint8_t)((packet ^ (packet >> 4) ^ (packet >> 8)) & 0x0Fu);

	return (uint16_t)((packet << 4) | crc);
}

static void test_frame1(void)
{
	for (uint32_t v = 0u; v <= 2047u; v++)
	{
		for (uint32_t t = 0u; t < 2u; t++)
		{
			assert(dshot_frame((uint16_t)v, t) == decode((uint16_t)v, t));
		}
	}
}

static void test_frame2(void)
{
	for (uint32_t v = 2048u; v <= 4095u; v++)
	{
		for (uint32_t t = 0u; t < 2u; t++)
		{
			assert(dshot_frame((uint16_t)v, t) == dshot_frame(DSHOT_THROTTLE_MAX, t));
		}
	}
}

static void test_frame3(void)
{
	assert(0x0000u == dshot_frame(DSHOT_VALUE_STOP, 0u));
	assert(0x0011u == dshot_frame(DSHOT_VALUE_STOP, 1u));
	assert(0x0606u == dshot_frame(DSHOT_THROTTLE_MIN, 0u));
	assert(0xFFEEu == dshot_frame(DSHOT_THROTTLE_MAX, 0u));
	assert(0x0189u == dshot_frame(DSHOT_CMD_SAVE_SETTINGS, 0u));
	assert(0x028Au == dshot_frame(DSHOT_CMD_SPIN_DIRECTION_NORMAL, 0u));
}

static void test_fill1(void)
{
	uint16_t	buf[20u * 4u];
	uint16_t	buf1[20u];
	uint16_t	fr = 0x8001u;
	uint32_t	r;

	memset(buf, 0xAA, sizeof(buf));
	memset(buf1, 0xAA, sizeof(buf1));

	r = dshot_fill(buf, 4u, fr, 210u, 420u, 4u);
	assert(20u == r);

	assert(420u == buf[0u * 4u]);
	assert(420u == buf[15u * 4u]);
	for (uint32_t i = 1u; i < 15u; i++)
	{
		assert(210u == buf[i * 4u]);
	}
	for (uint32_t i = 16u; i < 20u; i++)
	{
		assert(0u == buf[i * 4u]);
	}
	for (uint32_t i = 0u; i < 20u; i++)
	{
		assert(0xAAAAu == buf[i * 4u + 1u]);
		assert(0xAAAAu == buf[i * 4u + 2u]);
		assert(0xAAAAu == buf[i * 4u + 3u]);
	}

	r = dshot_fill(buf1, 1u, fr, 7u, 14u, 4u);
	assert(20u == r);
	assert(14u == buf1[0u]);
	assert(14u == buf1[15u]);
	for (uint32_t i = 1u; i < 15u; i++)
	{
		assert(7u == buf1[i]);
	}
	for (uint32_t i = 16u; i < 20u; i++)
	{
		assert(0u == buf1[i]);
	}
}

int main(void)
{
	test_frame1();
	test_frame2();
	test_frame3();
	test_fill1();

	printf("test_dshot all green\n");
	return 0;
}
