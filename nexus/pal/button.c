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

#include <stddef.h>
#include "pal/button.h"
#include "pal/pin.h"
#include "subsys/input.h"
#include "lib/gadget/key_debounce.h"
#include "tick.h"

struct button_dat
{
	struct pin_callback		cb;
	volatile uint8_t		pending;
	uint8_t					watching;
	struct key_debounce_det	db;
};

_Static_assert(sizeof(struct button_dat) == BUTTON_DAT_SIZE, "BUTTON_DAT_SIZE out of sync with struct button_dat");

#define	dat_of_cb(cb_p) \
	((struct button_dat *)(void *)((uint8_t *)(cb_p) - offsetof(struct button_dat, cb)))

static void button_edge(const struct pin_port *pt, struct pin_callback *cb)
{
	struct button_dat *d = dat_of_cb(cb);

	(void)pt;
	d->pending = 1;
}

void button_init(const struct button_dev *b)
{
	struct button_dat *d = b->dat;

	pin_configure(b->pin);
	d->pending = 0;
	d->watching = 0;
	key_debounce_init(&d->db, b->db_cfg);
	d->db.last_raw = (uint8_t)pin_get(b->pin);
	d->db.stable = d->db.last_raw;
	pin_callback_init(&d->cb, button_edge, b->pin->pin);
	pin_add_callback(b->pin->port, &d->cb);
	pin_irq_configure(b->pin, PIN_INT_BOTH);
}

void button_poll(const struct button_dev *b)
{
	struct button_dat *d = b->dat;
	int raw;
	int prev;
	int cur;

	if (!d->watching && !d->pending)
	{
		return;
	}

	if (!d->watching)
	{
		d->watching = 1;
		d->pending = 0;
	}

	raw = pin_get(b->pin);
	prev = d->db.stable;
	cur = key_debounce_update(&d->db, raw, tick_get());

	if (cur != prev)
	{
		d->watching = 0;
		input_report(b, INPUT_EV_KEY, b->code, cur, 1);
	}
	else if (cur == raw)
	{
		d->watching = 0;
	}
}

int button_pressed(const struct button_dev *b)
{
	return b->dat->db.stable;
}
