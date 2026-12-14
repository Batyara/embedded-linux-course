# Лабораторна робота №1

Виконав: студент гр. ДК-31 Гуня К. Ю. (GitHub: Batyara)

## Мета роботи

Запустити Linux на одноплатному комп'ютері, налаштувати доступ до нього по мережі через SSH, крос-компілювати і запустити на платі першу програму, підготувати на хості дерево ядра, версія якого збігається з ядром плати.

## Порядок роботи

1. Записати образ Debian на microSD і завантажити з нього плату.
2. Налаштувати мережу та доступ по SSH.
3. Перевірити систему, що працює на платі.
4. Крос-компілювати програму для ARM і запустити її на платі.
5. Зібрати дерево ядра на хості та порівняти його версію з ядром плати.

## Хід роботи

### Обладнання та відхилення від методичних вказівок

BeagleBone Black отримати не вийшло, тому роботу виконано на Orange Pi One Plus, яку викладач дозволив використовувати замість BBB. На платі стоять SoC Allwinner H6 (чотири ядра Cortex-A53, arm64), 1 ГБ LPDDR3, контролер живлення AXP805 і гігабітний PHY RTL8211E. Через іншу архітектуру команди з методичних вказівок [1] довелося змінити: компілятор aarch64-linux-gnu- замість arm-linux-gnueabihf-, ядро Image замість zImage, а bb-kernel не підходить зовсім, бо він збирає ядро для AM335x.

Хостом слугувала віртуальна машина з Ubuntu 24.04 на домашньому сервері (у методичних вказівках Ubuntu 22.04). Різниця на роботу не вплинула: потрібні пакети gcc-aarch64-linux-gnu і залежності для збирання ядра є в стандартних репозиторіях.

### Образ і запис на microSD

Для плати взято образ Armbian community 26.11.0-trunk.137 на базі Debian 13 trixie з ядром 6.18.64 [2]. Контрольна сума архіву збіглася з тією, що опублікована на сторінці релізу (рис. 1).

```text
kirill_study@build-vm:~/opi-workspace/downloads$ cd ~/opi-workspace/downloads && ls -lh Armbian*.img.xz opi-lab.img && sha256sum Armbian*.img.xz opi-lab.img
-rw-rw-r-- 1 kirill_study kirill_study 318M Nov 20 19:42 Armbian_community_26.11.0-trunk.137_Orangepioneplus_trixie_current_6.18.64_minimal.img.xz
-rw-rw-r-- 1 kirill_study kirill_study 1.6G Dec 14 02:41 opi-lab.img
d67f3a04b7b6b1f12e034ef787a9a4d728c4877c3897c301baad6dd490bd7be4  Armbian_community_26.11.0-trunk.137_Orangepioneplus_trixie_current_6.18.64_minimal.img.xz
a712cfa06cffbc5076ce559ee023c1448e3004314c0fc4675c6270c36fb6669c  opi-lab.img
```

![Рисунок 1 – Контрольні суми вихідного образу та підготовленого opi-lab.img](screens/01_image_sha256.png)

*Рисунок 1 – Контрольні суми вихідного образу та підготовленого opi-lab.img*

USB-UART перехідника в мене не було, а у Orange Pi немає USB-мережі, як у BBB. Тому мережу і користувача налаштовано прямо в образі ще до запису. Образ змонтовано на хості через loop-пристрій, у chroot з qemu-aarch64-static створено користувача kirill з SSH-ключем і правом sudo, вимкнено майстер першого входу Armbian і вхід по паролю. Для Ethernet задано статичну адресу 192.168.120.170/24 через netplan. Отриманий opi-lab.img записано на картку 64 ГБ командою dd, після запису картку прочитано назад, і сума SHA-256 збіглася з образом.

### Перевірка системи на платі

Перший запуск тривав кілька хвилин: Armbian під час першого завантаження розширює кореневий розділ на всю картку. Після цього плата відповіла по SSH за адресою 192.168.120.170. Ядро і дистрибутив показано на рис. 2 і рис. 3.

```text
kirill@orangepioneplus:~$ uname -a; uname -r
Linux orangepioneplus 6.18.64-current-sunxi64 #1 SMP PREEMPT Tue Nov 17 10:11:40 UTC 2026 aarch64 GNU/Linux
6.18.64-current-sunxi64
```

![Рисунок 2 – Версія ядра на платі](screens/02_opi_uname.png)

*Рисунок 2 – Версія ядра на платі*

```text
kirill@orangepioneplus:~$ cat /etc/os-release
PRETTY_NAME="Armbian_community 26.11.0-trunk.137 trixie"
NAME="Debian GNU/Linux"
VERSION_ID="13"
VERSION="13 (trixie)"
VERSION_CODENAME=trixie
DEBIAN_VERSION_FULL=13.7
ID=debian
HOME_URL="https://www.armbian.com"
SUPPORT_URL="https://forum.armbian.com"
BUG_REPORT_URL="https://www.armbian.com/bugs"
ARMBIAN_PRETTY_NAME="Armbian_community 26.11.0-trunk.137 trixie"
```

