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

#ifndef	__APPS_WHEELTEC_F570_TASKS_MOTOR_TEST_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_MOTOR_TEST_HEADER__

#include <stdint.h>

#if defined(CONFIG_MOTOR_TEST)

struct esc_desc;

void motor_test_init(void);
void motor_test_poll(const struct esc_desc *e);
int motor_test_en_apply(uint8_t len, const uint8_t *val);
int motor_test_en_query(uint8_t *buf, unsigned int cap);
int motor_test_sel_apply(uint8_t len, const uint8_t *val);
int motor_test_sel_query(uint8_t *buf, unsigned int cap);
int motor_test_thr_apply(uint8_t len, const uint8_t *val);
int motor_test_thr_query(uint8_t *buf, unsigned int cap);

#endif	/*	CONFIG_MOTOR_TEST	*/

#endif	/*	__APPS_WHEELTEC_F570_TASKS_MOTOR_TEST_HEADER__	*/
