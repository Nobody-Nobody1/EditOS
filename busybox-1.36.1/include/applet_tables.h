/* This is a generated file, don't edit */

#define NUM_APPLETS 30
#define KNOWN_APPNAME_OFFSETS 0

const char applet_names[] ALIGN1 = ""
"[" "\0"
"[[" "\0"
"ash" "\0"
"basename" "\0"
"cat" "\0"
"cttyhack" "\0"
"dmesg" "\0"
"echo" "\0"
"false" "\0"
"halt" "\0"
"hostname" "\0"
"kill" "\0"
"ls" "\0"
"mdev" "\0"
"mkdir" "\0"
"mknod" "\0"
"mount" "\0"
"mountpoint" "\0"
"pidof" "\0"
"poweroff" "\0"
"ps" "\0"
"reboot" "\0"
"setsid" "\0"
"sh" "\0"
"sleep" "\0"
"test" "\0"
"true" "\0"
"umount" "\0"
"uname" "\0"
"which" "\0"
;

#define APPLET_NO_ash 2
#define APPLET_NO_basename 3
#define APPLET_NO_cat 4
#define APPLET_NO_cttyhack 5
#define APPLET_NO_dmesg 6
#define APPLET_NO_echo 7
#define APPLET_NO_false 8
#define APPLET_NO_halt 9
#define APPLET_NO_hostname 10
#define APPLET_NO_kill 11
#define APPLET_NO_ls 12
#define APPLET_NO_mdev 13
#define APPLET_NO_mkdir 14
#define APPLET_NO_mknod 15
#define APPLET_NO_mount 16
#define APPLET_NO_mountpoint 17
#define APPLET_NO_pidof 18
#define APPLET_NO_poweroff 19
#define APPLET_NO_ps 20
#define APPLET_NO_reboot 21
#define APPLET_NO_setsid 22
#define APPLET_NO_sh 23
#define APPLET_NO_sleep 24
#define APPLET_NO_test 25
#define APPLET_NO_true 26
#define APPLET_NO_umount 27
#define APPLET_NO_uname 28
#define APPLET_NO_which 29

#ifndef SKIP_applet_main
int (*const applet_main[])(int argc, char **argv) = {
test_main,
test_main,
ash_main,
basename_main,
cat_main,
cttyhack_main,
dmesg_main,
echo_main,
false_main,
halt_main,
hostname_main,
kill_main,
ls_main,
mdev_main,
mkdir_main,
mknod_main,
mount_main,
mountpoint_main,
pidof_main,
halt_main,
ps_main,
halt_main,
setsid_main,
ash_main,
sleep_main,
test_main,
true_main,
umount_main,
uname_main,
which_main,
};
#endif

