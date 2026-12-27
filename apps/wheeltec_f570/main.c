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

#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include "board.h"
#include "subsys/tty.h"
#include "subsys/console.h"
#include "pal/led.h"
#include "pal/pin.h"
#include "pal/sensor.h"
#include "pal/uart.h"
#include "dev/esc.h"
#include "dev/sensor/lc307.h"
#include "dev/sensor/stp23l.h"
#include "pal/usbh.h"
#include "dev/rc/gamepad_usb.h"
#include "control/control.h"
#include "tasks/ota.h"
#include "tasks/buzzer.h"
#include "tasks/battery.h"
#include "tasks/rc.h"
#include "tasks/tuning.h"
#include "tasks/telemetry.h"
#include "tasks/oflow.h"
#include "tasks/laser.h"
#include "tasks/imu.h"
#include "tasks/est.h"
#include "tasks/safety.h"
#include "tasks/motor_test.h"
#include "tick.h"
#include "die.h"

static int brd_devices_init(void)
{
	int ret;

	if (0
		|| !board.led1
		|| !board.led2
		|| !board.buzzer
		|| !board.vbat_sen
		|| !board.imu
		|| !board.console
		|| !board.bt
		|| !board.esc
		|| !board.usbh
		|| !board.oflow
		|| !board.laser
		)
	{
		if (board.bt && (0 == tty_init(board.bt)))
		{
			tty_lflag_clr(board.bt, TTY_LFLAG_ECHO);
			ota_init();

			for (;;)
			{
				ota_poll(board.bt);
			}
		}

		return -ENOENT;
	}

	led_init(board.led1);
	led_init(board.led2);

	pin_configure(board.buzzer);

	ret = tty_init(board.console);
	if (0 != ret)
		return ret;

	ret = console_attach(board.console);
	if (0 != ret)
		return ret;

	ret = tty_init(board.bt);
	if (0 != ret)
		return ret;

	tty_lflag_clr(board.bt, TTY_LFLAG_ECHO);

	ret = sensor_init(board.vbat_sen);
	if (0 != ret)
		return ret;

	ret = sensor_init(board.imu);
	if (0 != ret)
		return ret;

	ret = esc_init(board.esc);
	if (0 != ret)
		return ret;

	(void)lc307_init(board.oflow);
	(void)stp23l_init(board.laser);

	gamepad_usb_init(board.usbh);
	usbh_bus_start(board.usbh);

	return 0;
}

static uint32_t	booted;
static uint32_t	last_kt_cyc;

static void kt_poll(void)
{
	uint32_t	cyc0 = tick_get_cyc();
	uint32_t	gap = cyc0 - last_kt_cyc;

	last_kt_cyc = cyc0;

	imu_poll(board.imu);

	oflow_poll(board.oflow);
	laser_poll(board.laser);
	est_poll();
	safety_poll();
#if defined(CONFIG_MOTOR_TEST)
	motor_test_poll(board.esc);
#endif

	if (ota_enabled())
	{
		ota_poll(board.bt);
	}
	else
	{
		tuning_poll(board.bt);
	}

	battery_poll(board.vbat_sen);
	buzzer_poll(board.buzzer);

	(void)telemetry_feed_int(TLM_CH_CUR_LOAD,
			(int32_t)(gap / tick_cyc_per_us()));

	if (!ota_enabled())
	{
		telemetry_push(board.bt);
	}
}

void USBH_Delay(uint32_t ms)
{
	uint32_t	deadline = tick_get() + ms;

	while (!tick_expired(deadline))
	{
		if (booted)
		{
			kt_poll();
		}
	}
}

int main(void)
{
	if (brd_devices_init())
		die();

	ota_init();
	tuning_init();
	telemetry_init();

	rc_init();
	buzzer_init();
	battery_init();
	oflow_init();
	laser_init();
	imu_init(board.imu);
	est_init();
	safety_init();
	control_init();
#if defined(CONFIG_MOTOR_TEST)
	motor_test_init();
#endif
	(void)buzzer_play(BUZZ_BOOT);

	printf("wheeltec f570 up build=%08x\r\n", (unsigned int)BUILD_ID);

	booted = 1;
	last_kt_cyc = tick_get_cyc();

	for (;;)
	{
		rc_poll(board.usbh);
		kt_poll();
	}
}
