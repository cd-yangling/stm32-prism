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

/**
 *	单精度浮点 Mahony 姿态解算滤波器 (1阶欧拉 / 2阶泰勒 / 指数映射)
 *
 *	坐标系规范: 国际标准航空右手系 (NED / Body)
 *     - +X: 机头前方 (绕 X 轴旋转为 Roll  横滚角)
 *     - +Y: 机身右侧 (绕 Y 轴旋转为 Pitch 俯仰角)
 *     - +Z: 机身底部/垂直向下 (绕 Z 轴旋转为 Yaw 偏航角)
 */

#ifndef	__NEXUS_LIB_GADGET_ALGO_MAHONY_FLOAT_HEADER__
#define	__NEXUS_LIB_GADGET_ALGO_MAHONY_FLOAT_HEADER__

#ifdef __cplusplus
extern "C" {
#endif

//	详细信息参考 mahony_float_math_config.c 说明
float mahony_sqrtf(float x);
float mahony_sinf(float x);
float mahony_cosf(float x);
float mahony_atan2f(float y, float x);
float mahony_rsqrtf(float x);

#ifndef	MAHONY_PI
#define	MAHONY_PI		3.14159265358979323846f
#endif

#if (defined(CONFIG_MAHONY_INTEGRAL_EULER_1ST)   \
	+ defined(CONFIG_MAHONY_INTEGRAL_TAYLOR_2ND) \
	+ defined(CONFIG_MAHONY_INTEGRAL_EXP_MAP)) > 1
#error "only one MAHONY_INTEGRAL_* may be defined"
#endif

#ifndef		MAHONY_FILTER_CONFIG_KP
#define		MAHONY_FILTER_CONFIG_KP		2.0f
#endif

#ifndef		MAHONY_FILTER_CONFIG_KI
#define		MAHONY_FILTER_CONFIG_KI		0.05f
#endif

/**
 *	单精度浮点 Mahony 滤波器结构体
 */
struct mahony_filter
{
	float q[4];                 /* 单位四元数 [q0, q1, q2, q3] (机体系相对世界系) */
	float integral_fb[3];       /* PI 积分误差累加项 [Ix, Iy, Iz] (rad/s) */
};

#define MAHONY_AXIS_PITCH		(1u << 0)
#define MAHONY_AXIS_ROLL		(1u << 1)
#define MAHONY_AXIS_YAW			(1u << 2)

/*	欧拉角 (单位: 度) */
struct mahony_angles
{
	float roll_deg;             /* 横滚角 (-180度 ~ +180度) */
	float pitch_deg;            /* 俯仰角 (-90度 ~ +90度) */
	float yaw_deg;              /* 偏航角 (-180度 ~ +180度) */
};


static inline float vec3_inv_norm(float norm_sq)
{
#if defined(CONFIG_MAHONY_FAST_RSQRT)
	return mahony_rsqrtf(norm_sq);
#else
	return 1.0f / mahony_sqrtf(norm_sq);
#endif
}

static inline int normalize_vec3(float *x, float *y, float *z)
{
	float norm_sq = (*x) * (*x) + (*y) * (*y) + (*z) * (*z);
	if (norm_sq < 1e-12f)
	{
		return 0;
	}

	float inv_norm = vec3_inv_norm(norm_sq);
	*x *= inv_norm;
	*y *= inv_norm;
	*z *= inv_norm;
	return 1;
}

/**
 *	四元数角速度积分 (1阶欧拉 / 2阶泰勒 / 指数映射)
 *
 * 将所有方法统一抽象为增量四元数 dq:
 *   q_{k+1} = normalize( q_k (x) dq )
 * 其中 dtheta = [wx*dt, wy*dt, wz*dt], theta = ||dtheta||:
 *   - 1阶欧拉:  dq = [ 1,                0.5 * dtheta ]
 *   - 2阶泰勒:  dq = [ 1 - theta^2 / 8,  0.5 * dtheta ]
 *   - 指数映射: dq = [ cos(theta / 2),   (sin(theta / 2) / theta) * dtheta ]
 */