![Рисунок 3 – Версія дистрибутива](screens/03_opi_os_release.png)

*Рисунок 3 – Версія дистрибутива*

Розділ mmcblk0p1 займає 58,9 ГБ, тобто розширення пройшло успішно (рис. 4). Журнали Armbian тримає в zram, щоб менше писати на картку.

```text
kirill@orangepioneplus:~$ lsblk; df -h /
NAME        MAJ:MIN RM   SIZE RO TYPE MOUNTPOINTS
mmcblk0     179:0    0  59.5G  0 disk 
└─mmcblk0p1 179:1    0  58.9G  0 part /var/log.hdd
                                      /
zram0       254:0    0 485.2M  0 disk [SWAP]
zram1       254:1    0    50M  0 disk /var/log
zram2       254:2    0     0B  0 disk 
Filesystem      Size  Used Avail Use% Mounted on
/dev/mmcblk0p1   58G  1.4G   56G   3% /
```

![Рисунок 4 – Розділи microSD і використання диска](screens/04_opi_lsblk.png)

*Рисунок 4 – Розділи microSD і використання диска*

Мережевий інтерфейс у цьому ядрі називається end0, а не eth0, тому в netplan я задав шаблон імені e* (рис. 5). Модель плати з дерева пристроїв і процесор показано на рис. 6.

```text
kirill@orangepioneplus:~$ ip -br addr; ip route; sudo cat /etc/netplan/10-lab-static.yaml
lo               UNKNOWN        127.0.0.1/8 ::1/128 
end0             UP             192.168.120.170/24 fe80::1:33ff:fef9:25d6/64 
default via 192.168.120.11 dev end0 proto static 
192.168.120.0/24 dev end0 proto kernel scope link src 192.168.120.170 
network:
  version: 2
  renderer: networkd
  ethernets:
    lan0:
      match:
        name: "e*"
      addresses: [192.168.120.170/24]
      routes:
        - to: default
          via: 192.168.120.11
      nameservers:
        addresses: [192.168.120.11, 1.1.1.1]
```

![Рисунок 5 – Адреса, маршрут і конфігурація netplan](screens/05_opi_ip_addr.png)

*Рисунок 5 – Адреса, маршрут і конфігурація netplan*

```text
kirill@orangepioneplus:~$ cat /proc/device-tree/model; echo; lscpu | head -12; free -h
OrangePi One Plus
Architecture:                            aarch64
CPU op-mode(s):                          32-bit, 64-bit
Byte Order:                              Little Endian
CPU(s):                                  4
On-line CPU(s) list:                     0-3
Vendor ID:                               ARM
Model name:                              Cortex-A53
Model:                                   4
Thread(s) per core:                      1
Core(s) per cluster:                     4
Socket(s):                               -
Cluster(s):                              1
               total        used        free      shared  buff/cache   available
Mem:           970Mi       106Mi       708Mi       1.9Mi       172Mi       863Mi
Swap:          485Mi          0B       485Mi
```

