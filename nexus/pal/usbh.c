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

#include "pal/usbh.h"

int usbh_bus_init(const struct usbh_bus *b, const struct usbh_pins *pins)
{
	return b->ops->init(b, pins);
}

void usbh_bus_start(const struct usbh_bus *b)
{
	b->ops->start(b);
}

void usbh_bus_poll(const struct usbh_bus *b)
{
	b->ops->poll(b);
}

enum usbh_state usbh_bus_state_get(const struct usbh_bus *b)
{
	return b->ops->state_get(b);
}

struct usbh_host *usbh_bus_host_handle(const struct usbh_bus *b)
{
	return b->ops->host_handle(b);
}
