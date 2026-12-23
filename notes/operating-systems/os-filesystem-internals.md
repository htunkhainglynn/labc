# OS Filesystem Internals

ဒီ note ရဲ့ ရည်ရွယ်ချက်က file တစ်ခုကို `fprintf()` နဲ့ရေးလိုက်တဲ့အချိန်ကနေ persistent storage ပေါ် တကယ်ရောက်သွားတဲ့အထိ ဘာတွေဖြတ်သန်းရသလဲဆိုတာ mental model တစ်ခုတည်းနဲ့ ချိတ်ဆက်နားလည်ဖို့ ဖြစ်တယ်။

> **Conceptual model vs actual implementation**
>
> ဒီ note ထဲက diagrams တွေက Unix-like OS တစ်ခုကို ရိုးရှင်းအောင်ဖော်ပြထားတဲ့ conceptual models ဖြစ်တယ်။ Linux, macOS, BSD, Windows နဲ့ filesystem တစ်ခုချင်းစီမှာ data structures, caching policy နဲ့ durability guarantees တွေ ကွာနိုင်တယ်။ `inode` ဆိုတဲ့စကားလုံးက Unix terminology ဖြစ်ပြီး filesystem အားလုံးမှာ အတိအကျ ဒီ structure ရှိမယ်လို့ မယူဆရဘူး။

## Big picture: byte တစ်ခုရဲ့ ခရီးစဉ်

```mermaid
flowchart TD
    subgraph USER[User space]
        A["C program<br/>fprintf(file, apple 100)"] --> B["C standard I/O buffer<br/>inside FILE"]
    end

    subgraph KERNEL[Kernel space]
        C["File descriptor"] --> D["Open file description"]
        D --> E["Filesystem and page cache<br/>dirty pages"]
        E -->|writeback| F["Block I/O layer"]
    end

    B -->|"write() system call<br/>user/kernel boundary"| C
    F --> G["Storage device"]
    G --> H[(Persistent storage)]
```

အရေးကြီးဆုံးအချက်က **function တစ်ခု success ပြန်တာနဲ့ data က persistent storage ပေါ်ရောက်ပြီးသားလို့ အမြဲမဆိုနိုင်ဘူး** ဆိုတာပဲ။ Layer တစ်ခုချင်းစီမှာ success ရဲ့အဓိပ္ပာယ် မတူနိုင်တယ်။

---

## 1. Memory and storage layers

### User space vs kernel space

Application code နဲ့ C standard library အများစုက **user space** မှာ run တယ်။ User-space process က hardware သို့မဟုတ် filesystem metadata ကို တိုက်ရိုက်ပြင်ခွင့်မရှိဘူး။ File ကိုရေးဖို့ `write()` လို **system call** ကနေ kernel ကိုတောင်းရတယ်။

Kernel space က—

- process permissions စစ်တယ်
- file descriptor ကို kernel object နဲ့ချိတ်တယ်
- page cache နဲ့ filesystem metadata ကို စီမံတယ်
- storage driver ဆီ I/O request ပို့တယ်

ဒီ boundary ရှိတာက process တစ်ခုမှားယွင်းတာကြောင့် OS တစ်ခုလုံးနဲ့ အခြား process တွေရဲ့ data မပျက်စီးစေဖို့ protection ပေးတာဖြစ်တယ်။

### C standard I/O buffer

`FILE *` နဲ့သုံးတဲ့ `fprintf()`, `fwrite()`, `fscanf()` တွေက C standard I/O functions ဖြစ်တယ်။ `fprintf()` ခေါ်တိုင်း system call တစ်ခါလုပ်ရင် user/kernel transition cost များမယ်။ ဒါကြောင့် C library က bytes အသေးလေးတွေကို user-space buffer ထဲစုထားပြီး အစုလိုက်ရေးတယ်။

```mermaid
flowchart LR
    A["fprintf(a)"] --> D["User-space buffer<br/>abc..."]
    B["fprintf(b)"] --> D
    C["fprintf(c)"] --> D
    D --> E["write() system call"]
```

Buffering ရဲ့အကျိုးကျေးဇူးတွေက—

- system call အရေအတွက်လျော့တယ်
- sequential I/O ပိုကောင်းတယ်
- storage device က block-sized work လုပ်ရတာ လွယ်တယ်

ဒါပေမဲ့ crash ဖြစ်ချိန်မှာ buffer မပို့ရသေးတဲ့ data ပျောက်နိုင်တယ်။ Performance နဲ့ durability ကြား trade-off ရှိတာပါ။

### OS page cache

`write()` success ဖြစ်သွားရင်တောင် kernel က disk ကိုချက်ချင်းရေးချင်မှရေးမယ်။ Data ကို RAM ထဲက **page cache** မှာထားပြီး application ကိုမြန်မြန်ပြန်ခွင့်ပေးနိုင်တယ်။

Page cache ရှိရတဲ့အကြောင်းရင်းတွေက—

