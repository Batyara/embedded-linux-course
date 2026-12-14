# Лабораторна робота №2

Виконав: студент гр. ДК-31 Гуня К. Ю. (GitHub: Batyara)

## Мета роботи

Написати зовнішній модуль ядра з параметрами, зібрати його на хості через систему збирання ядра, завантажити на платі й перевірити обробку правильних і неправильних значень параметрів.

## Порядок роботи

1. Перевірити, що версія дерева ядра на хості збігається з ядром плати.
2. Змінити MODULE_AUTHOR на своє ім'я.
3. Пояснити параметр name і права доступу 0444.
4. Перевірити name=YourName і порожнє ім'я, яке має відхилятися з -EINVAL.
5. Додати беззнаковий параметр count з допустимими значеннями від 1 до 10.
6. Виводити привітання count разів, неправильні значення відхиляти з -EINVAL.
7. Перевірити правильні й неправильні значення, вивантажуючи модуль після кожного успішного завантаження.

## Хід роботи

### Збирання модуля

Робота продовжує ЛР1: дерево ядра 6.18.64-current-sunxi64 лежить у ~/opi-workspace/kernel, на нього вказує символічне посилання KERNEL. У Makefile шаблону змінено KDIR, ARCH=arm64 і CROSS_COMPILE=aarch64-linux-gnu-, решта як у [1]. Модуль збирається через kbuild [2] командою make -C $(KDIR) M=$(PWD) modules (рис. 1).

```text
kirill_study@build-vm:~/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module$ cd ~/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module && make clean >/dev/null && make && file lab02_hello.ko && modinfo lab02_hello.ko
make -C /home/kirill_study/opi-workspace/kernel/KERNEL M=/home/kirill_study/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- modules
make[1]: Entering directory '/home/kirill_study/opi-workspace/kernel/linux-6.18.64'
make[2]: Entering directory '/home/kirill_study/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module'
  CC [M]  src/hello.o
  LD [M]  lab02_hello.o
  MODPOST Module.symvers
  CC [M]  lab02_hello.mod.o
  CC [M]  .module-common.o
  LD [M]  lab02_hello.ko
  BTF [M] lab02_hello.ko
make[2]: Leaving directory '/home/kirill_study/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module'
make[1]: Leaving directory '/home/kirill_study/opi-workspace/kernel/linux-6.18.64'
lab02_hello.ko: ELF 64-bit LSB relocatable, ARM aarch64, version 1 (SYSV), BuildID[sha1]=379bf310c5f3a49ba1fb487e446d0525b022f83f, with debug_info, not stripped
filename:       /home/kirill_study/projects/embedded-linux-course/classroom-templates/lab02-first-kernel-module/lab02_hello.ko
version:        1.1
description:    Lab 02 hello module for Orange Pi One Plus
author:         Kyrylo Hunia
license:        GPL
srcversion:     95B125737FDF7988491AD8F
depends:        
name:           lab02_hello
vermagic:       6.18.64-current-sunxi64 SMP preempt mod_unload aarch64
parm:           name:Name printed when the module loads (charp)
parm:           count:How many times to print the greeting (1..10) (uint)
```

![Рисунок 1 – Збирання lab02_hello.ko і modinfo](screens/01_host_build_module.png)

*Рисунок 1 – Збирання lab02_hello.ko і modinfo*

Рядок vermagic модуля збігається з vermagic штатного модуля dwmac_sun8i, який іде разом з ядром плати (рис. 2). Це ще до insmod показує, що ядро модуль прийме.

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && uname -r; /usr/sbin/modinfo -F vermagic lab02_hello.ko; /usr/sbin/modinfo -F vermagic dwmac_sun8i
6.18.64-current-sunxi64
6.18.64-current-sunxi64 SMP preempt mod_unload aarch64
6.18.64-current-sunxi64 SMP preempt mod_unload aarch64
```

![Рисунок 2 – uname -r і vermagic власного та штатного модулів на платі](screens/02_opi_vermagic.png)

*Рисунок 2 – uname -r і vermagic власного та штатного модулів на платі*

### Код модуля

Повний текст src/hello.c наведено нижче. Перевірки параметрів стоять на початку hello_init: якщо функція повертає -EINVAL, ядро не завантажує модуль, і hello_exit не викликається.

```c
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kyrylo Hunia");
MODULE_DESCRIPTION("Lab 02 hello module for Orange Pi One Plus");
MODULE_VERSION("1.1");

