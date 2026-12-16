## 内核子任务 增强内核及文件系统能力

### Openaharmony erofs文件系统

| 开发信息        | 详细信息                     |
| --------------- | ---------------------------- |
| 开发板          | `wukong100`                  |
| 验证内核版本    | `Linux 6.6`                  |
| erofs-utils版本 | `erofs-utils-1.8.4`          |
| OpenHarmony版本 | `OpenHarmony_MobileOS_7.0.1` |

### 使用说明：

1.拉取`erofs-utils`代码放到`OpenHarmony`源码的`third_party`目录下面

`erofs-utils` 适配代码地址：[erofs:适配OpenHarmony third_party的erofs工具集 - AtomGit](https://gitcode.com/Gem_dzq/erofs)

2.打开`erofs_enable`的编译flag，编译命令如下

**OpenHarmony系统镜像**：`./build.sh --product-name wukong100 --ccache --gn-args make_pac_format_image=true --gn-args erofs_enable=true"`

**ohos-sdk**：`./build.sh --product-name ohos-sdk --gn-args erofs_enable=true"`

3.烧录参考:https://gitcode.com/htt1997/dayu600_flash_tools

通过制作EROFS镜像烧录到wukong100设备中，然后开机，通过hdc连接进行文件系统验证

通过命令查看当前设备的OpenHarmony版本信息和Linux内核信息，以及通过mount查看各分区挂载情况

```sh
# begetctl dump api
Begin dump syspara
=======================
DeviceType:default
Manufacture:default
Brand:default
MarketName:OpenHarmony 3.2
ProductSeries:default
ProductModel:ohos
ProductModelAlias:ohos
SoftwareModel:default
HardwareModel:default
Serial:6540400500000000000000000824012c
OSFullName:OpenHarmony-7.1.0.26(Canary1)
DisplayVersion:OpenHarmony 7.1.0.26
BootloaderVersion:bootloader
GetSecurityPatchTag:2026/12/01
AbiList:arm64-v8a
IncrementalVersion:default
VersionId:default/default/default/default/OpenHarmony-7.1.0.26(Canary1)/ohos/default/26/default/default
BuildType:default
BuildUser:default
BuildHost:default
BuildTime:default
BuildRootHash:default
GetOsReleaseType:Canary1
GetHardwareProfile:default
FirstApiVersion:1
GetSerial:6540400500000000000000000824012c
acl serial:
GetDevUdid:269CB174E86AC78C7582CA4A8F9D32C2897D1465D90AB9072C0B4E8510CBF611
Acl devUdid:
Version:7.1.0.26
GetSdkApiVersion:26
GetSystemCommitId:1455
=======================
End dump syspara
#
# uname -a
Linux localhost 6.6.101 #5 SMP PREEMPT Wed Dec  2 10:59:14 CST 2026 aarch64 Toybox
#
# cat /vendor/etc/fstab.uis7885
# Copyright (c) 2025 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
# fstab file.
#<src>                                                  <mnt_point> <type>    <mnt_flags and options>                              <fs_mgr_flags>
/dev/block/platform/soc/soc:ap-ahb/22000000.ufs/by-name/system               /usr       erofs     ro  wait,required,hvb
/dev/block/platform/soc/soc:ap-ahb/22000000.ufs/by-name/vendor              /vendor        erofs     ro  wait,required,hvb
/dev/block/platform/soc/soc:ap-ahb/22000000.ufs/by-name/sys_prod            /sys_prod        erofs     ro wait
/dev/block/platform/soc/soc:ap-ahb/22000000.ufs/by-name/userdata            /data       f2fs     discard,noatime,nosuid,nodev,fscrypt=2:aes-256-cts:aes-256-xts,usrquota  wait,check,fileencryption=software,quota
/dev/block/platform/soc/soc:ap-ahb/22000000.ufs/by-name/misc /misc none none wait,required
#
#
# mount
tmpfs on /dev type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt/data type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /storage type tmpfs (rw,seclabel,nosuid,nodev,noexec,relatime,mode=755)
devpts on /dev/pts type devpts (rw,seclabel,relatime,mode=600,ptmxmode=000)
proc on /proc type proc (rw,relatime,gid=3009,hidepid=invisible)
sysfs on /sys type sysfs (rw,seclabel,relatime)
selinuxfs on /sys/fs/selinux type selinuxfs (rw,relatime)
/dev/block/sda47 on / type erofs (ro,seclabel,nodev,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda48 on /vendor type erofs (ro,seclabel,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda49 on /sys_prod type erofs (ro,seclabel,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda63 on /data type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
tmpfs on /module_update type tmpfs (rw,seclabel,nosuid,nodev,noexec,relatime,mode=755)
none on /config type configfs (rw,nosuid,nodev,noexec,relatime)
/sys/kernel/debug on /sys/kernel/debug type debugfs (rw,seclabel,relatime,mode=755)
/sys/kernel/tracing on /sys/kernel/tracing type tracefs (rw,seclabel,relatime)
tracefs on /sys/kernel/debug/tracing type tracefs (rw,seclabel,relatime)
none on /dev/cpuset type cgroup (rw,relatime,cpuset,clone_children)
none on /dev/cpuctl type cgroup (rw,relatime,cpu)
pstore on /sys/fs/pstore type pstore (rw,seclabel,nosuid,nodev,noexec,relatime)
none on /dev/memcg type cgroup (rw,relatime,memory)
none on /dev/frz type cgroup (rw,relatime,freezer)
tmpfs on /mnt/user/100/nosharefs/docs type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt/user/100/sharefs/docs type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el1/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
hdc on /dev/usb-ffs/hdc type functionfs (rw,relatime)
mtp on /dev/usb-ffs/mtp type functionfs (rw,relatime)
ptp on /dev/usb-ffs/ptp type functionfs (rw,relatime)
/dev/block/sda63 on /system/usr/ohos_icu/icudt72l.dat type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/data/service/el2/100/hmdfs/account on /mnt/hmdfs/100/account type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/media/100 type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/cloud/100 type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/cloud/100/files/Docs type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/non_account on /mnt/hmdfs/100/non_account type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/non_account_cache/,real_dst=/mnt/hmdfs/100/non_account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/data/100/cloud_fuse on /mnt/hmdfs/100/cloud type hmdfs (rw,nodev,relatime,insensitive,merge_disable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cloud/,real_dst=/mnt/hmdfs/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/share on /mnt/share/100 type sharefs (rw,nodev,relatime,user_id=100)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el2/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/data/service/el2/100/hmdfs/account on /mnt/user/100/nosharefs/appdata/el2/distributedfiles type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el5/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/storage/media/100/local/files/Docs on /mnt/user/100/currentUser/other type sharefs (rw,nodev,relatime,user_id=100,override_support_delete)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/currentUser/other/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/data/service/el2/100/hmdfs/account on /mnt/user/100/currentUser/filemgr type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/currentUser/filemgr/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/storage/media/100/local/files/Docs on /mnt/user/100/sharefs/docs/currentUser type sharefs (rw,nodev,relatime,user_id=100,override_support_delete)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/sharefs/docs/currentUser/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/data/service/el2/100/hmdfs/account on /mnt/user/100/nosharefs/docs/currentUser type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/nosharefs/docs/currentUser/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/dev/fuse on /mnt/data/100/media_fuse/Photo type fuse (rw,fscontext=u:object_r:hmdfs:s0,context=u:object_r:hmdfs:s0,nosuid,nodev,noexec,noatime,user_id=0,group_id=0,default_permissions,allow_other)
```

为了调试开发erofs文件系统，通过overlay方式进行remount，可以重新挂载各erofs分区，并在各erofs分区上进行读写操作。

```sh
#
#
# mount
tmpfs on /dev type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt/data type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /storage type tmpfs (rw,seclabel,nosuid,nodev,noexec,relatime,mode=755)
devpts on /dev/pts type devpts (rw,seclabel,relatime,mode=600,ptmxmode=000)
proc on /proc type proc (rw,relatime,gid=3009,hidepid=invisible)
sysfs on /sys type sysfs (rw,seclabel,relatime)
selinuxfs on /sys/fs/selinux type selinuxfs (rw,relatime)
/dev/block/sda47 on / type erofs (ro,seclabel,nodev,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda48 on /vendor type erofs (ro,seclabel,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda49 on /sys_prod type erofs (ro,seclabel,relatime,user_xattr,acl,cache_strategy=readaround)
/dev/block/sda63 on /data type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
tmpfs on /module_update type tmpfs (rw,seclabel,nosuid,nodev,noexec,relatime,mode=755)
none on /config type configfs (rw,nosuid,nodev,noexec,relatime)
/dev/block/loop0 on /data/overlay/store type ext4 (rw,seclabel,nodev,noatime,file=/data/overlay/overlay_store.img)
overlay on /system type overlay (rw,seclabel,relatime,lowerdir=/system,upperdir=/data/overlay/store/system/upper,workdir=/data/overlay/store/system/work)
overlay on /vendor type overlay (rw,seclabel,relatime,lowerdir=/vendor,upperdir=/data/overlay/store/vendor/upper,workdir=/data/overlay/store/vendor/work)
overlay on /sys_prod type overlay (rw,seclabel,relatime,lowerdir=/sys_prod,upperdir=/data/overlay/store/sys_prod/upper,workdir=/data/overlay/store/sys_prod/work,uuid=null)
/sys/kernel/debug on /sys/kernel/debug type debugfs (rw,seclabel,relatime,mode=755)
/sys/kernel/tracing on /sys/kernel/tracing type tracefs (rw,seclabel,relatime)
tracefs on /sys/kernel/debug/tracing type tracefs (rw,seclabel,relatime)
none on /dev/cpuset type cgroup (rw,relatime,cpuset,clone_children)
none on /dev/cpuctl type cgroup (rw,relatime,cpu)
pstore on /sys/fs/pstore type pstore (rw,seclabel,nosuid,nodev,noexec,relatime)
none on /dev/memcg type cgroup (rw,relatime,memory)
none on /dev/frz type cgroup (rw,relatime,freezer)
tmpfs on /mnt/user/100/nosharefs/docs type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
tmpfs on /mnt/user/100/sharefs/docs type tmpfs (rw,seclabel,nosuid,relatime,mode=755)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el1/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
hdc on /dev/usb-ffs/hdc type functionfs (rw,relatime)
mtp on /dev/usb-ffs/mtp type functionfs (rw,relatime)
ptp on /dev/usb-ffs/ptp type functionfs (rw,relatime)
/dev/block/sda63 on /system/usr/ohos_icu/icudt72l.dat type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/data/service/el2/100/hmdfs/account on /mnt/hmdfs/100/account type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/media/100 type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/cloud/100 type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/account on /storage/cloud/100/files/Docs type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/hmdfs/non_account on /mnt/hmdfs/100/non_account type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/non_account_cache/,real_dst=/mnt/hmdfs/100/non_account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/data/100/cloud_fuse on /mnt/hmdfs/100/cloud type hmdfs (rw,nodev,relatime,insensitive,merge_disable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cloud/,real_dst=/mnt/hmdfs/100/cloud,offline_stash,dentry_cache)
/data/service/el2/100/share on /mnt/share/100 type sharefs (rw,nodev,relatime,user_id=100)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el2/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/data/service/el2/100/hmdfs/account on /mnt/user/100/nosharefs/appdata/el2/distributedfiles type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/dev/block/sda63 on /mnt/user/100/nosharefs/appdata/el5/base type f2fs (rw,lazytime,seclabel,nosuid,nodev,noatime,background_gc=on,nogc_merge,discard,discard_unit=block,user_xattr,inline_xattr,acl,inline_data,inline_dentry,flush_merge,barrier,extent_cache,mode=adaptive,active_logs=6,usrquota,alloc_mode=default,checkpoint_merge,fsync_mode=posix,memory=normal,errors=continue)
/storage/media/100/local/files/Docs on /mnt/user/100/currentUser/other type sharefs (rw,nodev,relatime,user_id=100,override_support_delete)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/currentUser/other/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/data/service/el2/100/hmdfs/account on /mnt/user/100/currentUser/filemgr type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/currentUser/filemgr/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/storage/media/100/local/files/Docs on /mnt/user/100/sharefs/docs/currentUser type sharefs (rw,nodev,relatime,user_id=100,override_support_delete)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/sharefs/docs/currentUser/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/data/service/el2/100/hmdfs/account on /mnt/user/100/nosharefs/docs/currentUser type hmdfs (rw,nodev,relatime,insensitive,merge_enable,ra_pages=512,user_id=100,cache_dir=/data/service/el2/100/hmdfs/cache/account_cache/,real_dst=/mnt/hmdfs/100/account,cloud_dir=/mnt/data/100/cloud,offline_stash,dentry_cache)
/mnt/user/100/nosharefs/appdata on /mnt/user/100/nosharefs/docs/currentUser/appdata type sharefs (rw,nodev,relatime,user_id=100,override_support_delete,sniffer)
/dev/fuse on /mnt/data/100/media_fuse/Photo type fuse (rw,fscontext=u:object_r:hmdfs:s0,context=u:object_r:hmdfs:s0,nosuid,nodev,noexec,noatime,user_id=0,group_id=0,default_permissions,allow_other)
#
# cd /system/lib/
# touch test.so
# ls
ld-musl-aarch64.so.1  test.so
```