- repeated reads ကို storage မထိဘဲ RAM ကနေဖြေဖို့
- small writes တွေကိုစုဖို့
- I/O ordering နဲ့ scheduling ကို kernel က optimize လုပ်ဖို့
- process များစွာက file data ကို shared cache အဖြစ်သုံးဖို့

### Dirty pages and writeback

Page cache ထဲက memory page တစ်ခုက storage ပေါ်က version နဲ့မတူတော့ရင် **dirty page** လို့ခေါ်တယ်။ Kernel က background writeback နဲ့ dirty pages တွေကို နောက်မှ storage ပေါ်ရေးတယ်။

```mermaid
flowchart LR
    A["Clean page<br/>RAM = storage<br/>apple 100"]
    B["Dirty page<br/>RAM ≠ storage<br/>apple 999"] -->|background writeback| C[(Persistent storage)]
```

Writeback timing က OS policy, memory pressure, filesystem, mount options နဲ့ explicit synchronization calls တွေပေါ် မူတည်တယ်။

### Persistent storage

Persistent storage ဆိုတာ power ပျက်သွားပြီးနောက် data ကိုဆက်ထိန်းထားနိုင်တဲ့ SSD, HDD သို့မဟုတ် အခြား non-volatile media ကို ဆိုလိုတယ်။ ဒါပေမဲ့ storage device မှာလည်း controller cache ရှိနိုင်လို့ kernel က device ကို request ပို့ပြီးတာနဲ့ physical media ပေါ်တကယ်ရောက်ပြီလို့ အမြဲမယူဆရဘူး။

### `fflush()` vs `fsync()`

```c
#include <stdio.h>
#include <unistd.h>

FILE *file = fopen("notes.txt", "w");
fprintf(file, "important data\n");

fflush(file);          /* C buffer → kernel */
fsync(fileno(file));   /* kernel cache → storage durability request */

fclose(file);
```

`fileno()` နဲ့ `fsync()` က POSIX interfaces ဖြစ်ပြီး ISO C standard ထဲမပါဘူး။

| Operation | အဓိကတာဝန် | မအာမခံသေးတာ |
|---|---|---|
| `fflush(file)` | `FILE` ရဲ့ user-space output buffer ကို kernel ဆီပို့ | power failure အပြီး data ကျန်မယ်ဆိုတာ |
| `fsync(fd)` | file data နဲ့လိုအပ်တဲ့ metadata ကို durable storage ဆီ flush လုပ်ဖို့တောင်း | directory entry ကို filesystem/platform အားလုံးမှာ durable ဖြစ်စေမယ်ဆိုတာ |
| `fclose(file)` | stream buffer flush လုပ်ပြီး stream/resource ကိုပိတ် | crash durability အတွက် `fsync()` နဲ့တူမယ်ဆိုတာ |

`fflush()` က C library boundary ကိုကျော်စေတယ်။ `fsync()` က kernel/storage boundary ကို durability အတွက်ကျော်စေဖို့ တောင်းတယ်။ Boundary နှစ်ခုမတူဘူး။

### Power failure မှာ ဘာဖြစ်နိုင်သလဲ

```mermaid
flowchart LR
    A["C stdio buffer only"] --> A1["Data lost"]
    B["Kernel dirty page only"] --> B1["Data may be lost"]
    C["Device volatile cache only"] --> C1["Device-dependent"]
    D["Persistent media<br/>metadata incomplete"] --> D1["Content may exist<br/>but name may not"]
    E["File and required directory<br/>metadata synchronized"] --> E1["Expected durable state"]
```

Process crash တစ်ခုတည်းဖြစ်ရင် kernel နဲ့ page cache အသက်ရှင်နေသေးလို့ dirty data ကိုနောက်မှရေးနိုင်တယ်။ Power failure သို့မဟုတ် kernel crash ဖြစ်ရင် volatile RAM ထဲက data ပျောက်နိုင်တယ်။ ဒီနှစ်မျိုးကို မရောရဘူး။

### Terminal experiment: buffering ကိုမြင်ကြည့်ခြင်း

```c
/* buffer_demo.c */
#include <stdio.h>
#include <unistd.h>

int main(void) {
    FILE *file = fopen("buffered.txt", "w");
    fprintf(file, "not flushed yet\n");
    sleep(10);
    fflush(file);
    sleep(10);
    fclose(file);
}
```

Terminal နှစ်ခုနဲ့စမ်းမယ်—

```sh
cc buffer_demo.c -o buffer_demo
./buffer_demo
```

အခြား terminal မှာ—

```sh
watch -n 1 'ls -l buffered.txt; cat buffered.txt'
```

macOS မှာ `watch` မရှိရင် `while true; do ls -l buffered.txt; cat buffered.txt; sleep 1; done` သုံးနိုင်တယ်။ ဒီ experiment က stdio buffering ကိုပြတာဖြစ်ပြီး persistent durability ကိုသက်သေပြတာ မဟုတ်ဘူး။

---

## 2. File descriptors

### `FILE *`, file descriptor, open file description

ဒီသုံးခုဟာ layer မတူတဲ့ objects တွေဖြစ်တယ်။

