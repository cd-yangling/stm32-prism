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

#ifndef	__APPS_WHEELTEC_F570_LIB_BTULL_BTTUNE_HEADER__
#define	__APPS_WHEELTEC_F570_LIB_BTULL_BTTUNE_HEADER__

#include <stdint.h>
#include <stddef.h>

#include "lib/btproto.h"

#define	TUNE_K_TLM_MASK						0x01u
#define	TUNE_K_TLM_EN						0x02u
#define	TUNE_K_IMU_MAHONY_KP				0x03u
#define	TUNE_K_IMU_MAHONY_KI				0x04u
#define	TUNE_K_EST_RANGE_DELAY_S			0x05u
#define	TUNE_K_EST_K1_Q						0x06u
#define	TUNE_K_EST_K1_R						0x07u
#define	TUNE_K_EST_K2_Q_VEL					0x08u
#define	TUNE_K_EST_K2_Q_BIAS				0x09u
#define	TUNE_K_EST_K2_R						0x0Au
#define	TUNE_K_EST_K3_Q_VEL					0x0Bu
#define	TUNE_K_EST_K3_R						0x0Cu
#define	TUNE_K_EST_OFLOW_RESET				0x0Du
#define	TUNE_K_IMU_PT2_BIQUAD_FILTER_EN		0x0Eu
#define	TUNE_K_EST_OFLOW_MIN_ALT			0x0Fu
#define	TUNE_K_CTL_ROLL_RATE_KP				0x10u
#define	TUNE_K_CTL_ROLL_RATE_KI				0x11u
#define	TUNE_K_CTL_ROLL_RATE_KD				0x12u
#define	TUNE_K_CTL_ROLL_RATE_INT_LMT		0x13u
#define	TUNE_K_CTL_ROLL_RATE_OUT_LMT		0x14u
#define	TUNE_K_CTL_PITCH_RATE_KP			0x18u
#define	TUNE_K_CTL_PITCH_RATE_KI			0x19u
#define	TUNE_K_CTL_PITCH_RATE_KD			0x1Au
#define	TUNE_K_CTL_PITCH_RATE_INT_LMT		0x1Bu
#define	TUNE_K_CTL_PITCH_RATE_OUT_LMT		0x1Cu
#define	TUNE_K_CTL_YAW_RATE_KP				0x20u
#define	TUNE_K_CTL_YAW_RATE_KI				0x21u
#define	TUNE_K_CTL_YAW_RATE_KD				0x22u
#define	TUNE_K_CTL_YAW_RATE_INT_LMT			0x23u
#define	TUNE_K_CTL_YAW_RATE_OUT_LMT			0x24u
#define	TUNE_K_CTL_ROLL_ANGLES_KP			0x28u
#define	TUNE_K_CTL_ROLL_ANGLES_KI			0x29u
#define	TUNE_K_CTL_ROLL_ANGLES_KD			0x2Au
#define	TUNE_K_CTL_ROLL_ANGLES_INT_LMT		0x2Bu
#define	TUNE_K_CTL_ROLL_ANGLES_OUT_LMT		0x2Cu
#define	TUNE_K_CTL_PITCH_ANGLES_KP			0x30u
#define	TUNE_K_CTL_PITCH_ANGLES_KI			0x31u
#define	TUNE_K_CTL_PITCH_ANGLES_KD			0x32u
#define	TUNE_K_CTL_PITCH_ANGLES_INT_LMT		0x33u
#define	TUNE_K_CTL_PITCH_ANGLES_OUT_LMT		0x34u
#define	TUNE_K_CTL_ALTITUDE_KP				0x38u
#define	TUNE_K_CTL_ALTITUDE_KI				0x39u
#define	TUNE_K_CTL_ALTITUDE_KD				0x3Au
#define	TUNE_K_CTL_ALTITUDE_INT_LMT			0x3Bu
#define	TUNE_K_CTL_ALTITUDE_OUT_LMT			0x3Cu
#define	TUNE_K_CTL_VZ_KP					0x40u
#define	TUNE_K_CTL_VZ_KI					0x41u
#define	TUNE_K_CTL_VZ_KD					0x42u
#define	TUNE_K_CTL_VZ_INT_LMT				0x43u
#define	TUNE_K_CTL_VZ_OUT_LMT				0x44u

