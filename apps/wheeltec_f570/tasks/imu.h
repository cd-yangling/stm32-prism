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



#ifndef	__APPS_WHEELTEC_F570_TASKS_IMU_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_IMU_HEADER__

#include <stdint.h>

struct sensor;

struct imu_snapshot
{
	float		roll_rad;
	float		pitch_rad;
	float		yaw_rad;
	float		gx_rads;
	float		gy_rads;
	float		gz_rads;
	float		ax_ms2;
	float		ay_ms2;
	float		az_ms2;
	float		dt_sec;
	uint32_t	sequence;
};

void imu_init(const struct sensor *imu);
void imu_poll(const struct sensor *imu);
const struct imu_snapshot *imu_snapshot_peek(void);
int imu_calib_ok(void);
uint8_t imu_fail_event_cnt(void);
int imu_mahony_kp_apply(uint8_t len, const uint8_t *val);
int imu_mahony_kp_query(uint8_t *buf, unsigned int cap);
int imu_mahony_ki_apply(uint8_t len, const uint8_t *val);
int imu_mahony_ki_query(uint8_t *buf, unsigned int cap);
int imu_pt2_biquad_filter_en_apply(uint8_t len, const uint8_t *val);
int imu_pt2_biquad_filter_en_query(uint8_t *buf, unsigned int cap);

#endif	/*	__APPS_WHEELTEC_F570_TASKS_IMU_HEADER__	*/