```mermaid
flowchart LR
    subgraph USER[User space]
        A["FILE * stream<br/>C buffer<br/>error and EOF flags<br/>fd = 3"]
    end

    subgraph KERNEL[Kernel space]
        B["Per-process FD table<br/>entry 3"] --> C["Open file description<br/>current offset<br/>status flags"]
        C --> D["File object reference"]
    end

    A --> B
```

- **`FILE *` / stream** — C library abstraction; buffering နဲ့ parsing state ပါတယ်။
- **file descriptor (FD)** — process တစ်ခုရဲ့ descriptor table ထဲက small integer index ဖြစ်တယ်။
- **open file description** — kernel object; current file offset နဲ့ open status flags ကိုသိမ်းတယ်။

FD `3` က globally unique file identity မဟုတ်ဘူး။ Process တစ်ခုချင်းစီမှာ ကိုယ်ပိုင် FD table ရှိလို့ process A ရဲ့ FD 3 နဲ့ process B ရဲ့ FD 3 က မတူတဲ့ resources ကိုညွှန်းနိုင်တယ်။

### File offset

Open file description က current read/write position ကိုသိမ်းတယ်။ Read လုပ်ပြီးတိုင်း offset ရွေ့တယ်။ Offset share မshare က file ကိုဘယ်လိုဖွင့်ထားသလဲဆိုတာပေါ်မူတည်တယ်။

### Independent `fopen()` calls vs shared `FILE *`

```c
FILE *a = fopen("records.txt", "r");
FILE *b = fopen("records.txt", "r");
```

`a` နဲ့ `b` က independent streams ဖြစ်ပြီး ပုံမှန်အားဖြင့် independent open file descriptions နဲ့ offsets ရှိတယ်။ `a` ကဖတ်တာကြောင့် `b` ရဲ့ position မရွေ့ဘူး။

```mermaid
flowchart LR
    A["FILE *a"] --> B["FD 3"] --> C["Open description A<br/>offset 20"]
    D["FILE *b"] --> E["FD 4"] --> F["Open description B<br/>offset 0"]
    C --> G[(Same file)]
    F --> G
```

ဒါပေမဲ့—

```c
FILE *a = fopen("records.txt", "r");
FILE *b = a;
```

ဒီမှာ pointer value ကိုပဲ copy လုပ်တာ။ `FILE` object အသစ်မဖြစ်ဘူး။ `a` နဲ့ `b` က stream တစ်ခုတည်း၊ buffer တစ်ခုတည်းနဲ့ offset တစ်ခုတည်းကိုသုံးတယ်။ `fclose(a)` ခေါ်ပြီးနောက် `b` ကိုသုံးတာ undefined behavior ဖြစ်တယ်။

`dup()` နဲ့ duplicated FD တွေက FD numbers မတူပေမဲ့ open file description တစ်ခုတည်းကို share လို့ offset ကို share တယ်။ `open()` နှစ်ခါခေါ်တာနဲ့ မတူဘူး။

### Resource lifetime and descriptor leaks

Local variable lifetime က kernel resource lifetime နဲ့မတူဘူး။

```c
void leak(void) {
    FILE *file = fopen("records.txt", "r");
    if (file == NULL) return;

    /* forgot fclose(file) */
}
```

Function ပြီးရင် local pointer ပျောက်သွားပေမဲ့ stream/FD ကိုမပိတ်ထားရင် process က resource ကိုဆက်ကိုင်ထားတယ်။ Repeated leak ဖြစ်ရင် per-process FD limit ပြည့်ပြီး `fopen()`/`open()` fail နိုင်တယ်။

```sh
ulimit -n
lsof -p <PID>
```

Process exit ဖြစ်ရင် OS က descriptors တွေကိုပြန်ပိတ်ပေးတယ်။ ဒါပေမဲ့ long-running server တစ်ခုအတွက် “နောက်ဆုံး process exit မှာရှင်းမယ်” ဆိုတာ လုံလောက်တဲ့ resource management မဟုတ်ဘူး။

### `fopen()` vs `open()`

| C stdio | POSIX system interface |
|---|---|
| `fopen(path, "r")` | `open(path, O_RDONLY)` |
| returns `FILE *` | returns `int fd` |
| buffered I/O | raw descriptor I/O |
| `fprintf`, `fscanf`, `fread` | `write`, `read` |
| portable ISO C | Unix/POSIX-specific |

```c
#include <fcntl.h>
#include <unistd.h>

int fd = open("records.txt", O_RDONLY);
char buffer[64];
ssize_t count = read(fd, buffer, sizeof(buffer));
close(fd);
```

`fopen()` က နောက်ဆုံးမှာ OS file operations ကိုသုံးပေမဲ့ buffering နဲ့ formatted I/O လို conveniences ထပ်ပေးတယ်။

### `fclose()` vs `close()`

- `fclose(FILE *)` က C stream buffer ကို flush လုပ်ပြီး underlying descriptor ကိုပိတ်တယ်။
- `close(int fd)` က descriptor ကိုပိတ်တယ်; `FILE *` buffer အကြောင်းမသိဘူး။

