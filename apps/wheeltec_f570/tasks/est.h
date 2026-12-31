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

#ifndef	__APPS_WHEELTEC_F570_TASKS_EST_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_EST_HEADER__

#include <stdint.h>

struct est_snapshot
{
	float	z_m;
	float	vz_mps;
	float	baz_ms2;
	float	vx_mps;
	float	vy_mps;
	float	px_m;
	float	py_m;
	uint8_t	oflow_ok;
};

void est_init(void);
void est_poll(void);
const struct est_snapshot *est_snapshot_peek(void);
int est_range_delay_apply(uint8_t len, const uint8_t *val);
int est_range_delay_query(uint8_t *buf, unsigned int cap);
int est_k1_q_apply(uint8_t len, const uint8_t *val);
int est_k1_q_query(uint8_t *buf, unsigned int cap);
int est_k1_r_apply(uint8_t len, const uint8_t *val);
int est_k1_r_query(uint8_t *buf, unsigned int cap);
int est_k2_q_vel_apply(uint8_t len, const uint8_t *val);
int est_k2_q_vel_query(uint8_t *buf, unsigned int cap);
int est_k2_q_bias_apply(uint8_t len, const uint8_t *val);
int est_k2_q_bias_query(uint8_t *buf, unsigned int cap);
int est_k2_r_apply(uint8_t len, const uint8_t *val);
int est_k2_r_query(uint8_t *buf, unsigned int cap);
int est_k3_q_vel_apply(uint8_t len, const uint8_t *val);
int est_k3_q_vel_query(uint8_t *buf, unsigned int cap);
int est_k3_r_apply(uint8_t len, const uint8_t *val);
int est_k3_r_query(uint8_t *buf, unsigned int cap);
int est_oflow_reset_apply(uint8_t len, const uint8_t *val);
int est_oflow_reset_query(uint8_t *buf, unsigned int cap);
int est_oflow_min_alt_apply(uint8_t len, const uint8_t *val);
int est_oflow_min_alt_query(uint8_t *buf, unsigned int cap);

#endif	/*	__APPS_WHEELTEC_F570_TASKS_EST_HEADER__	*/
