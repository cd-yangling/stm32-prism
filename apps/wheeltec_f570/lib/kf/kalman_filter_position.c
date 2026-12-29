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
#include "lib/kf/kalman_filter_position.h"

void kalman_filter_position_init(struct kalman_filter_position *kf, float q_vel, float r_oflow)
{
	kf->px = 0.0f;
	kf->vx = 0.0f;
	kf->py = 0.0f;
	kf->vy = 0.0f;

	kf->px_mat[0][0] = 0.1f;
	kf->px_mat[0][1] = 0.0f;
	kf->px_mat[1][0] = 0.0f;
	kf->px_mat[1][1] = 0.5f;

	kf->py_mat[0][0] = 0.1f;
	kf->py_mat[0][1] = 0.0f;
	kf->py_mat[1][0] = 0.0f;
	kf->py_mat[1][1] = 0.5f;

	kf->q_pos  = 0.001f;
	kf->q_vel  = (q_vel > 0.0f)  ? q_vel  : 0.05f;
	kf->r_oflow = (r_oflow > 0.0f) ? r_oflow : 0.03f;
}

void kalman_filter_position_predict(struct kalman_filter_position *kf, float dt, float ax_world, float ay_world)
{
	if (isnan(dt) || dt <= 0.0f)
	{
		return;
	}

	float half_dt2 = 0.5f * dt * dt;

	kf->px += kf->vx * dt + half_dt2 * ax_world;
	kf->vx += ax_world * dt;

	kf->py += kf->vy * dt + half_dt2 * ay_world;
	kf->vy += ay_world * dt;

	float px00 = kf->px_mat[0][0], px01 = kf->px_mat[0][1];
	float px10 = kf->px_mat[1][0], px11 = kf->px_mat[1][1];

	kf->px_mat[0][0] = px00 + dt * (px10 + px01) + dt * dt * px11 + kf->q_pos * dt;
	kf->px_mat[0][1] = px01 + dt * px11;
	kf->px_mat[1][0] = px10 + dt * px11;
	kf->px_mat[1][1] = px11 + kf->q_vel * dt;

	float py00 = kf->py_mat[0][0], py01 = kf->py_mat[0][1];
	float py10 = kf->py_mat[1][0], py11 = kf->py_mat[1][1];

	kf->py_mat[0][0] = py00 + dt * (py10 + py01) + dt * dt * py11 + kf->q_pos * dt;
	kf->py_mat[0][1] = py01 + dt * py11;
	kf->py_mat[1][0] = py10 + dt * py11;
	kf->py_mat[1][1] = py11 + kf->q_vel * dt;
}

void kalman_filter_position_meas(float oflow_rad_x, float oflow_rad_y,
	float gyro_rad_x, float gyro_rad_y, float height_m,
	float yaw_cos, float yaw_sin, float *vx_mps, float *vy_mps)
{
	float vx_body_mps = (oflow_rad_x - gyro_rad_y) * height_m;
	float vy_body_mps = (oflow_rad_y + gyro_rad_x) * height_m;

	*vx_mps = yaw_cos * vx_body_mps - yaw_sin * vy_body_mps;
	*vy_mps = yaw_sin * vx_body_mps + yaw_cos * vy_body_mps;
}

int kalman_filter_position_update(struct kalman_filter_position *kf,
	float oflow_rad_x, float oflow_rad_y,
	float gyro_rad_x, float gyro_rad_y,
	float height_m, float yaw_cos, float yaw_sin)
{
	float vx_mps;
	float vy_mps;

	if (isnan(height_m) || height_m < 0.05f || height_m > 3.5f)
	{
		return 0;
	}

	kalman_filter_position_meas(oflow_rad_x, oflow_rad_y, gyro_rad_x, gyro_rad_y,
						height_m, yaw_cos, yaw_sin, &vx_mps, &vy_mps);

	float y_x = vx_mps - kf->vx;
	float s_x = kf->px_mat[1][1] + kf->r_oflow;
	if (s_x > 1e-6f)
	{
		float inv_s_x = 1.0f / s_x;
		float kx_pos = kf->px_mat[0][1] * inv_s_x;
		float kx_vel = kf->px_mat[1][1] * inv_s_x;

		kf->px += kx_pos * y_x;
		kf->vx += kx_vel * y_x;

		float p10 = kf->px_mat[1][0], p11 = kf->px_mat[1][1];

		kf->px_mat[0][0] -= kx_pos * p10;
		kf->px_mat[0][1] -= kx_pos * p11;
		kf->px_mat[1][0] -= kx_vel * p10;
		kf->px_mat[1][1] -= kx_vel * p11;
	}

	float y_y = vy_mps - kf->vy;
	float s_y = kf->py_mat[1][1] + kf->r_oflow;
	if (s_y > 1e-6f)
	{
		float inv_s_y = 1.0f / s_y;
		float ky_pos = kf->py_mat[0][1] * inv_s_y;
		float ky_vel = kf->py_mat[1][1] * inv_s_y;

		kf->py += ky_pos * y_y;
		kf->vy += ky_vel * y_y;

		float p10 = kf->py_mat[1][0], p11 = kf->py_mat[1][1];

		kf->py_mat[0][0] -= ky_pos * p10;
		kf->py_mat[0][1] -= ky_pos * p11;
		kf->py_mat[1][0] -= ky_vel * p10;
		kf->py_mat[1][1] -= ky_vel * p11;
	}

	return 1;
}

void kalman_filter_position_reset(struct kalman_filter_position *kf)
{
	kalman_filter_position_init(kf, kf->q_vel, kf->r_oflow);
}
