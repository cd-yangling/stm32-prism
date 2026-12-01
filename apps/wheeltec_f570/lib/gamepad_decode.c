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

/* 从轮趣科技官方源码 bsp_ps2.c 移植 */

#include <stdint.h>
#include "lib/gamepad_decode.h"

static void gamepad_set_bit(uint16_t *state, uint8_t state_bit, uint8_t bit)
{
	if (1u == state_bit)
	{
		*state |= (uint16_t)(1u << bit);
	}
	else
	{
		*state &= (uint16_t)~(1u << bit);
	}
}

void gamepad_decode_pc(struct gamepad_usb_dat *out, const uint8_t *data)
{
	uint8_t tmp_bool = 0;

	out->lx = data[3];
	out->ly = data[4];
	out->rx = data[5];
	out->ry = data[6];

	tmp_bool = (data[1] >> 0) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 0);

	tmp_bool = (data[1] >> 1) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 3);

	tmp_bool = (data[1] >> 2) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 1);

	tmp_bool = (data[1] >> 3) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 2);

	tmp_bool = (data[0] >> 4) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 10);

	tmp_bool = (data[0] >> 5) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 11);

	tmp_bool = (data[0] >> 6) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 8);

	tmp_bool = (data[0] >> 7) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 9);

	tmp_bool = (data[0] >> 0) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 12);

	tmp_bool = (data[0] >> 1) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 13);

	tmp_bool = (data[0] >> 2) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 14);

	tmp_bool = (data[0] >> 3) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 15);

	tmp_bool = data[2] & 0x0F;

	if (0x0F == tmp_bool)
	{
		gamepad_set_bit(&out->keys, 0, 4);
		gamepad_set_bit(&out->keys, 0, 5);
		gamepad_set_bit(&out->keys, 0, 6);
		gamepad_set_bit(&out->keys, 0, 7);
	}
	else if (0u == (tmp_bool & 0x01))
	{
		switch ((tmp_bool >> 1) & 0x03)
		{
		case 0x00:
			gamepad_set_bit(&out->keys, 1, 4);
			break;
		case 0x01:
			gamepad_set_bit(&out->keys, 1, 5);
			break;
		case 0x02:
			gamepad_set_bit(&out->keys, 1, 6);
			break;
		case 0x03:
			gamepad_set_bit(&out->keys, 1, 7);
			break;
		default:
			break;
		}
	}
	else
	{
		switch ((tmp_bool >> 1) & 0x03)
		{
		case 0x00:
			gamepad_set_bit(&out->keys, 1, 4);
			gamepad_set_bit(&out->keys, 1, 5);
			break;
		case 0x01:
			gamepad_set_bit(&out->keys, 1, 6);
			gamepad_set_bit(&out->keys, 1, 5);
			break;
		case 0x02:
			gamepad_set_bit(&out->keys, 1, 6);
			gamepad_set_bit(&out->keys, 1, 7);
			break;
		case 0x03:
			gamepad_set_bit(&out->keys, 1, 4);
			gamepad_set_bit(&out->keys, 1, 7);
			break;
		default:
			break;
		}
	}
}

void gamepad_decode_android(struct gamepad_usb_dat *out, const uint8_t *data)
{
	uint8_t tmp_bool = 0;
	uint8_t rm_val;

	if ((0u == data[6]) && (0u == data[7]))
	{
		rm_val = 128u;
	}
	else
	{
		rm_val = data[6];
	}
	out->lx = rm_val;

	if ((0u == data[8]) && (0u == data[9]))
	{
		rm_val = 128u;
	}
	else
	{
		rm_val = data[8];
	}
	out->ly = (uint8_t)(255u - rm_val);

	if ((0u == data[10]) && (0u == data[11]))
	{
		rm_val = 128u;
	}
	else
	{
		rm_val = data[10];
	}
	out->rx = rm_val;

	if ((0u == data[12]) && (0u == data[13]))
	{
		rm_val = 128u;
	}
	else
	{
		rm_val = data[12];
	}
	out->ry = (uint8_t)(255u - rm_val);

	tmp_bool = (data[2] >> 0) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 4);

	tmp_bool = (data[2] >> 3) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 5);

	tmp_bool = (data[2] >> 1) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 6);

	tmp_bool = (data[2] >> 2) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 7);

	tmp_bool = (data[2] >> 5) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 0);

	tmp_bool = (data[2] >> 4) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 3);

	tmp_bool = (data[2] >> 6) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 1);

	tmp_bool = (data[2] >> 7) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 2);

	tmp_bool = (data[3] >> 0) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 10);

	tmp_bool = (data[3] >> 1) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 11);

	if (0xffu == data[4])
	{
		tmp_bool = 1u;
	}
	else
	{
		tmp_bool = 0u;
	}
	gamepad_set_bit(&out->keys, tmp_bool, 8);

	if (0xffu == data[5])
	{
		tmp_bool = 1u;
	}
	else
	{
		tmp_bool = 0u;
	}
	gamepad_set_bit(&out->keys, tmp_bool, 9);

	tmp_bool = (data[3] >> 4) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 14);

	tmp_bool = (data[3] >> 5) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 13);

	tmp_bool = (data[3] >> 6) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 15);

	tmp_bool = (data[3] >> 7) & 0x01;
	gamepad_set_bit(&out->keys, tmp_bool, 12);
}
