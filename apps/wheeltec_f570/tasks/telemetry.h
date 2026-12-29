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

#ifndef	__APPS_WHEELTEC_F570_TASKS_TELEMETRY_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_TELEMETRY_HEADER__

#include <stdint.h>

struct tty;

enum tlm_ch
{
	TLM_CH_VBAT						= 0,
	TLM_CH_MAX_LOAD					= 1,
	TLM_CH_CUR_LOAD					= 2,
	TLM_CH_OFLOW_FX_RAD				= 3,
	TLM_CH_OFLOW_FY_RAD				= 4,
	TLM_CH_LASER_DIST_MM			= 5,
	TLM_CH_IMU_ROLL_RAD				= 6,
	TLM_CH_IMU_PITCH_RAD			= 7,
	TLM_CH_IMU_YAW_RAD				= 8,
	TLM_CH_IMU_GX_RADS				= 9,
	TLM_CH_IMU_GY_RADS				= 10,
	TLM_CH_IMU_GZ_RADS				= 11,
	TLM_CH_IMU_AX_MS2				= 12,
	TLM_CH_IMU_AY_MS2				= 13,
	TLM_CH_IMU_AZ_MS2				= 14,
	TLM_CH_EST_Z_M					= 15,
	TLM_CH_EST_VZ_MPS				= 16,
	TLM_CH_EST_BAZ_MS2				= 17,
	TLM_CH_EST_ACCZW_MS2			= 18,
	/* bit 19/20 保留*/
	TLM_CH_EST_VX_MPS				= 21,
	TLM_CH_EST_VY_MPS				= 22,
	TLM_CH_EST_PX_M					= 23,
	TLM_CH_EST_PY_M					= 24,
	TLM_CH_RC_ROLL_CMD				= 25,
	TLM_CH_RC_PITCH_CMD				= 26,
	TLM_CH_RC_YAW_RATE_CMD			= 27,
	TLM_CH_RC_CLIMB_RATE_CMD		= 28,
	TLM_CH_CTL_ROLL_RATE_OUT		= 29,
	TLM_CH_CTL_PITCH_RATE_OUT		= 30,
	TLM_CH_CTL_YAW_RATE_OUT			= 31,
	TLM_CH_CTL_ROLL_ANGLES_OUT		= 32,
	TLM_CH_CTL_PITCH_ANGLES_OUT		= 33,
	TLM_CH_N,
};

void telemetry_init(void);
int telemetry_feed_int(uint8_t ch, int32_t val);
int telemetry_feed_flt(uint8_t ch, float val);
void telemetry_push(struct tty *bt);
int telemetry_mask_apply(uint8_t len, const uint8_t *val);
int telemetry_mask_query(uint8_t *buf, unsigned int cap);
int telemetry_en_apply(uint8_t len, const uint8_t *val);
int telemetry_en_query(uint8_t *buf, unsigned int cap);

#endif	/*	__APPS_WHEELTEC_F570_TASKS_TELEMETRY_HEADER__	*/
