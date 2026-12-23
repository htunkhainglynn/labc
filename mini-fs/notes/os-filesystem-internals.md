# Filesystem Internals

> Personal study notes — File I/O, file identity and durability

## 1. Filename, inode, data blocks

File name ဆိုတာ file ရဲ့ identity မဟုတ်ဘူး။ Directory က name နဲ့ inode number ကို ချိတ်ထားပေးတာ။ Inode က metadata နဲ့ file content ရှိရာကို ညွှန်းပေးတယ်။

![Path lookup resolves directory mappings to inode metadata and file data blocks](diagrams/path-lookup-detailed-v2.svg)

### 1.1 Directory ကိုယ်တိုင်လည်း inode ရှိတယ်

`data/` က directory ဖြစ်ပေမဲ့ filesystem object တစ်ခုပါပဲ။ Regular file နဲ့ directory နှစ်ခုလုံးကို တူညီတဲ့ filesystem inode namespace ထဲမှာ ခွဲခြားသတ်မှတ်ထားတယ်။

**Parent directory — `/` (inode #2)**

| Name | Inode number | Type |
| :--- | ---: | :--- |
| `data` | **100** | Directory |

**Inode table — same filesystem**

| Metadata | Inode #100 | Inode #103 |
| :--- | :--- | :--- |
| Type | **Directory** | **Regular file** |
| Owner (UID) | `501` | `501` |
| Permissions | `0755` | `0644` |
| Size | Filesystem-dependent | `21 bytes` |
| Link count | `2` (illustrative) | `1` |
| Data block reference | **#500** | **#501** |

**Block #500 — directory contents (`data/`)**

| Entry name | Inode number |
| :--- | ---: |
| `.` | 100 |
| `..` | 2 |
| `sstable_003.dat` | **103** |

**Block #501 — regular file contents**

```text
apple 100
banana 200
```

### 1.2 Path lookup — `/data/sstable_003.dat`

| Step | Lookup | Result |
| ---: | :--- | :--- |
| 1 | Root directory ထဲမှာ `data` ရှာ | Inode #100 |
| 2 | Inode #100 ရဲ့ directory data ဖတ် | Block #500 |
| 3 | `sstable_003.dat` ရှာ | Inode #103 |
| 4 | Inode #103 ရဲ့ file data ဖတ် | Block #501 → `apple 100`, `banana 200` |

Directory နဲ့ regular file ရဲ့ အဓိကကွာခြားချက်က data ကို ဘယ်လို interpret လုပ်လဲဆိုတာပဲ။ Directory data မှာ name-to-inode mappings ရှိပြီး regular file data မှာ application ရေးထားတဲ့ bytes ရှိတယ်။

Record နှစ်ခုစလုံး newline နဲ့ဆုံးရင် 21 bytes ဖြစ်တယ်။ UID 501 နဲ့ block #501 တူနေတာက တိုက်ဆိုင်တာပဲ။ Inode table, block numbers, `.` / `..` entries နဲ့ directory link count တို့က traditional Unix filesystem ကို အခြေခံထားတဲ့ conceptual example ဖြစ်တယ်။ Actual on-disk layout က filesystem ပေါ်မူတည်တယ်။

**Why?** 10 GB file တစ်ခု rename လုပ်တဲ့အခါ 10 GB ပြန်ရေးစရာမလိုဘူး။ Name mapping ကို ပြောင်းလိုက်ရုံနဲ့ file identity နဲ့ content ကို ဆက်သုံးနိုင်တယ်။

## 2. Hard link vs copy

```sh
printf 'apple 100\n' > apple.dat
ln apple.dat copy.dat
ls -li apple.dat copy.dat
```

| Name | Inode | Content | Link count |
| :--- | ---: | :--- | ---: |
| apple.dat | 103 | apple 100 | 2 |
| copy.dat | 103 | apple 100 | 2 |

```sh
printf 'apple 999\n' > copy.dat
```

| Name | Inode | Content |
| :--- | ---: | :--- |
| apple.dat | 103 | apple 999 |
| copy.dat | 103 | apple 999 |

Hard link က file အသစ်မဟုတ်ဘူး။ Name နှစ်ခုက file တစ်ခုတည်းကို ညွှန်းထားတာ။ `cp` နဲ့ copy လုပ်ရင်တော့ သီးခြား file identity ရတယ်။

## 3. Overwrite vs atomic replacement

အရင် example ကို `apple 100` အခြေအနေကနေ ပြန်စဉ်းစားမယ်။

```sh
printf 'apple 999\n' > temp.dat
mv temp.dat copy.dat
```

| Directory entry | Inode before | Inode after | Content after |
| :--- | ---: | ---: | :--- |
| apple.dat | 103 | 103 | apple 100 |
| copy.dat | 103 | 104 | apple 999 |
| temp.dat | 104 | — | — |

Inode 103 ရဲ့ link count က 2 ကနေ 1 ဖြစ်သွားတယ်။ Inode 104 က 1 ပဲကျန်တယ်။ Same filesystem ပေါ်မှာ rename လုပ်တဲ့ example ဖြစ်တယ်။

Java နဲ့တွေးရင် `b.value = 999` နဲ့ `b = new Box(999)` မတူသလိုပဲ။ ပထမတစ်ခုက object ကိုပြောင်းတာ၊ ဒုတိယတစ်ခုက reference ကိုပြောင်းတာ။

![Hard-link identity, in-place modification, and atomic replacement compared](diagrams/identity-links-replacement-v2.svg)

## 4. FILE pointer, FD and open file description

```c
FILE *a = fopen("apple.dat", "r");
FILE *b = fopen("apple.dat", "r");
```

![Two C streams use separate file descriptors and open descriptions while sharing one inode](diagrams/file-descriptor-stack-v2.svg)

**Application / C library (user space)**

| Variable | Stream | Associated FD |
| :--- | :--- | ---: |
| a | Stream A | 3 |
| b | Stream B | 4 |

**Process FD table (kernel)**

| FD (key) | Open file description (value) |
| ---: | :--- |
| 0 | Standard input |
| 1 | Standard output |
| 2 | Standard error |
| 3 | Open description A |
| 4 | Open description B |

**Open file descriptions**

| Field | A | B |
| :--- | ---: | ---: |
| Offset (initial) | 0 | 0 |
| Access mode | read-only | read-only |
| File identity | 103 | 103 |

File descriptor ဆိုတာ file content မဟုတ်ဘူး။ Process ရဲ့ FD table ထဲက index တစ်ခု။ Open file description က offset နဲ့ access status တို့ကို ထိန်းထားတယ်။ File တစ်ခုကို သီးခြား open နှစ်ခါလုပ်ရင် offset သီးခြားရှိနိုင်တယ်။ File data cache ကိုတော့ share လုပ်နိုင်တယ်။

```c
int fd = open("apple.dat", O_RDONLY);
char buf[3];
ssize_t n = read(fd, buf, sizeof buf);
close(fd);
```

Read အောင်မြင်ပြီး 3 bytes ရရင် `app` ကိုရမယ်၊ kernel offset က 0 ကနေ 3 ဖြစ်မယ်။ File content မပျောက်ဘူး။ `fread()` သုံးရင် stdio read-ahead ကြောင့် stream position နဲ့ kernel offset မတူနိုင်တာ သတိထား။

### Pointer aliasing

```c
FILE *a = fopen("apple.dat", "r");
FILE *b = a;
```

| Variable | Stream | FD |
| :--- | :--- | ---: |
| a | A | 3 |
| b | A | 3 |

`a = NULL` လုပ်တာက stream ကို မပိတ်ဘူး။ b နဲ့ ဆက်သုံးနိုင်တယ်။ `fclose(a)` လုပ်ရင်တော့ stream တစ်ခုတည်းကို ပိတ်လိုက်တာဖြစ်လို့ b လည်း invalid ဖြစ်မယ်။ Pointer နှစ်ခုစလုံးကို close မလုပ်ဘဲ ပျောက်သွားစေရင် resource leak ဖြစ်နိုင်တယ်။

## 5. Rename, unlink and open files

Process တစ်ခုက `app.log` ကို open ထားတယ်ဆိုပါစို့။

| State | Directory name | Inode | Link count | Open reference |
| :--- | :--- | ---: | ---: | ---: |
| Before rename | app.log | 103 | 1 | 1 |
| After rename | app.log.old | 103 | 1 | 1 |
| After unlink | none | 103 | 0 | 1 |
| After last close | none | reclaimable | 0 | 0 |

![Rename and unlink change names and link counts while an open file reference keeps data alive](diagrams/open-file-lifetime-v2.svg)

Filename ဖျက်လိုက်တာနဲ့ content ချက်ချင်း မပျောက်ဘူး။ Open reference ရှိနေသေးရင် process က ဆက်ဖတ်နိုင်တယ်။ 10 GB log ကို `rm` လုပ်ပြီး disk space မလွတ်သေးတာလည်း ဒီသဘောပဲ။ Log rotation မှာ process က old inode ကို ဆက်ရေးနေနိုင်လို့ new log file ကို reopen လုပ်ဖို့ လိုနိုင်တယ်။

## 6. C buffer vs OS page cache vs disk

```c
FILE *file = fopen("wal.log", "a");
fprintf(file, "apple 100\n");
fflush(file);
fsync(fileno(file));
fclose(file);
```

**Example record:** `apple 100\n` (10 bytes)

| Operation | C stdio buffer | Kernel page cache | Persistent storage |
| :--- | :--- | :--- | :--- |
| Before write | empty | old data | old data |
| fprintf | new record may be buffered | old data possible | old data possible |
| fflush succeeds | pending output drained | new record, possibly dirty | old data possible |
| fsync succeeds | empty | new record | new record synchronized* |
| fclose succeeds | stream released | cache may remain | synchronized record* |

*Illustrative buffered write; actual writeback timing varies. Durability depends on OS, filesystem and hardware guarantees. On macOS, stronger hardware flush requirements may involve `F_FULLFSYNC`.*

**Why buffering?** Byte တစ်ခုစီရေးတိုင်း storage I/O မလုပ်ရအောင် စုရေးနိုင်တယ်။ Trade-off က မသိမ်းရသေးတဲ့ data ပျောက်နိုင်တာ။

`fflush()` က C library ရဲ့ pending output ကို OS ဆီပို့တယ်။ `fsync()` က FD နဲ့ဆက်စပ်တဲ့ file data နဲ့ လိုအပ်တဲ့ metadata ကို persistent storage ဆီ synchronize လုပ်တယ်။ `fclose()` က stream ကို flush/close လုပ်ပေမဲ့ fsync အစားမထိုးနိုင်ဘူး။

Stream က buffer empty ဖြစ်သွားလို့ ပျောက်မသွားဘူး။ fclose မလုပ်မချင်း ဆက်သုံးနိုင်တယ်။

## 7. Why fsync the directory?

File content နဲ့ filename mapping က သီးခြား persist လုပ်ရနိုင်တဲ့ filesystem state တွေဖြစ်တယ်။ Section 1 ရဲ့ example အတိုင်း file inode #103 နဲ့ directory inode #100 ကို ခွဲစဉ်းစားပါ။ File fsync က #103 ရဲ့ file state ကို synchronize လုပ်ပြီး directory fsync က #100 ရဲ့ directory changes ကို synchronize လုပ်တာဖြစ်တယ်။

**Before rename** (temporary file already synchronized)

| Directory mapping | In-memory state | Persistent state |
| :--- | :--- | :--- |
| sstable_003.tmp | inode 103 | inode 103 |
| sstable_003.dat | absent | absent |

**After rename, before directory fsync** (one possible state)

| Directory mapping | In-memory state | Persistent state |
| :--- | :--- | :--- |
| sstable_003.tmp | absent | inode 103 |
| sstable_003.dat | inode 103 | absent |

**After successful directory fsync** (on a supporting filesystem)

| Directory mapping | In-memory state | Persistent state |
| :--- | :--- | :--- |
| sstable_003.tmp | absent | absent |
| sstable_003.dat | inode 103 | inode 103 |

Rename က inode ကိုပြောင်းတာမဟုတ်ဘူး။ Directory mapping ကို atomically ပြောင်းတာ။ Power failure ဖြစ်ရင် directory change မ persist ရသေးတဲ့ အခြေအနေမှာ final filename ပြန်မတွေ့နိုင်တာ ဖြစ်နိုင်တယ်။

```c
#include <stdbool.h>
#include <fcntl.h>
#include <unistd.h>

static bool sync_directory(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY);
    if (fd == -1) return false;
    int sync_result = fsync(fd);
    int close_result = close(fd);
    return sync_result == 0 && close_result == 0;
}
```

`open()` က stdio stream မဖန်တီးလို့ `fflush()` မလိုဘူး။ Directory fsync က directory အောက်က files အကုန် recursively sync လုပ်တာ မဟုတ်ဘူး။ Same-filesystem cross-directory rename အတွက် source နဲ့ destination directory နှစ်ခုလုံး synchronize လုပ်တာက conservative approach ဖြစ်တယ်။ Directory fsync support က platform ပေါ်မူတည်တယ်။

## 8. Apply the knowledge: SSTable flush

| Step | Operation | Why |
| ---: | :--- | :--- |
| 1 | Write temporary SSTable | Partial file ကို final name နဲ့ မပြသေးဖို့ |
| 2 | fflush + fsync + fclose | File content synchronize လုပ်ဖို့ |
| 3 | rename temporary to final | Complete file ကို atomically publish လုပ်ဖို့ |
| 4 | fsync parent directory | Final name ကို durable ဖြစ်စေဖို့ |
| 5 | Clear WAL | Recovery log မလိုတော့မှ ရှင်းဖို့ |

![Crash-safe SSTable publication orders file synchronization, rename, directory synchronization, and WAL clearing](diagrams/durable-flush-order-v2.svg)

Rename ပြီး WAL မရှင်းခင် crash ဖြစ်ရင် PUT records ကို replay လုပ်နိုင်တယ်။ ဒီ example က idempotent PUT, single writer နဲ့ correct recovery ordering ကို ယူဆထားတာ။ Production crash safety အပြည့်အစုံကို အာမမခံဘူး။

**Persist DATA → Publish NAME → Persist NAME → Clear WAL**

## 9. Five-minute active recall

| Question | Answer (ဖြေပြီးမှကြည့်) |
| :--- | :--- |
| Directory ကိုယ်တိုင် inode ရှိလား။ | ရှိတယ်။ Directory inode က name-to-inode mappings ပါတဲ့ directory data ကို ညွှန်းတယ်။ |
| 10 GB file rename လုပ်ရင် content ပြန်ရေးရလား။ | မလိုဘူး။ Same filesystem မှာ directory mapping ပြောင်းတာ။ |
| Hard link တစ်ခုကနေ overwrite လုပ်ရင် တခြား name က ဘာမြင်မလဲ။ | Same inode ရဲ့ updated content။ |
| Hard link ကို temp file နဲ့ replace လုပ်ရင်ရော။ | Replaced name က new inode ကိုညွှန်းမယ်။ |
| Open file ကို unlink လုပ်ရင် ဖတ်လို့ရသေးလား။ | ရတယ်၊ open reference ရှိနေသရွေ့။ |
| fflush နဲ့ fsync ဘာကွာလဲ။ | C buffer → kernel; kernel file state → storage synchronization။ |
| File fsync ပြီး rename လုပ်ရင် ဘာကျန်သေးလဲ။ | Parent directory synchronization။ |
| a နဲ့ b က same FILE pointer ဆို fclose(a) ပြီး b သုံးလို့ရလား။ | မရဘူး။ Stream ပိတ်ပြီးသား။ |

Review: Day 1, 3, 7, 14 မှာ အဖြေမကြည့်ဘဲ ပြန်ဖြေပါ။

**Name ≠ Identity ≠ Content**  
**Modify object ≠ Replace reference**  
**Atomicity ≠ Durability**