![Рисунок 6 – Модель плати, процесор і пам'ять](screens/06_opi_cpu_dt.png)

*Рисунок 6 – Модель плати, процесор і пам'ять*

### Крос-компіляція першої програми

У Makefile шаблону змінено лише компілятор: CC = aarch64-linux-gnu-gcc. Утиліта file підтверджує, що вийшов 64-бітний ELF для ARM aarch64 (рис. 7).

```text
kirill_study@build-vm:~/projects/embedded-linux-course/classroom-templates/lab01-board-bringup$ cd ~/projects/embedded-linux-course/classroom-templates/lab01-board-bringup && make clean && make && file build/hello
rm -rf build
mkdir -p build
aarch64-linux-gnu-gcc -O2 -Wall -Wextra src/hello.c -o build/hello
build/hello: ELF 64-bit LSB pie executable, ARM aarch64, version 1 (SYSV), dynamically linked, interpreter /lib/ld-linux-aarch64.so.1, BuildID[sha1]=a9f87c6a2c49e3f5559df517260cc289794210bf, for GNU/Linux 3.7.0, not stripped
```

![Рисунок 7 – Збирання hello на хості](screens/07_host_build_hello.png)

*Рисунок 7 – Збирання hello на хості*

Програму скопійовано на плату через scp і запущено (рис. 8). Вона зібрана динамічно, але запускається без проблем, бо glibc на платі (Debian 13) новіша за ту, що на хості.

```text
kirill@orangepioneplus:~/labs/lab01$ cd labs/lab01 && ls -l hello && ./hello
-rwxrwxr-x 1 kirill kirill 70312 Dec 14 06:11 hello
Hello from Lab 01 on Orange Pi One Plus!
```

![Рисунок 8 – Запуск hello на Orange Pi One Plus](screens/08_opi_run_hello.png)

*Рисунок 8 – Запуск hello на Orange Pi One Plus*

### Дерево ядра для ЛР2

Armbian не публікує готового дерева з підготовленими заголовками для цієї версії, тому дерево зібрано вручну. З kernel.org [3] завантажено linux-6.18.64 і перевірено його суму за sha256sums.asc. Конфігурацію взято з самої плати (/boot/config-6.18.64-current-sunxi64), а суфікс версії задано через CONFIG_LOCALVERSION="-current-sunxi64". Збирання Image, модулів і dtb пройшло без помилок; результати лежать у deploy (рис. 9).

```text
kirill_study@build-vm:~/opi-workspace/kernel$ cd ~/opi-workspace/kernel && ls -lh deploy/
total 764M
-rw-rw-r-- 1 kirill_study kirill_study 172K Dec 14 03:10 6.18.64-current-sunxi64-dtbs.tar.gz
-rw-rw-r-- 1 kirill_study kirill_study 726M Dec 14 03:10 6.18.64-current-sunxi64-modules.tar.gz
-rw-rw-r-- 1 kirill_study kirill_study  38M Dec 14 03:08 6.18.64-current-sunxi64.Image
-rw-rw-r-- 1 kirill_study kirill_study 235K Dec 14 03:08 config-6.18.64-current-sunxi64
```

![Рисунок 9 – Артефакти збирання ядра](screens/09_host_deploy.png)

*Рисунок 9 – Артефакти збирання ядра*

Повна версія дерева на хості та uname -r на платі однакові: 6.18.64-current-sunxi64 (рис. 10).

```text
kirill_study@build-vm:~/opi-workspace/kernel/KERNEL$ cd ~/opi-workspace/kernel/KERNEL && make -s ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- kernelrelease; cat include/config/kernel.release; ssh opi uname -r
6.18.64-current-sunxi64
6.18.64-current-sunxi64
6.18.64-current-sunxi64
```

![Рисунок 10 – Порівняння kernel.release на хості та uname -r на платі](screens/10_host_kernel_release.png)

*Рисунок 10 – Порівняння kernel.release на хості та uname -r на платі*

Обмеження цього підходу: Armbian додає до ядра свої патчі, а у ванільному дереві їх немає. Порівняння конфігурацій показало, що відсутні лише опції драйверів із цих патчів (Wi-Fi Unisoc і XRADIO, PHY AC200/AC300 тощо). Для зовнішнього модуля важливі повна версія і рядок vermagic, а CONFIG_MODVERSIONS у конфігурації вимкнено, тому контрольні суми символів ядро не перевіряє. Щоб apt не оновив ядро на платі до 6.18.67, пакети ядра зафіксовано командою apt-mark hold.

### Відповіді на питання

Чи збігаються версії? Так, обидві дорівнюють 6.18.64-current-sunxi64.

Навіщо ЛР2 потрібне дерево саме цієї версії? Модуль збирається з заголовками та конфігурацією конкретного ядра, і при завантаженні ядро порівнює рядок vermagic модуля зі своїм. Якщо версія або ключові опції (SMP, preempt, mod_unload) відрізняються, insmod відмовить з помилкою Invalid module format. Крім того, структури ядра між версіями змінюються, і модуль, зібраний під інше ядро, може зламати систему навіть якби його вдалося завантажити.

## Висновок

Orange Pi One Plus запущено з Armbian 26.11 (Debian 13, ядро 6.18.64-current-sunxi64), без UART: мережу, користувача і SSH-ключ я заклав в образ до запису на картку. Плата працює за статичною адресою 192.168.120.170, вхід тільки по ключу. Програму hello крос-компільовано для aarch64 на хості, на платі вона вивела очікуваний рядок. Дерево ядра зібрано з ванільних джерел 6.18.64 з конфігурацією плати, і його kernel.release збігся з uname -r. Патчів Armbian у дереві немає, але для модулів ЛР2 цього достатньо, бо MODVERSIONS вимкнено і перевіряється тільки vermagic.

## Список використаних джерел

1. Embedded Linux Course : навчальний репозиторій курсу. GitHub. URL: https://github.com/ant112342/embedded-linux-course (дата звернення: 14.12.2026).
2. Orange Pi One Plus. Armbian. URL: https://www.armbian.com/orange-pi-one-plus/ (дата звернення: 14.12.2026).
3. The Linux Kernel Archives. URL: https://www.kernel.org/ (дата звернення: 14.12.2026).
