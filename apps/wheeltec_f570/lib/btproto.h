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

#ifndef	__APPS_WHEELTEC_F570_LIB_BTPROTO_HEADER__
#define	__APPS_WHEELTEC_F570_LIB_BTPROTO_HEADER__

#define	BTPROTO_MAGIC		0xA5u
#define	BTPROTO_BLOCK		1024u
#define	BTPROTO_LEN_MAX		(2u + BTPROTO_BLOCK)
#define	BTPROTO_OUT_MAX		(8u + BTPROTO_LEN_MAX)
#define	BTPROTO_SEQ_MAX		96u

enum btproto_type
{
	BTPROTO_HELLO		= 0x01,
	BTPROTO_HELLO_ACK	= 0x02,
	BTPROTO_DATA		= 0x03,
	BTPROTO_ACK			= 0x04,
	BTPROTO_DONE		= 0x05,
	BTPROTO_ERR			= 0x06,
	BTPROTO_TLM			= 0x10,
	BTPROTO_LOG			= 0x20,
	BTPROTO_LINE		= 0x7f,
};

struct btproto_rec
{
	unsigned char		type;
	unsigned short		len;
	unsigned char		buf[BTPROTO_LEN_MAX];
};

struct btproto
{
	unsigned char		state;
	unsigned char		type;
	unsigned short		len;
	unsigned short		pos;
	unsigned int		crc;
	unsigned int		rx_crc;
	unsigned int		fail;
	unsigned char		rdy;
	unsigned char		asm_buf[BTPROTO_LEN_MAX];
	struct btproto_rec	ready;
};

void btproto_init(struct btproto *p);
int btproto_feed(struct btproto *p, const unsigned char *data, unsigned short len);
const struct btproto_rec	*btproto_peek(const struct btproto *p);
void btproto_advance(struct btproto *p);
unsigned int btproto_fail_get(const struct btproto *p);
int btproto_build(unsigned char *out, unsigned char type, const unsigned char *payload, unsigned short len);

int	btproto_hello_build(unsigned char *out, unsigned int image_size);
int btproto_hello_ack_build(unsigned char *out, unsigned int capacity, unsigned int build_id);
int btproto_data_build(unsigned char *out, unsigned short seq, const unsigned char *data, unsigned short dlen);
int btproto_ack_build(unsigned char *out, unsigned short seq, unsigned int crc);
int	btproto_done_build(unsigned char *out, unsigned int crc);

#endif	/* __APPS_WHEELTEC_F570_LIB_BTPROTO_HEADER__ */