`FILE *` ကပိုင်တဲ့ FD ကို `close(fileno(file))` နဲ့တိုက်ရိုက်ပိတ်ပြီး `FILE *` ကိုဆက်သုံးတာ stream state ကိုဖျက်နိုင်တယ်။ Owner abstraction နဲ့ပဲ resource ကိုပိတ်တာအကောင်းဆုံးဖြစ်တယ်။

### Terminal experiment: offsets နှစ်ခု

```c
/* offsets.c */
#include <stdio.h>

int main(void) {
    FILE *a = fopen("records.txt", "r");
    FILE *b = fopen("records.txt", "r");
    char word[32];

    fscanf(a, "%31s", word); printf("a: %s\n", word);
    fscanf(a, "%31s", word); printf("a: %s\n", word);
    fscanf(b, "%31s", word); printf("b: %s\n", word);

    fclose(a);
    fclose(b);
}
```

```sh
printf 'apple banana cherry\n' > records.txt
cc offsets.c -o offsets && ./offsets
```

Expected result က `a: apple`, `a: banana`, `b: apple` ဖြစ်တယ်။

---

## 3. Filesystem internals

### Directory entries: name က file မဟုတ်ဘူး

Unix-like conceptual model မှာ directory က **filename → inode number** mapping တွေသိမ်းထားတဲ့ special file တစ်ခုလို စဉ်းစားနိုင်တယ်။

```mermaid
flowchart LR
    subgraph DIR["Directory: /home/me/"]
        A["notes.txt"]
        B["report.txt"]
    end

    A --> C["inode 8124"]
    B --> D["inode 9001"]
```

Filename က directory ထဲမှာရှိတယ်။ File identity နဲ့ metadata က inode မှာရှိတယ်။ Content က data blocks/extents တွေမှာရှိတယ်။

### Inode number and file identity

Filesystem တစ်ခုအတွင်း inode number က file object ကိုညွှန်းတဲ့ identifier တစ်ခုဖြစ်တယ်။ Hard-link names နှစ်ခုက inode တစ်ခုတည်းကိုညွှန်းနိုင်တယ်။

```mermaid
flowchart LR
    A["draft.txt"] --> C["inode 8124"]
    B["final.txt"] --> C
    C --> D["Data blocks"]
```

Inode number တစ်ခုတည်းကို machine အားလုံးအတွက် global ID လို့မယူဆရဘူး။ Filesystem/device context နဲ့တွဲကြည့်ရတယ်။ File ဖျက်ပြီးနောက် inode number ကို နောက် file တစ်ခုအတွက် reuse လုပ်နိုင်တယ်။

### Inode metadata

Typical inode-like metadata မှာ—

- file type
- permissions နဲ့ owner/group
- size
- timestamps
- link count
- data blocks/extents ကိုရှာဖို့ pointers/mappings

တို့ပါနိုင်တယ်။ Filename ကို inode ထဲမှာအဓိက identity အဖြစ်မသိမ်းတာများတယ်; name က directory entry ရဲ့တာဝန်ဖြစ်တယ်။

### Data blocks

File content ကို storage blocks/extents တွေထဲသိမ်းတယ်။ File ကြီးတစ်ခုက blocks များစွာသုံးနိုင်ပြီး physical locations က ဆက်တိုက်ဖြစ်ချင်မှဖြစ်မယ်။ Filesystem က logical file offsets ကို storage locations နဲ့ map လုပ်ပေးတယ်။

```mermaid
flowchart LR
    A["Name<br/>notes.txt"] --> B["Identity and metadata<br/>inode 8124<br/>size = 12 KiB<br/>mode = 0644<br/>links = 1"]
    B --> C["Content<br/>blocks 40, 41, 90"]
```

### Naming, identity, content ကိုဘာကြောင့်ခွဲထားသလဲ

ခွဲထားခြင်းကြောင့်—

- file တစ်ခုကို names များစွာနဲ့ hard-link လုပ်နိုင်တယ်
- content မရွှေ့ဘဲ rename လုပ်နိုင်တယ်
- open process က pathname ပျောက်သွားပြီးနောက် object ကိုဆက်သုံးနိုင်တယ်
- permissions/metadata နဲ့ content allocation ကို သီးခြားစီစီမံနိုင်တယ်

Namespace operation တစ်ခုအတွက် file bytes အကုန် copy လုပ်စရာမလိုတော့ဘူး။

### Terminal experiment: inode ကိုကြည့်ခြင်း

```sh
printf 'hello\n' > original.txt
ln original.txt alias.txt
ls -li original.txt alias.txt
stat original.txt
```

`ls -li` မှာ inode number တူပြီး link count 2 ဖြစ်နေတာကို မြင်ရမယ်။ macOS နဲ့ Linux ရဲ့ `stat` output format ကွာနိုင်တယ်။

### Implementation caveat

