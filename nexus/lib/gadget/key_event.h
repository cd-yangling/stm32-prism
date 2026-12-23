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

#ifndef	__NEXUS_LIB_GADGET_KEY_EVENT_HEADER__
#define	__NEXUS_LIB_GADGET_KEY_EVENT_HEADER__

#include <stdint.h>

enum key_event
{
	KEY_EVENT_NONE = 0,
	KEY_EVENT_SINGLE_CLICK,
	KEY_EVENT_DOUBLE_CLICK,
	KEY_EVENT_LONG_PRESS,
};

struct key_event_cfg
{
	uint16_t	double_ms;
	uint16_t	long_ms;
};

struct key_event_det
{
	const struct key_event_cfg	*cfg;
	uint8_t			state;
	uint32_t		since_ms;
};

void key_event_init(struct key_event_det *det, const struct key_event_cfg *cfg);
enum key_event key_event_update(struct key_event_det *det, int pressed, uint32_t now_ms);

#endif	//	__NEXUS_LIB_GADGET_KEY_EVENT_HEADER__