static inline void integrate_quaternion(float q[4],
	float wx, float wy, float wz, float dt)
{
	float dtx = wx * dt;
	float dty = wy * dt;
	float dtz = wz * dt;

	float dq0, dq1, dq2, dq3;

#if defined(CONFIG_MAHONY_INTEGRAL_EULER_1ST)
	//	1阶欧拉
	dq0 = 1.0f;
	dq1 = 0.5f * dtx;
	dq2 = 0.5f * dty;
	dq3 = 0.5f * dtz;
#elif defined(CONFIG_MAHONY_INTEGRAL_EXP_MAP)
	//	指数映射
	float theta_sq = dtx * dtx + dty * dty + dtz * dtz;
	if (theta_sq < 1e-8f)
	{
		dq0 = 1.0f - 0.125f * theta_sq;
		float scale = 0.5f - (1.0f / 48.0f) * theta_sq;
		dq1 = scale * dtx;
		dq2 = scale * dty;
		dq3 = scale * dtz;
	}
	else
	{
		float theta = mahony_sqrtf(theta_sq);
		float half_theta = 0.5f * theta;
		dq0 = mahony_cosf(half_theta);
		float scale = mahony_sinf(half_theta) / theta;
		dq1 = scale * dtx;
		dq2 = scale * dty;
		dq3 = scale * dtz;
	}
#else	//	CONFIG_MAHONY_INTEGRAL_TAYLOR_2ND
	//	2阶泰勒
	float theta_sq = dtx * dtx + dty * dty + dtz * dtz;
	dq0 = 1.0f - 0.125f * theta_sq;
	dq1 = 0.5f * dtx;
	dq2 = 0.5f * dty;
	dq3 = 0.5f * dtz;
#endif

	/* 四元数右乘更新: q_new = q (x) dq */
	float q0 = q[0], q1 = q[1], q2 = q[2], q3 = q[3];
	float nq0 = q0 * dq0 - q1 * dq1 - q2 * dq2 - q3 * dq3;
	float nq1 = q0 * dq1 + q1 * dq0 + q2 * dq3 - q3 * dq2;
	float nq2 = q0 * dq2 - q1 * dq3 + q2 * dq0 + q3 * dq1;
	float nq3 = q0 * dq3 + q1 * dq2 - q2 * dq1 + q3 * dq0;

	/* 归一化*/
	float q_norm_sq = nq0 * nq0 + nq1 * nq1 + nq2 * nq2 + nq3 * nq3;
	if (q_norm_sq > 1e-12f)
	{
		float inv_norm = vec3_inv_norm(q_norm_sq);
		q[0] = nq0 * inv_norm;
		q[1] = nq1 * inv_norm;
		q[2] = nq2 * inv_norm;
		q[3] = nq3 * inv_norm;
	}
}

static __attribute__((unused)) void mahony_filter_init(struct mahony_filter *mf)
{
	mf->q[0] = 1.0f;
	mf->q[1] = 0.0f;
	mf->q[2] = 0.0f;
	mf->q[3] = 0.0f;

	mf->integral_fb[0] = 0.0f;
	mf->integral_fb[1] = 0.0f;
	mf->integral_fb[2] = 0.0f;
}

static __attribute__((unused)) void mahony_filter_init_from_angles(
	struct mahony_filter *mf, const struct mahony_angles *angles)
{
	float half_r = 0.5f * angles->roll_deg  * (MAHONY_PI / 180.0f);
	float half_p = 0.5f * angles->pitch_deg * (MAHONY_PI / 180.0f);
	float half_y = 0.5f * angles->yaw_deg   * (MAHONY_PI / 180.0f);

	float sr = mahony_sinf(half_r), cr = mahony_cosf(half_r);
	float sp = mahony_sinf(half_p), cp = mahony_cosf(half_p);
	float sy = mahony_sinf(half_y), cy = mahony_cosf(half_y);

	mf->q[0] = cr * cp * cy + sr * sp * sy;
	mf->q[1] = sr * cp * cy - cr * sp * sy;
	mf->q[2] = cr * sp * cy + sr * cp * sy;
	mf->q[3] = cr * cp * sy - sr * sp * cy;
}

/**
 *	9轴 Mahony 姿态更新 (加速度计 + 陀螺仪 + 磁力计)
 *	ax, ay, az  三轴加速度测量值 (任意单位)
 *	gx, gy, gz  三轴角速度测量值 (单位: rad/s)
 *	mx, my, mz  三轴磁力计测量值 (若全为 0 则自动退化为 6 轴模式)
 *	dt          采样周期 (单位: s)
 */