ext4, XFS, APFS, NTFS စတဲ့ filesystems တွေက internals တကယ်မတူကြဘူး။ Copy-on-write trees, MFT records, extents, snapshots, checksums စတာတွေရှိနိုင်တယ်။ ဒါပေမဲ့ **namespace → identity/metadata → content** ဆိုတဲ့ ခွဲစဉ်းစားပုံက operations တွေကိုနားလည်ဖို့ အသုံးဝင်တဲ့ mental model ဖြစ်တယ်။

---

## 4. Filesystem operations

### Hard links vs independent copies

```sh
printf 'version 1\n' > a.txt
ln a.txt hardlink.txt
cp a.txt copy.txt
ls -li a.txt hardlink.txt copy.txt
```

```mermaid
flowchart LR
    A["a.txt"] --> C["Same inode"]
    B["hardlink.txt"] --> C
    C --> D["Shared content"]

    E["copy.txt"] --> F["Different inode"] --> G["Independent content"]
```

`a.txt` ကို in-place ပြင်ရင် `hardlink.txt` မှာပါမြင်ရတယ်။ `copy.txt` က independent file ဖြစ်လို့မပြောင်းဘူး။ Hard links က ပုံမှန်အားဖြင့် filesystem boundaries ကိုမကျော်နိုင်ဘူး။ Directory hard links ကိုလည်း cycle problems ကြောင့် ပုံမှန် user operations မှာကန့်သတ်ထားတယ်။

### Modifying content vs replacing a reference

ဒီ operations နှစ်မျိုးက အဓိပ္ပာယ်မတူဘူး—

1. **Modify content in place** — directory entry က inode အဟောင်းကိုပဲညွှန်းနေပြီး blocks/content ပြောင်းတယ်။
2. **Replace reference** — file အသစ်တည်ဆောက်ပြီး directory entry ကို inode အသစ်ဆီပြောင်းတယ်။

Text editor တချို့က original file ကို in-place မရေးဘဲ temporary file ရေး၊ ပြီးမှ rename နဲ့ replace လုပ်တယ်။ ဒါကြောင့် hard links, permissions, extended attributes စတာတွေရဲ့ behavior က editor ပေါ်မူတည်ပြီး ကွာနိုင်တယ်။

### `rename()` and atomic replacement

Filesystem တစ်ခုတည်းအတွင်း `rename("temp", "target")` က pathname change ကို atomic အဖြစ်ပေးတတ်တယ်။ Observer တစ်ယောက်က old target သို့မဟုတ် new target ကိုမြင်မယ်; half-renamed name ကိုမမြင်သင့်ဘူး။ Existing `target` ကို replace လုပ်နိုင်တဲ့ semantics က platform ပေါ်မူတည်ပြီး details ကွာနိုင်တယ်။

```mermaid
flowchart LR
    subgraph BEFORE[Before rename]
        A["target"] --> B["Old inode"]
        C["temp"] --> D["New inode"]
    end

    subgraph AFTER[After rename]
        E["target"] --> F["New inode"]
        G["Open FD, if any"] -.-> H["Old inode may remain alive"]
    end

    D -->|"rename publishes new inode"| F
```

**Atomic** ဆိုတာ crash ပြီးနောက် durable ဖြစ်ပြီလို့ မဆိုလိုဘူး။ Live namespace observation နဲ့ persistence guarantee မတူဘူး။

### Renaming across directories

Same filesystem ထဲက directories နှစ်ခုကြား rename ကို filesystem က atomic namespace operation အဖြစ်ပေးနိုင်တယ်။ Crash durability အတွက် source parent နဲ့ destination parent နှစ်ခုလုံးရဲ့ metadata changes ကို sync လုပ်ဖို့လိုနိုင်တယ်။

Filesystem မတူတဲ့ mount points ကြား `rename()` က ပုံမှန်အားဖြင့် `EXDEV` နဲ့ fail တယ်။ Cross-filesystem “move” command တစ်ခုက copy + delete လုပ်ပေးနိုင်ပြီး atomic rename မဟုတ်တော့ဘူး။

### `unlink()` and reference counting

`unlink("notes.txt")` က file bytes ကိုချက်ချင်းဖျက်တယ်လို့မယူဆသင့်ဘူး။ အဓိကက directory entry/name ကိုဖယ်တာဖြစ်တယ်။ Inode ကိုညွှန်းနေတဲ့ hard-link count နဲ့ open references မရှိတော့မှ storage ကိုပြန်လွှတ်နိုင်တယ်။

```mermaid
flowchart TD
    subgraph BEFORE[Before unlink]
        A["Directory name"] --> B["inode<br/>link count = 1"]
        C["Open FD"] --> B
    end

    subgraph UNLINKED[After unlink]
        D["Open FD"] --> E["inode<br/>link count = 0"]
    end

    subgraph CLOSED[After close]
        F["No remaining references"] --> G["Storage can be reclaimed"]
    end

    B -->|unlink removes name| E
    E -->|close releases final reference| F
```

### Reading after rename or deletion

