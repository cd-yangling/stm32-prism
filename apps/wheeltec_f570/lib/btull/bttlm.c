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
#include <errno.h>

#include "lib/btproto.h"
#include "lib/btull/bttlm.h"
#include "lib/gadget/util.h"

int bttlm_dat_psh_build(unsigned char *out, unsigned char seq, unsigned int ts_us, const unsigned char *fields, unsigned short flen)
{
	unsigned char	pl[BTTLM_PAYLOAD_MAX];

	if (BTTLM_FIELDS_MAX < flen)
	{
		return -EINVAL;
	}

	pl[0] = seq;
	put_le32(pl + 1, ts_us);

	for (unsigned short i = 0u; flen > i; i++)
	{
		pl[BTTLM_HDR_LEN + i] = fields[i];
	}

	return btproto_build(out, BTPROTO_TLM_DAT_PSH, pl, (unsigned short)(BTTLM_HDR_LEN + flen));
}

int bttlm_status_psh_build(unsigned char *out, const unsigned char *pl, unsigned short plen)
{
	return btproto_build(out, BTPROTO_TLM_STATUS_PSH, pl, plen);
}
