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

#include <math.h>
#include "lib/kf/kalman_filter_altitude.h"

void kalman_filter_altitude_init(struct kalman_filter_altitude *kf, float init_z, float q_vel, float q_bias, float r_laser)
{
	kf->z   = init_z;
	kf->vz  = 0.0f;
	kf->baz = 0.0f;

	kf->p[0][0] = 0.1f;
	kf->p[0][1] = 0.0f;
	kf->p[0][2] = 0.0f;
	kf->p[1][0] = 0.0f;
	kf->p[1][1] = 1.0f;
	kf->p[1][2] = 0.0f;
	kf->p[2][0] = 0.0f;
	kf->p[2][1] = 0.0f;
	kf->p[2][2] = 0.5f;

	kf->q_pos   = 0.001f;
	kf->q_vel   = (q_vel > 0.0f) ? q_vel : 0.05f;
	kf->q_bias  = (q_bias > 0.0f) ? q_bias : 0.001f;
	kf->r_laser = (r_laser > 0.0f) ? r_laser : 0.02f;

	kf->k[0] = 0.0f;
	kf->k[1] = 0.0f;
	kf->k[2] = 0.0f;
}

void kalman_filter_altitude_predict(struct kalman_filter_altitude *kf, float acc_z_world, float dt)
{
	if (isnan(dt) || dt <= 0.0f)
	{
		return;
	}

	float dt2 = dt * dt;
	float half_dt2 = 0.5f * dt2;

	float a_eff = acc_z_world - kf->baz;

	kf->z  += kf->vz * dt + half_dt2 * a_eff;
	kf->vz += a_eff * dt;

	float p00 = kf->p[0][0], p01 = kf->p[0][1], p02 = kf->p[0][2];
	float p11 = kf->p[1][1], p12 = kf->p[1][2];
	float p22 = kf->p[2][2];

	float m00 = p00 + dt * p01 - half_dt2 * p02;
	float m01 = p01 + dt * p11 - half_dt2 * p12;
	float m02 = p02 + dt * p12 - half_dt2 * p22;

	float m11 = p11 - dt * p12;
	float m12 = p12 - dt * p22;

	float m22 = p22;

	kf->p[0][0] = m00 + dt * m01 - half_dt2 * m02 + (kf->q_pos * dt);
	kf->p[0][1] = m01 - dt * m02;
	kf->p[0][2] = m02;

	kf->p[1][0] = kf->p[0][1];
	kf->p[1][1] = m11 - dt * m12 + (kf->q_vel * dt);
	kf->p[1][2] = m12;

	kf->p[2][0] = kf->p[0][2];
	kf->p[2][1] = kf->p[1][2];
	kf->p[2][2] = m22 + (kf->q_bias * dt);
}

void kalman_filter_altitude_update(struct kalman_filter_altitude *kf, float laser_z)
{
	float y = laser_z - kf->z;

	float s = kf->p[0][0] + kf->r_laser;
	if (isnan(s) || s <= 1e-6f)
	{
		return;
	}

	float inv_s = 1.0f / s;

	kf->k[0] = kf->p[0][0] * inv_s;
	kf->k[1] = kf->p[1][0] * inv_s;
	kf->k[2] = kf->p[2][0] * inv_s;

	kf->z   += kf->k[0] * y;
	kf->vz  += kf->k[1] * y;
	kf->baz += kf->k[2] * y;

	float p00 = kf->p[0][0], p01 = kf->p[0][1], p02 = kf->p[0][2];

	kf->p[0][0] -= kf->k[0] * p00;
	kf->p[0][1] -= kf->k[0] * p01;
	kf->p[0][2] -= kf->k[0] * p02;

	kf->p[1][0] -= kf->k[1] * p00;
	kf->p[1][1] -= kf->k[1] * p01;
	kf->p[1][2] -= kf->k[1] * p02;

	kf->p[2][0] -= kf->k[2] * p00;
	kf->p[2][1] -= kf->k[2] * p01;
	kf->p[2][2] -= kf->k[2] * p02;

	kf->p[1][0] = kf->p[0][1];
	kf->p[2][0] = kf->p[0][2];
	kf->p[2][1] = kf->p[1][2];
}
