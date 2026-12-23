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


#ifndef	__APPS_WHEELTEC_F570_LIB_KF_KALMAN_FILTER_POSITION_HEADER__
#define	__APPS_WHEELTEC_F570_LIB_KF_KALMAN_FILTER_POSITION_HEADER__

struct kalman_filter_position
{
	float px;
	float vx;
	float py;
	float vy;

	float px_mat[2][2];
	float py_mat[2][2];

	float q_pos;
	float q_vel;
	float r_oflow;
};

void kalman_filter_position_init(struct kalman_filter_position *kf, float q_vel, float r_oflow);

void kalman_filter_position_predict(struct kalman_filter_position *kf, float dt, float ax_world, float ay_world);

void kalman_filter_position_meas(float oflow_rad_x, float oflow_rad_y,
	float gyro_rad_x, float gyro_rad_y, float height_m,
	float yaw_cos, float yaw_sin, float *vx_mps, float *vy_mps);

int kalman_filter_position_update(struct kalman_filter_position *kf,
	float oflow_rad_x, float oflow_rad_y,
	float gyro_rad_x, float gyro_rad_y,
	float height_m, float yaw_cos, float yaw_sin);

void kalman_filter_position_reset_position(struct kalman_filter_position *kf);

#endif	/*	__APPS_WHEELTEC_F570_LIB_KF_KALMAN_FILTER_POSITION_HEADER__	*/
