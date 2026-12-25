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

#ifndef	__APPS_WHEELTEC_F570_LIB_BTULL_BTTLM_HEADER__
#define	__APPS_WHEELTEC_F570_LIB_BTULL_BTTLM_HEADER__

#include <stdint.h>

#include "lib/btproto.h"

/*
 * TLM 数据帧 payload 布局(DAT_PSH):
 *
 *  seq          ts_us LE32    fields[flen]
 *  1B           4B            flen B (flen <= 256)
 *  [0]          [1..4]        [5 .. 5+flen-1]
 */

#define	BTTLM_HDR_LEN			5u
#define	BTTLM_FIELDS_MAX		256u
#define	BTTLM_PAYLOAD_MAX		(BTTLM_HDR_LEN + BTTLM_FIELDS_MAX)
#define	BTTLM_FRAME_OVERHEAD	(BTTLM_HDR_LEN + BTPROTO_OVERHEAD)

int bttlm_dat_psh_build(unsigned char *out, unsigned char seq, unsigned int ts_us, const unsigned char *fields, unsigned short flen);
int bttlm_status_psh_build(unsigned char *out, const unsigned char *pl, unsigned short plen);

#endif	/*	__APPS_WHEELTEC_F570_LIB_BTULL_BTTLM_HEADER__	*/
