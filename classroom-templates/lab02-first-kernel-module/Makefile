KDIR = $(HOME)/opi-workspace/kernel/KERNEL
ARCH = arm64
CROSS_COMPILE = aarch64-linux-gnu-

MODULE_NAME = lab02_hello

obj-m += $(MODULE_NAME).o
$(MODULE_NAME)-objs := src/hello.o

.PHONY: all clean

all:
	make -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	make -C $(KDIR) M=$(PWD) clean
