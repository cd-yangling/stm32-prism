BOARD      = wheeltec_f570
BOARD_CONF = -DCONFIG_STM32_ENABLE_DEBUG_SLEEP_STOP
BOARD_CONF+= -DCONFIG_LED
BOARD_CONF+= -DCONFIG_BUZZER
BOARD_CONF+= -DCONFIG_USART1 -DCONFIG_USART1_IRQ -DCONFIG_USART1_DMA
BOARD_CONF+= -DCONFIG_USART3 -DCONFIG_USART3_DMA_RX
BOARD_CONF+= -DCONFIG_UART5 -DCONFIG_UART5_DMA_RX
BOARD_CONF+= -DCONFIG_UART4 -DCONFIG_UART4_DMA
BOARD_CONF+= -DCONFIG_DSHOT_TIM8
#BOARD_CONF+= -DCONFIG_MOTOR_TEST
BOARD_CONF+= -DCONFIG_ADC1 -DCONFIG_VOLTAGE_DIVIDER
BOARD_CONF+= -DCONFIG_I2C1 -DCONFIG_ICM20948
#BOARD_CONF+= -DCONFIG_ICM20948_MAGN
#BOARD_CONF+= -DCONFIG_ICM20948_INT
BOARD_CONF+= -DCONFIG_IMU_PT2
BOARD_CONF+= -DCONFIG_IMU_BIQUAD
BOARD_CONF+= -DCONFIG_USBH_OTG_FS
#BOARD_CONF+= -DCONFIG_USBH_DEBUG
BOARD_CONF+= -DCONFIG_MAHONY_MATH_ARM
BOARD_CONF+= -DCONFIG_MAHONY_INTEGRAL_TAYLOR_2ND
EXTRA_CFLAGS = -I../../third_party/ST/STM32Cube/STM32CubeF4/Drivers/CMSIS/DSP/Include
PROJ_DEFS  = -DAPP_OFFSET=$(APP_OFFSET)
EXTRA_LDFLAGS = -Wl,--defsym=CCM_LEN=$(CCM_LEN)
OTA_BUF_SIZE = 65536
PROJ_DEFS   += -DOTA_BUF_SIZE=$(OTA_BUF_SIZE)
PROJ_SRC   = main.c board.c
PROJ_SRC  += lib/deframer.c
PROJ_SRC  += lib/gamepad_decode.c
PROJ_SRC  += dev/esc.c
PROJ_SRC  += dev/sensor/lc307.c
PROJ_SRC  += dev/sensor/stp23l.c
PROJ_SRC  += dev/rc/gamepad_usb.c
PROJ_SRC  += ramflash.c
PROJ_SRC  += app_die.c
PROJ_SRC  += tasks/ota.c
PROJ_SRC  += tasks/buzzer.c
PROJ_SRC  += tasks/battery.c
PROJ_SRC  += tasks/rc.c
PROJ_SRC  += tasks/tuning.c
PROJ_SRC  += tasks/telemetry.c
PROJ_SRC  += tasks/oflow.c
PROJ_SRC  += tasks/laser.c
PROJ_SRC  += tasks/imu.c
PROJ_SRC  += tasks/est.c
PROJ_SRC  += tasks/safety.c
PROJ_SRC  += control/control.c
PROJ_SRC  += control/attitude_control.c
PROJ_SRC  += control/altitude_control.c
PROJ_SRC  += control/hover_thrust.c
PROJ_SRC  += control/motor_alloc.c
PROJ_SRC  += tasks/motor_test.c
PROJ_SRC  += lib/kf/kalman_filter_1d.c
PROJ_SRC  += lib/kf/kalman_filter_altitude.c
PROJ_SRC  += lib/kf/kalman_filter_position.c
PROJ_SRC  += lib/app_math.c
PROJ_SRC  += lib/btproto.c
PROJ_SRC  += lib/pt2.c
PROJ_SRC  += lib/biquad.c
PROJ_SRC  += lib/pid.c
PROJ_SRC  += lib/btull/btota.c
PROJ_SRC  += lib/btull/bttune.c
PROJ_SRC  += lib/btull/bttlm.c

objs/apps/wheeltec_f570/ramflash.o: EXTRA_CFLAGS += -g0

BUILD_ID := 0x$(shell git rev-parse --short=8 HEAD)
PROJ_DEFS += -DBUILD_ID=$(BUILD_ID)

################# host tool: btupload #################

BTUPLOAD_SRC     = upgrade/btupload.c
BTUPLOAD_SRC    += lib/btproto.c
BTUPLOAD_SRC    += lib/btull/btota.c
BTUPLOAD_SRC    += ../../nexus/lib/gadget/crc32.c
BTUPLOAD_DEP     = lib/btproto.h lib/btull/btota.h ../../nexus/lib/gadget/crc32.h
BTUPLOAD_INC     = -I. -Ilib -I../../nexus
BTUPLOAD_CFLAGS  = -O2 -Wall -Wextra -std=gnu11
BTUPLOAD_LIB     = -lbluetooth
BTUPLOAD_BIN     = objs/btupload

$(BTUPLOAD_BIN): $(BTUPLOAD_SRC) $(BTUPLOAD_DEP)
	@mkdir -p $(dir $@)
	$(Q)gcc $(BTUPLOAD_CFLAGS) $(BTUPLOAD_INC) $(BTUPLOAD_SRC) -o $@ $(BTUPLOAD_LIB)

#######################################################

OTA_BIN = $(shell printf '%d' $(OTA_BUF_SIZE))

ota_size_check: firmware.bin
	@sz=$$(stat -c%s firmware.bin); \
	sz=$$(( (sz+3) & ~3 )); \
	if [ $$sz -gt $(OTA_BIN) ]; then \
		echo "WARNING: firmware.bin $$sz bytes exceeds OTA capacity $(OTA_BIN) - OTA upgrade will be refused by peer"; \
	else \
		awk -v s=$$sz -v t=$(OTA_BIN) 'BEGIN { printf "\tOTA   %8d / %8d B (%5.1f%%)\n", s, t, s*100/t }'; \
	fi

.PHONY: ota_size_check

all: ota_size_check

UPGRADE_MAC ?=
UPGRADE_FORCE_ARG = $(if $(UPGRADE_FORCE),force)

upgrade: firmware.bin $(BTUPLOAD_BIN)
ifndef UPGRADE_MAC
	$(error UPGRADE_MAC not set, e.g. make upgrade UPGRADE_MAC=XX:XX:XX:XX:XX:XX)
endif
	./$(BTUPLOAD_BIN) $(UPGRADE_MAC) firmware.bin $(BUILD_ID) $(UPGRADE_FORCE_ARG)

.PHONY: upgrade

include ../../build/entry.mk

BUILDID_FILE = $(BUILD_DIR)/buildid

$(BUILDID_FILE): FORCE
	$(Q)mkdir -p $(dir $@)
	$(Q)printf '%s\n' '$(BUILD_ID)' > $@.tmp
	$(Q)if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

$(filter $(BUILD_DIR)/%,$(OBJS)): $(BUILDID_FILE)