Process က file ကိုဖွင့်ပြီးသားဆိုရင် FD/open file description က file object ကိုညွှန်းနေတယ်။ Pathname ကို rename သို့ unlink လုပ်လည်း existing FD ကနေဆက်ဖတ်နိုင်တယ်။ Pathname အသစ်နဲ့ `open()` ထပ်ခေါ်တာကတော့ namespace ရဲ့လက်ရှိ state ပေါ်မူတည်တယ်။

```c
#include <stdio.h>

int main(void) {
    FILE *file = fopen("temporary.txt", "r");
    remove("temporary.txt");

    char line[128];
    fgets(line, sizeof(line), file);
    printf("still readable: %s", line);

    fclose(file);
}
```

ဒီ behavior က Unix-like systems အတွက် common ဖြစ်တယ်။ Windows မှာ sharing modes နဲ့ open handles ကြောင့် deletion/rename rules ကွာနိုင်တယ်။

### Open deleted file က disk space ကိုဘာကြောင့်ကိုင်ထားနိုင်သလဲ

Directory entry ပျောက်ပေမဲ့ process ရဲ့ open FD က inode/content ကို reference လုပ်ထားသေးတယ်။ Link count 0 ဖြစ်ပေမဲ့ open reference ရှိနေသရွေ့ blocks ကို reclaim မလုပ်နိုင်သေးဘူး။

```sh
lsof +L1
```

Unix-like systems မှာ deleted ဖြစ်ပြီး open နေသေးတဲ့ files ကိုရှာဖို့ ဒီ command ကအသုံးဝင်တယ်။ Large log တစ်ခုကိုဖျက်ပြီး disk space မပြန်လာရင် process ကဆက်ဖွင့်ထားသလားစစ်ရမယ်။

### Log rotation ဘယ်လိုအလုပ်လုပ်သလဲ

Common pattern တစ်ခုက—

1. `app.log` ကို `app.log.1` အဖြစ် rename လုပ်တယ်။
2. Application ကို log file အသစ်ပြန်ဖွင့်ဖို့ signal/config reload ပေးတယ်။
3. Application က old FD ကိုပိတ်ပြီး `app.log` အသစ်ကိုဖွင့်တယ်။
4. Old rotated log ကို compress/delete လုပ်တယ်။

Application က reopen မလုပ်သေးရင် `app.log.1` ကို rename ထားပေမဲ့ old open file description ဆီဆက်ရေးနေနိုင်တယ်။ Filename ကိုရေးတာမဟုတ်ဘဲ open file object ကိုရေးနေတာဖြစ်လို့ပါ။

`copytruncate` လို strategy က content ကို copy လုပ်ပြီး original ကို truncate လုပ်တယ်။ Reopen support မလိုပေမဲ့ copy နဲ့ truncate ကြား writes ပျောက်နိုင်တဲ့ race ရှိတယ်။

---

## 5. Filesystem durability

### Atomicity vs durability

- **Atomicity** — operation ကို observers က all-or-nothing state အဖြစ်မြင်ရမလား။
- **Durability** — success ပြန်ပြီးနောက် crash/power loss ဖြစ်လည်း result ကျန်မလား။

Operation တစ်ခု atomic ဖြစ်ပေမဲ့ durable မဖြစ်နိုင်သေးတယ်။ `rename()` က live system မှာ atomic ဖြစ်နိုင်ပေမဲ့ directory metadata မsync ရသေးရင် crash ပြီးနောက် namespace update ပျောက်နိုင်တယ်။

### File `fsync()` vs directory `fsync()`

File ကို `fsync()` လုပ်တာက file content နဲ့ဆိုင်တဲ့ metadata ကို sync လုပ်ဖို့တောင်းတယ်။ ဒါပေမဲ့ filename တစ်ခုအသစ်ပေါ်လာတာ၊ ဖျက်တာ၊ rename လုပ်တာတွေက **directory metadata** changes ဖြစ်တယ်။ ဒီ namespace change ကို durable ဖြစ်စေဖို့ parent directory FD ကိုဖွင့်ပြီး `fsync()` လုပ်ဖို့လိုနိုင်တယ်။

```mermaid
flowchart LR
    A["fsync(file)"] --> B["Bytes and content durability request"]
    C["fsync(parent directory)"] --> D["Name → file mapping durability request"]
```

### Durable atomic replacement pattern

Same directory ထဲမှာ temporary file သုံးတဲ့ common pattern က—

```mermaid
flowchart TD
    A["1. Create target.tmp<br/>in the same directory"] --> B["2. Write complete new content"]
    B --> C["3. fflush target.tmp"]
    C --> D["4. fsync temporary file FD"]
    D --> E["5. Close temporary file"]
    E --> F["6. rename target.tmp → target"]
    F --> G["7. fsync parent directory"]
```

Same directory ကိုသုံးတာက cross-filesystem failure ရှောင်ပြီး rename atomicity ရဖို့ဖြစ်တယ်။ Error တစ်ခုချင်းစီကို စစ်ရမယ်; “happy path” sequence တစ်ခုတည်းနဲ့ durability မပြီးဘူး။