#define COUNT_MIN 1
#define COUNT_MAX 10

static char *name = "Student";
module_param(name, charp, 0444);
MODULE_PARM_DESC(name, "Name printed when the module loads");

static unsigned int count = 1;
module_param(count, uint, 0444);
MODULE_PARM_DESC(count, "How many times to print the greeting (1..10)");

static int __init hello_init(void)
{
    unsigned int i;

    if (!name || name[0] == '\0') {
        pr_err("hello_module: empty name, refusing to load\n");
        return -EINVAL;
    }

    if (count < COUNT_MIN || count > COUNT_MAX) {
        pr_err("hello_module: count=%u is out of range %d..%d\n",
               count, COUNT_MIN, COUNT_MAX);
        return -EINVAL;
    }

    for (i = 0; i < count; i++)
        pr_info("hello_module: [%u/%u] Hello, %s, from kernel space on Orange Pi!\n",
                i + 1, count, name);

    return 0;
}

static void __exit hello_exit(void)
{
    pr_info("hello_module: Goodbye from kernel space on Orange Pi!\n");
}

module_init(hello_init);
module_exit(hello_exit);
```

### Завантаження і вивантаження

Модуль скопійовано на плату через scp і завантажено з name=Student (рис. 3). Перед кожною перевіркою журнал очищався командою dmesg -C, щоб у виводі лишались лише потрібні рядки. Повідомлення «loading out-of-tree module taints kernel» нормальне: так ядро позначає, що в ньому працює код, якого немає в дереві ядра.

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo insmod lab02_hello.ko name=Student; sudo dmesg; lsmod | grep -E 'Module|lab02'
[  422.511992] lab02_hello: loading out-of-tree module taints kernel.
[  422.513216] hello_module: [1/1] Hello, Student, from kernel space on Orange Pi!
Module                  Size  Used by
lab02_hello            12288  0
```

![Рисунок 3 – insmod name=Student, dmesg і lsmod](screens/03_insmod_student.png)

*Рисунок 3 – insmod name=Student, dmesg і lsmod*

Після rmmod у журналі з'явилося прощання з hello_exit, а lsmod модуля вже не показує (рис. 4).

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo rmmod lab02_hello; sudo dmesg; lsmod | grep lab02 || echo 'lab02_hello not loaded'
[  422.967466] hello_module: Goodbye from kernel space on Orange Pi!
lab02_hello not loaded
```

![Рисунок 4 – Вивантаження модуля](screens/04_rmmod.png)

*Рисунок 4 – Вивантаження модуля*

### Перевірка параметрів

З name=Kyrylo модуль вивів моє ім'я. Значення параметра видно у /sys/module/lab02_hello/parameters, файли мають права r--r--r-- відповідно до 0444 (рис. 5).

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo insmod lab02_hello.ko name=Kyrylo; cat /sys/module/lab02_hello/parameters/name; ls -l /sys/module/lab02_hello/parameters/; sudo rmmod lab02_hello; sudo dmesg
Kyrylo
total 0
-r--r--r-- 1 root root 4096 Dec 14 06:13 count
-r--r--r-- 1 root root 4096 Dec 14 06:13 name
[  423.431439] hello_module: [1/1] Hello, Kyrylo, from kernel space on Orange Pi!
[  423.492687] hello_module: Goodbye from kernel space on Orange Pi!
```

![Рисунок 5 – Параметр name=Kyrylo і його файл у sysfs](screens/05_name_kyrylo.png)

*Рисунок 5 – Параметр name=Kyrylo і його файл у sysfs*

Порожнє ім'я модуль відхиляє: insmod повертає код 1 і пише «Invalid parameters» (так у користувацькому просторі виглядає EINVAL), а в журналі є повідомлення з hello_init (рис. 6).

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo insmod lab02_hello.ko name=; echo "exit code: $?"; sudo dmesg
insmod: ERROR: could not insert module lab02_hello.ko: Invalid parameters
exit code: 1
[  435.357077] hello_module: empty name, refusing to load
```

![Рисунок 6 – Відмова завантаження з порожнім name](screens/06_name_empty.png)

*Рисунок 6 – Відмова завантаження з порожнім name*

Межові значення count=1 і count=10 проходять, привітання виводиться відповідно один і десять разів (рис. 7). Після кожного успішного завантаження модуль вивантажувався.

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo insmod lab02_hello.ko name=Kyrylo count=1; sudo rmmod lab02_hello; sudo insmod lab02_hello.ko name=Kyrylo count=10; sudo rmmod lab02_hello; sudo dmesg
[  424.439327] hello_module: [1/1] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.513157] hello_module: Goodbye from kernel space on Orange Pi!
[  424.569484] hello_module: [1/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569508] hello_module: [2/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569512] hello_module: [3/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569516] hello_module: [4/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569521] hello_module: [5/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569525] hello_module: [6/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569529] hello_module: [7/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569534] hello_module: [8/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569538] hello_module: [9/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.569542] hello_module: [10/10] Hello, Kyrylo, from kernel space on Orange Pi!
[  424.632883] hello_module: Goodbye from kernel space on Orange Pi!
```