#define	TUNE_K_MOTOR_TEST_EN				0xC0u
#define	TUNE_K_MOTOR_TEST_SEL				0xC1u
#define	TUNE_K_MOTOR_TEST_THR				0xC2u

/*
 * TUNE 帧 payload 布局(SET/SET_ACK/GET_ACK 共用 TLV 键值表, GET 空 payload):
 *
 *  key          len          value[len]      (x N 组)
 *  1B           1B           len B
 *  [0]          [1]          [2 .. 2+len-1]
 */

#define	BTTUNE_PAYLOAD_MAX		384u
#define	BTTUNE_OUT_MAX			(BTPROTO_OVERHEAD + BTTUNE_PAYLOAD_MAX)

struct tune_f32_key
{
	uint8_t		key;
	float		*addr;
	float		lo;
	float		hi;
};

struct tune_u8_key
{
	uint8_t		key;
	uint8_t		*addr;
	uint8_t		lo;
	uint8_t		hi;
};

struct tune_u16_key
{
	uint8_t		key;
	uint16_t	*addr;
	uint16_t	lo;
	uint16_t	hi;
};

struct tune_u32_key
{
	uint8_t		key;
	uint32_t	*addr;
	uint32_t	lo;
	uint32_t	hi;
};

struct tune_func_key
{
	uint8_t		key;
	int			(*apply)(uint8_t len, const unsigned char *val);
	int			(*query)(unsigned char *buf, unsigned int cap);
};

struct tune_tab
{
	const struct tune_f32_key	*f32_key;
	unsigned int				f32_num;
	const struct tune_u8_key	*u8_key;
	unsigned int				u8_num;
	const struct tune_u16_key	*u16_key;
	unsigned int				u16_num;
	const struct tune_u32_key	*u32_key;
	unsigned int				u32_num;
	const struct tune_func_key	*func_key;
	unsigned int				func_num;
};

enum bttune_kind
{
	BTTUNE_KIND_OTHER = 0,
	BTTUNE_KIND_SET,
	BTTUNE_KIND_GET,
};

enum bttune_kind bttune_kind(const struct btproto_rec *r);
int bttune_set_apply(const struct btproto_rec *r, const struct tune_tab *const *tabs, unsigned int n);
int bttune_set_ack_build(unsigned char *out, const struct tune_tab *const *tabs, unsigned int n);
int bttune_get_ack_build(unsigned char *out, const struct tune_tab *const *tabs, unsigned int n);
int bttune_f32_decode(uint8_t len, const unsigned char *val, float lo, float hi, float *out);
int bttune_f32_encode(unsigned char *buf, unsigned int cap, float v);

#define	TUNE_F32_KEY_DATA(_lo, _hi, _key, _addr)	{ .key = (_key), .addr = &(_addr), .lo = (_lo), .hi = (_hi) }
#define	TUNE_F32_KEY_FAKE(_lo, _hi, _key)			{ .key = (_key), .addr = NULL, .lo = (_lo), .hi = (_hi) }
#define	TUNE_U8_KEY_DATA(_lo, _hi, _key, _addr)	{ .key = (_key), .addr = &(_addr), .lo = (_lo), .hi = (_hi) }
#define	TUNE_U16_KEY_DATA(_lo, _hi, _key, _addr)	{ .key = (_key), .addr = &(_addr), .lo = (_lo), .hi = (_hi) }
#define	TUNE_U32_KEY_DATA(_lo, _hi, _key, _addr)	{ .key = (_key), .addr = &(_addr), .lo = (_lo), .hi = (_hi) }
#define	TUNE_FUNC_KEY_DATA(_key, _apply, _query)	{ .key = (_key), .apply = (_apply), .query = (_query) }

#endif	/*	__APPS_WHEELTEC_F570_LIB_BTULL_BTTUNE_HEADER__	*/
