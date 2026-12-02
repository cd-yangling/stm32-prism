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

#ifndef	__APPS_WHEELTEC_F570_BOARD_HEADER__
#define	__APPS_WHEELTEC_F570_BOARD_HEADER__

struct led_dev;
struct pin_desc;
struct sensor;
struct tty;
struct lc307;
struct stp23l;
struct usbh_bus;
struct esc_desc;

struct board
{
	const struct led_dev	*led1;
	const struct led_dev	*led2;
	const struct pin_desc	*buzzer;
	const struct sensor		*vbat_sen;
	const struct sensor		*imu;
	struct tty				*console;
	struct lc307			*oflow;
	struct stp23l			*laser;
	const struct usbh_bus	*usbh;
	struct tty				*bt;
	const struct esc_desc	*esc;
};

extern const struct board board;

#endif	//	__APPS_WHEELTEC_F570_BOARD_HEADER__
