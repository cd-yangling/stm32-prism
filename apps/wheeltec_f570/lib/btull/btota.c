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

#include "btota.h"

#include "lib/btproto.h"
#include "lib/gadget/crc32.h"
#include "lib/gadget/util.h"

int btota_hello_build(unsigned char *out, unsigned int image_size)
{
	unsigned char	payload[5];

	payload[0] = 1u;
	put_le32(payload + 1, image_size);

	return btproto_build(out, BTPROTO_OTA_HELLO, payload, 5u);
}

int btota_hello_ack_build(unsigned char *out, unsigned int capacity, unsigned int build_id)
{
	unsigned char	payload[8];

	put_le32(payload, capacity);
	put_le32(payload + 4, build_id);

	return btproto_build(out, BTPROTO_OTA_HELLO_ACK, payload, 8u);
}

int btota_data_build(unsigned char *out, unsigned short seq, const unsigned char *data, unsigned short dlen)
{
	unsigned int	crc;

	out[0] = BTPROTO_MAGIC;
	out[1] = BTPROTO_OTA_DATA;
	put_le16(out + 2, (unsigned short)(2u + dlen));
	put_le16(out + 4, seq);

	for (unsigned short i = 0u; dlen > i; i++)
	{
		out[6u + i] = data[i];
	}

	crc = crc32_final(crc32_update(crc32_init(), out + 1,
		(unsigned int)(3u + 2u + dlen)));
	put_le32(out + 6u + dlen, crc);

	return (int)(6u + dlen + 4u);
}

int btota_ack_build(unsigned char *out, unsigned short seq, unsigned int crc)
{
	unsigned char	payload[6];

	put_le16(payload, seq);
	put_le32(payload + 2, crc);

	return btproto_build(out, BTPROTO_OTA_ACK, payload, 6u);
}

int btota_done_build(unsigned char *out, unsigned int crc)
{
	unsigned char	payload[4];

	put_le32(payload, crc);

	return btproto_build(out, BTPROTO_OTA_DONE, payload, 4u);
}