![Рисунок 7 – count=1 і count=10](screens/07_count_1_10.png)

*Рисунок 7 – count=1 і count=10*

Значення за межами діапазону, count=0 і count=11, відхиляються з -EINVAL (рис. 8).

```text
kirill@orangepioneplus:~/labs/lab02$ cd ~/labs/lab02 && sudo dmesg -C; sudo insmod lab02_hello.ko count=0; echo "exit code: $?"; sudo insmod lab02_hello.ko count=11; echo "exit code: $?"; sudo dmesg
insmod: ERROR: could not insert module lab02_hello.ko: Invalid parameters
exit code: 1
insmod: ERROR: could not insert module lab02_hello.ko: Invalid parameters
exit code: 1
[  435.820131] hello_module: count=0 is out of range 1..10
[  435.917973] hello_module: count=11 is out of range 1..10
```

![Рисунок 8 – Відмова з count=0 і count=11](screens/08_count_0_11.png)

*Рисунок 8 – Відмова з count=0 і count=11*

### Відповіді на питання

Чому в модулі немає main()? Модуль не є окремою програмою з власним процесом. Він виконується в адресному просторі ядра, а ядро саме викликає його функції: ініціалізацію при insmod і очищення при rmmod [3, 4].

Що робить module_init? Макрос реєструє функцію, яку ядро викликає під час завантаження модуля. Її результат 0 означає успіх, від'ємний код помилки скасовує завантаження. module_exit так само реєструє функцію для вивантаження.

Що таке vermagic? Рядок у секції .modinfo з версією ядра і ключовими опціями збирання. У нас це «6.18.64-current-sunxi64 SMP preempt mod_unload aarch64». Ядро порівнює його зі своїм під час завантаження.

Коли з'являється «Invalid module format»? Коли vermagic не збігається з ядром, коли модуль зібрано під іншу архітектуру (наприклад, armhf .ko на arm64), або коли за увімкненого MODVERSIONS не збігаються контрольні суми символів.

Параметр name і права 0444. module_param(name, charp, 0444) дозволяє передати рядок під час insmod, ядро виділяє для нього пам'ять і записує вказівник у змінну name. Права 0444 означають, що файл параметра в sysfs можуть читати всі, а записувати не може ніхто, навіть root, тому значення не зміниться, поки модуль працює.

## Висновок

Модуль lab02_hello зібрано на хості під ядро 6.18.64-current-sunxi64, його vermagic збігся зі штатними модулями плати, і він завантажився на Orange Pi One Plus з першої спроби. Параметр name працює: Student і Kyrylo з'являються в dmesg, а порожнє ім'я відхиляється з -EINVAL. Новий параметр count приймає значення від 1 до 10, межові 1 і 10 дають один і десять рядків привітання, 0 і 11 відхиляються з -EINVAL. Після кожного rmmod у журналі є рядок з hello_exit, і lsmod модуля не показує. Через 0444 обидва параметри видно в sysfs лише для читання.

## Список використаних джерел

1. Embedded Linux Course : навчальний репозиторій курсу. GitHub. URL: https://github.com/ant112342/embedded-linux-course (дата звернення: 14.12.2026).
2. Building External Modules. The Linux Kernel documentation. URL: https://docs.kernel.org/kbuild/modules.html (дата звернення: 14.12.2026).
3. Corbet J., Rubini A., Kroah-Hartman G. Linux Device Drivers. 3rd ed. Sebastopol : O'Reilly Media, 2005. 615 p.
4. Love R. Linux Kernel Development. 3rd ed. Upper Saddle River : Addison-Wesley, 2010. 440 p.