static inline __attribute__((always_inline))
void mahony_filter_update_9dof(struct mahony_filter *mf,
								float ax, float ay, float az,
								float gx, float gy, float gz,
								float mx, float my, float mz,
								float dt)
{
	if (dt <= 0.0f)
	{
		return;
	}

	/* 仅在加速度计测量有效时计算反馈误差 (避免归一化除零) */
	if (normalize_vec3(&ax, &ay, &az))
	{
		float q0 = mf->q[0];
		float q1 = mf->q[1];
		float q2 = mf->q[2];
		float q3 = mf->q[3];

		/* 1. 由当前四元数提取机体坐标系下的估计重力方向 v (旋转矩阵 R 第三行) */
		float vx = 2.0f * (q1 * q3 - q0 * q2);
		float vy = 2.0f * (q0 * q1 + q2 * q3);
		float vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;

		/* 2. 重力误差叉积*/
		float ex = ay * vz - az * vy;
		float ey = az * vx - ax * vz;
		float ez = ax * vy - ay * vx;

		/* 3. 若磁力计测量有效, 叠加磁倾角修正后的磁场叉积误差 */
		if (normalize_vec3(&mx, &my, &mz))
		{
			float R00 = q0 * q0 + q1 * q1 - q2 * q2 - q3 * q3;
			float R01 = 2.0f * (q1 * q2 - q0 * q3);
			float R02 = 2.0f * (q1 * q3 + q0 * q2);

			float R10 = 2.0f * (q1 * q2 + q0 * q3);
			float R11 = q0 * q0 - q1 * q1 + q2 * q2 - q3 * q3;
			float R12 = 2.0f * (q2 * q3 - q0 * q1);

			/* (a) 将机体实测磁场旋转到世界坐标系: h = R * m */
			float hx = R00 * mx + R01 * my + R02 * mz;
			float hy = R10 * mx + R11 * my + R12 * mz;
			float hz = vx  * mx + vy  * my + vz  * mz;

			/* (b) 消除 Yaw 分量, 只保留水平投影 bx 与垂直分量 bz (磁倾角对齐) */
			float bx = mahony_sqrtf(hx * hx + hy * hy);
			float bz = hz;

			/* (c) 将参考磁场 b = [bx, 0, bz]^T 旋转回机体系: w = R^T * b */
			float wx = R00 * bx + vx * bz;
			float wy = R01 * bx + vy * bz;
			float wz = R02 * bx + vz * bz;

			/* (d) 叠加磁力计误差 */
			ex += my * wz - mz * wy;
			ey += mz * wx - mx * wz;
			ez += mx * wy - my * wx;
		}

		/* 4. PI 反馈补偿陀螺仪零偏与角速度 */
		if (MAHONY_FILTER_CONFIG_KI > 0.0f)
		{
			mf->integral_fb[0] += MAHONY_FILTER_CONFIG_KI * ex * dt;
			mf->integral_fb[1] += MAHONY_FILTER_CONFIG_KI * ey * dt;
			mf->integral_fb[2] += MAHONY_FILTER_CONFIG_KI * ez * dt;

			gx += mf->integral_fb[0];
			gy += mf->integral_fb[1];
			gz += mf->integral_fb[2];
		}
		else
		{
			mf->integral_fb[0] = 0.0f;
			mf->integral_fb[1] = 0.0f;
			mf->integral_fb[2] = 0.0f;
		}

		gx += MAHONY_FILTER_CONFIG_KP * ex;
		gy += MAHONY_FILTER_CONFIG_KP * ey;
		gz += MAHONY_FILTER_CONFIG_KP * ez;
	}

	/*	四元数姿态积分 */
	integrate_quaternion(mf->q, gx, gy, gz, dt);
}

/**
 *	6轴 Mahony 姿态更新 (加速度计 + 陀螺仪)
 *	ax, ay, az  三轴加速度测量值 (任意单位)
 *	gx, gy, gz  三轴角速度测量值 (单位: rad/s)
 *	dt          采样周期 (单位: s)
 */
static inline __attribute__((always_inline)) void mahony_filter_update(struct mahony_filter *mf,
							float ax, float ay, float az,
							float gx, float gy, float gz,
							float dt)
{
	mahony_filter_update_9dof(mf, ax, ay, az, gx, gy, gz, 0.0f, 0.0f, 0.0f, dt);
}

/**
 *	将当前四元数转换为欧拉角
 *
 *	axis = [MAHONY_AXIS_PITCH | MAHONY_AXIS_YAW | MAHONY_AXIS_ROLL]
 */
static inline void mahony_filter_get_euler(
	const struct mahony_filter *mf, unsigned int axis, struct mahony_angles * angles)
{
	float q0 = mf->q[0];
	float q1 = mf->q[1];
	float q2 = mf->q[2];
	float q3 = mf->q[3];
	float r_num = 2.0f * (q0 * q1 + q2 * q3);
	float r_den = 1.0f - 2.0f * (q1 * q1 + q2 * q2);

	if (axis & MAHONY_AXIS_ROLL)
	{
		angles->roll_deg  = mahony_atan2f(r_num, r_den) * (180.0f / MAHONY_PI);
	}

	if (axis & MAHONY_AXIS_PITCH)
	{
		float p_sin = 2.0f * (q0 * q2 - q1 * q3);
		float p_cos = mahony_sqrtf(r_num * r_num + r_den * r_den);

		angles->pitch_deg = mahony_atan2f(p_sin, p_cos) * (180.0f / MAHONY_PI);
	}

	if (axis & MAHONY_AXIS_YAW)
	{
		float y_num = 2.0f * (q0 * q3 + q1 * q2);
		float y_den = 1.0f - 2.0f * (q2 * q2 + q3 * q3);

		angles->yaw_deg = mahony_atan2f(y_num, y_den) * (180.0f / MAHONY_PI);
	}
}

#ifdef __cplusplus
}
#endif

#endif	/* __NEXUS_LIB_GADGET_ALGO_MAHONY_FLOAT_HEADER__ */
