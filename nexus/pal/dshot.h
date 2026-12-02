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

#ifndef	__NEXUS_PAL_DSHOT_HEADER__
#define	__NEXUS_PAL_DSHOT_HEADER__

#include <stdint.h>

#define	DSHOT_VALUE_STOP						0u
#define	DSHOT_THROTTLE_MIN						48u
#define	DSHOT_THROTTLE_MAX						2047u
#define	DSHOT_FRAME_BITS						16u
#define	DSHOT_CMD_MAX							47u

#define	DSHOT_CMD_BEACON1						1u
#define	DSHOT_CMD_BEACON2						2u
#define	DSHOT_CMD_BEACON3						3u
#define	DSHOT_CMD_BEACON4						4u
#define	DSHOT_CMD_BEACON5						5u
#define	DSHOT_CMD_ESC_INFO						6u
#define	DSHOT_CMD_SPIN_DIRECTION_1				7u
#define	DSHOT_CMD_SPIN_DIRECTION_2				8u
#define	DSHOT_CMD_3D_MODE_OFF					9u
#define	DSHOT_CMD_3D_MODE_ON					10u
#define	DSHOT_CMD_SETTINGS_REQUEST				11u
#define	DSHOT_CMD_SAVE_SETTINGS					12u
#define	DSHOT_CMD_EXTENDED_TELEMETRY_ENABLE		13u
#define	DSHOT_CMD_EXTENDED_TELEMETRY_DISABLE	14u
#define	DSHOT_CMD_SPIN_DIRECTION_NORMAL			20u
#define	DSHOT_CMD_SPIN_DIRECTION_REVERSED		21u
#define	DSHOT_CMD_LED0_ON						22u
#define	DSHOT_CMD_LED1_ON						23u
#define	DSHOT_CMD_LED2_ON						24u
#define	DSHOT_CMD_LED3_ON						25u
#define	DSHOT_CMD_LED0_OFF						26u
#define	DSHOT_CMD_LED1_OFF						27u
#define	DSHOT_CMD_LED2_OFF						28u
#define	DSHOT_CMD_LED3_OFF						29u
#define	DSHOT_CMD_AUDIO_STREAM_MODE_ON_OFF		30u
#define	DSHOT_CMD_SILENT_MODE_ON_OFF			31u

enum dshot_rate
{
	DSHOT_RATE_150,
	DSHOT_RATE_300,
	DSHOT_RATE_600,
};

struct dshot_dev;

struct dshot_cfg
{
	enum dshot_rate		rate;
	uint32_t			n_motors;
};

struct dshot_ops
{
	int			(*init)(const struct dshot_dev *d, const struct dshot_cfg *c);
	int			(*write)(const struct dshot_dev *d, const uint16_t *v, uint32_t n);
	int			(*stop)(const struct dshot_dev *d);
};

struct dshot_dev
{
	const struct dshot_ops	*ops;
	const void				*ctx;
	const char				*name;
};

int			dshot_init(const struct dshot_dev *d, const struct dshot_cfg *c);
int			dshot_write(const struct dshot_dev *d, const uint16_t *v, uint32_t n);
int			dshot_stop(const struct dshot_dev *d);
uint16_t	dshot_frame(uint16_t value, uint32_t telem);
uint32_t	dshot_fill(uint16_t *buf, uint32_t stride, uint16_t frame,
				uint32_t pulse0, uint32_t pulse1, uint32_t tail);

#endif	//	__NEXUS_PAL_DSHOT_HEADER__