```c
/* POSIX-oriented sketch: error handling abbreviated for study. */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

FILE *tmp = fopen("state.tmp", "w");
fprintf(tmp, "new state\n");
fflush(tmp);
fsync(fileno(tmp));
fclose(tmp);

rename("state.tmp", "state");

int dirfd = open(".", O_RDONLY);
fsync(dirfd);
close(dirfd);
```

ဒါက conceptual sketch ဖြစ်ပြီး production code မှာ return values, cleanup, permissions, ownership, temporary-name collisions နဲ့ platform-specific directory opening flags တွေကို စီမံရမယ်။

### Rename က parent directory sync ဘာကြောင့်လိုသလဲ

`rename()` က content bytes ကိုမပြောင်းဘဲ directory entry mapping ကိုပြောင်းတာဖြစ်တယ်။ File data durable ဖြစ်နေတောင် `target → new inode` ဆိုတဲ့ mapping က dirty directory metadata အနေနဲ့ RAM ထဲပဲရှိနေရင် power failure နောက်ပိုင်း old name, old target သို့မဟုတ် filesystem-recovered state တစ်ခုကိုမြင်နိုင်တယ်။

Source နဲ့ destination directories မတူရင် directory နှစ်ခုလုံးရဲ့ namespace ပြောင်းတာဖြစ်လို့ crash durability အတွက် နှစ်ခုလုံးကို sync လုပ်ရနိုင်တယ်။ Exact requirement က OS/filesystem contract ကိုစစ်ရမယ်။

### Crash timeline

```mermaid
flowchart LR
    A["Write temporary file<br/>may still be partial"] --> B["fsync temporary file<br/>content becomes durable"]
    B --> C["rename<br/>live namespace switches atomically"]
    C --> D["fsync directory<br/>replacement becomes durable"]
```

| Crash point | Possible observation after restart |
|---|---|
| temp write မပြီးခင် | old target remains; partial temp may exist |
| temp `fsync` မတိုင်ခင် | temp content may be missing/partial |
| temp `fsync` ပြီး၊ rename မတိုင်ခင် | old target remains; complete temp may remain |
| rename ပြီး၊ directory `fsync` မတိုင်ခင် | live rename happened, but crash persistence may be uncertain |
| directory `fsync` ပြီး | expected replacement should satisfy the platform's durability contract |

### Practical example: log and immutable data files

Database-style software တစ်ခုက log record ရေးပြီး data file အသစ်တည်ဆောက်တဲ့အခါ ordering ကအရေးကြီးတယ်။ ဥပမာ—

1. log ကို durable လုပ်
2. data file ကို complete ရေးပြီး durable လုပ်
3. atomic rename နဲ့ publish လုပ်
4. parent directory ကို sync လုပ်
5. obsolete log ကိုရှင်း

ဒီမှာ LSM-tree က example တစ်ခုပဲဖြစ်တယ်။ တူညီတဲ့ reasoning ကို text editor safe-save, package manager, configuration replacement နဲ့ checkpoint files တွေမှာလည်းသုံးတယ်။

### Platform-dependent guarantees

Durability code ရေးတဲ့အခါ အောက်ကအချက်တွေကို documentation နဲ့စစ်ရမယ်—

- OS ရဲ့ `fsync()` contract
- filesystem type နဲ့ mount options
- journaling သို့မဟုတ် copy-on-write behavior
- storage device write cache နဲ့ flush support
- directory `fsync()` support
- network filesystem semantics
- virtualization/cloud storage layer

POSIX `rename()` atomicity statement တစ်ခုတည်းနဲ့ power-loss durability အားလုံးကို မကောက်ချက်ချရဘူး။ macOS မှာ stronger device flush အတွက် `F_FULLFSYNC`, Windows မှာ `FlushFileBuffers()` လို platform-specific interfaces ရှိတယ်။ အသုံးပြုမယ့် platform ရဲ့ official contract ကိုအခြေခံရမယ်။

---

## One coherent mental model

File operation တစ်ခုကို debug သို့ design လုပ်တိုင်း ဒီမေးခွန်းငါးခုမေးပါ—

1. **Bytes ဘယ် layer မှာရှိသေးလဲ?** C buffer, page cache, device cache, persistent media?
2. **ဘယ် object ကိုကိုင်ထားတာလဲ?** `FILE *`, FD, open file description, inode-like object?
3. **Name နဲ့ identity တူသလား?** Directory entry ပြောင်းတာလား၊ file content ပြောင်းတာလား?
4. **လိုချင်တာ atomicity လား durability လား?** နှစ်ခုလုံးဆိုရင် ဘယ် ordering လိုသလဲ?
5. **Crash ဖြစ်နိုင်တဲ့ boundary ဘယ်မှာလဲ?** Error တစ်ခုဖြစ်ရင် old state ကိုထိန်းထားနိုင်လား?

```mermaid
flowchart TD
    A["API call"] -->|library boundary| B["User-space buffering"]
    B -->|system-call boundary| C["Kernel object and page cache"]
    C -->|filesystem boundary| D["Filesystem namespace,<br/>metadata, and content"]
    D -->|device boundary| E["Storage durability"]
```

