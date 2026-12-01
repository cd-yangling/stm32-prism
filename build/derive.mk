ifneq ($(filter -DCONFIG_USART%_IRQ -DCONFIG_UART%_IRQ,$(BOARD_DEFS) $(PROJ_DEFS)),)
PROJ_DEFS += -DCONFIG_UART_IRQ
endif
ifneq ($(filter -DCONFIG_USART%_DMA -DCONFIG_USART%_DMA_RX -DCONFIG_USART%_DMA_TX -DCONFIG_UART%_DMA -DCONFIG_UART%_DMA_RX -DCONFIG_UART%_DMA_TX,$(BOARD_DEFS) $(PROJ_DEFS)),)
PROJ_DEFS += -DCONFIG_UART_DMA
endif
ifneq ($(filter -DCONFIG_USBH_OTG_FS -DCONFIG_USBH_OTG_HS,$(BOARD_DEFS) $(PROJ_DEFS)),)
USE_LL  += usb
USE_HAL += hcd
PROJ_DEFS += -DHAL_HCD_MODULE_ENABLED
MW_SRC += $(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_core.c \
          $(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_ctlreq.c \
          $(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_ioreq.c \
          $(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_pipes.c \
          $(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Class/HID/Src/usbh_hid.c
MW_INC += -I$(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Core/Inc \
          -I$(CUBE)/Middlewares/ST/STM32_USB_Host_Library/Class/HID/Inc
endif