---

## Active recall

### Questions

1. `fprintf()` success ဖြစ်တာနဲ့ power failure အပြီး data ကျန်မယ်လို့ ဘာကြောင့်မပြောနိုင်သလဲ?
2. `fflush()` နဲ့ `fsync()` က ဘယ် boundaries နှစ်ခုကိုဖြတ်သလဲ?
3. Process crash နဲ့ power failure ဘာကွာသလဲ?
4. FD number `3` က file identity လား?
5. `fopen()` နှစ်ခါခေါ်ထားတဲ့ streams နှစ်ခုက offset share လုပ်သလား?
6. `FILE *b = a` လုပ်ရင် file object copy ဖြစ်သလား?
7. Function return ဖြစ်ပြီး local `FILE *` ပျောက်တာနဲ့ FD ဘာကြောင့်ပိတ်မသွားသလဲ?
8. Directory entry, inode နဲ့ data blocks ရဲ့တာဝန်တွေကဘာတွေလဲ?
9. Hard link နဲ့ `cp` လုပ်ထားတဲ့ copy ဘာကွာသလဲ?
10. Open file ကို `unlink()` လုပ်ပြီးနောက် process ကဘာကြောင့်ဆက်ဖတ်နိုင်သလဲ?
11. Deleted large log file က disk space ကိုဘာကြောင့်ဆက်သုံးနေနိုင်သလဲ?
12. `rename()` atomic ဖြစ်တာနဲ့ durable ဖြစ်တာ ဘာကွာသလဲ?
13. File ကို `fsync()` လုပ်ပြီးရင် parent directory ကိုဘာကြောင့် sync လုပ်ရနိုင်သလဲ?
14. Cross-filesystem rename ကဘာကြောင့် simple atomic rename မဖြစ်နိုင်သလဲ?
15. Safe replacement မှာ temp file ကို target နဲ့ same directory ထဲထားတာ ဘာအကျိုးရှိသလဲ?

### Answers

1. Data က C buffer, kernel page cache သို့မဟုတ် volatile device cache ထဲမှာပဲရှိနိုင်လို့ဖြစ်တယ်။
2. `fflush()` က C stdio buffer → kernel; `fsync()` က kernel dirty state → durable storage request boundary ကိုဖြတ်တယ်။
3. Process crash မှာ kernel/page cache အသက်ရှင်နိုင်တယ်။ Power failure မှာ volatile RAM နဲ့ caches ပျောက်နိုင်တယ်။
4. မဟုတ်ဘူး။ FD က per-process descriptor table index ပဲဖြစ်တယ်။
5. Independent `fopen()` calls က ပုံမှန်အားဖြင့် independent open file descriptions နဲ့ offsets ရှိတယ်။
6. မဖြစ်ဘူး။ Pointer ကိုပဲ copy လုပ်တာဖြစ်ပြီး stream တစ်ခုတည်းကို share လုပ်တယ်။
7. Pointer variable lifetime နဲ့ kernel resource lifetime မတူလို့ဖြစ်တယ်။ `fclose()`/`close()` သို့မဟုတ် process exit လိုတယ်။
8. Directory entry က name mapping, inode-like object က identity/metadata, data blocks က content ကိုကိုင်တယ်။
9. Hard link က inode/content တစ်ခုတည်းကို share တယ်။ `cp` က independent inode/content အသစ်ဖန်တီးတယ်။
10. Open FD က file object ကို reference ဆက်ကိုင်ထားလို့ဖြစ်တယ်။ `unlink()` က pathname reference ကိုဖယ်တာဖြစ်တယ်။
11. Link count 0 ဖြစ်ပေမဲ့ open reference ရှိနေသရွေ့ blocks ကို reclaim မလုပ်နိုင်သေးလို့ဖြစ်တယ်။
12. Atomicity က observers မြင်တဲ့ all-or-nothing transition; durability က crash ပြီးနောက် result ကျန်ခြင်းဖြစ်တယ်။
13. Filename → file mapping က directory metadata ဖြစ်ပြီး file `fsync()` တစ်ခုတည်းနဲ့ namespace change durable ဖြစ်မယ်လို့ မအာမခံနိုင်လို့ဖြစ်တယ်။
14. Filesystems နှစ်ခုက namespace နဲ့ metadata managers မတူလို့ single metadata transaction တစ်ခုအဖြစ် rename မလုပ်နိုင်တာများတယ်။
15. Same-filesystem atomic rename ရစေပြီး cross-device `EXDEV` failure ကိုရှောင်နိုင်တယ်။

---

## Quick review card

```text
fprintf  → C buffer
fflush   → kernel
write    → page cache may become dirty
fsync    → request file durability
rename   → atomic namespace switch, not automatically crash-durable
fsync(dir) → request durability of name mapping

FILE * → C stream
FD     → per-process integer handle
Open file description → offset + flags + file reference
Directory entry → name → inode-like identity
Inode-like object → metadata → data blocks

unlink removes a name.
close releases an open reference.
Storage is reclaimed only when the relevant references are gone.
```
