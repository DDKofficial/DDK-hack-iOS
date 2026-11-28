/*
 * The memory map of the MIX 4 (odin, SM8350 / lahaina), for HakiOS's UEFI.
 *
 * WHERE THE DDR LINES COME FROM: odin's own device tree, i.e. Xiaomi's kernel source for this
 * phone (MiCode/Xiaomi_Kernel_OpenSource, branch odin-r-oss, commit f8240609): the children of
 * &reserved_memory in arch/arm/boot/dts/vendor/qcom/lahaina.dtsi, read out 2026-11-10 and listed
 * in the porting workspace's odin-facts/FACTS.md. They are this phone's numbers, but they have
 * not been seen at run time yet: compare with `adb shell cat /proc/iomem` once the phone is up.
 *
 * What had to change from Mu-Silicium's venusPkg map (Xiaomi Mi 11, same SoC):
 *   - venus puts the DXE heap at 0x9B800000 + 0x03C00000. odin's modem reservation is
 *     0x8D000000 + 0x10000000, i.e. it ends at 0x9D000000, which is INSIDE that heap. The heap
 *     therefore moves to 0xA0000000 (the same fix haydn / K40 Pro needed). Everything from
 *     0x9F400000 to 0xA0000000 (sched heap, FV, FD, stacks, page tables, log buffer) stays where
 *     venus has it, because odin's tree reserves nothing there.
 *   - venus has one "PIL Reserved" 0x85200000 + 0x16600000 (ending at the heap). odin's PIL
 *     regions end at 0x8CF00000 (pil_spss_mem 0x8CE00000 + 0x100000), and the modem region is a
 *     separate reservation at 0x8D000000, so the two are split here.
 *   - venus's QTEE / TZApps entries are odin's single removed_region 0xD8800000 + 0x0A000000.
 *   - the splash framebuffer is 0xEA600000 + 0x02300000 on this phone (venus's is elsewhere), and
 *     its companion dfps_data_region is 0xEC900000 + 0x0100000.
 *   - HakiOS's own XNU Payload at 0xF0000000 + 0x04000000 (BootShim copies the XNUP container
 *     there) is listed, as on the other HakiOS platforms.
 *   - venus's second "DBI Dump" at 0xE1A00000 + 0x00F00000 falls inside odin's removed region, so
 *     it is gone; the 0xC5100000 one is kept as venus has it (odin's tree says nothing about it).
 *
 * The register regions below are SoC-level (same SoC as venus) and are kept as they are.
 *
 * docs/checks.md: a value nobody saw on the phone is a guess. This file is the best documented
 * guess available: it is the vendor's own device tree.
 */

#include <Library/MemoryMapLib.h>

STATIC
EFI_MEMORY_REGION_DESCRIPTOR
gMemoryDescriptor[] = {
  // Name, Address, Length, HobOption, ResourceType, ResourceAttribute, MemoryType, ArmAttribute

  // DDR Regions
  {"HYP",               0x80000000, 0x00600000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL AOP",           0x80600000, 0x00260000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"AOP CMD DB",        0x80860000, 0x00020000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"XBL Log Buffer",    0x80884000, 0x00010000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"SMEM",              0x80900000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"CPUCP FW",          0x80B00000, 0x00100000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, UNCACHED_UNBUFFERED_XN},
  {"CDSP Secure Heap",  0x80C00000, 0x04600000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"PIL Reserved",      0x85200000, 0x07D00000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Modem",             0x8D000000, 0x10000000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Sched Heap",        0x9F400000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region",         0x9F800000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FD Reserved",       0x9FC00000, 0x00100000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  /* the ABL puts the boot image at 0x10000000, below PcdSystemMemoryBase (0x80000000):
     UEFI maps it, but the XnuLoader's pre-jump cache clean walks every EfiBootServices* range -
     a dcache op on that page faults (external abort, FAR=0x10000000).  Keeping the region
     Reserved (type 0) keeps it mapped for our diagnostics and out of that walk. */
    {"Boot Image",        0x10000000, 0x02000000, HobOnlyNoCacheSetting, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"UEFI FD",           0x9FD00000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"SEC Heap",          0x9FF00000, 0x0008C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"MMU PageTables",    0x9FF8D000, 0x00003000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  /* The XnuLoader cleans sp +/- 0x2000 right before it jumps; with the stack top
     at 0x9FFD0000 that touches 0x9FFD0000-0x9FFF7000, which used to be a hole in
     this map (dc cvac -> translation fault, FAR=0x9FFD0000).  Extending the stack
     entry over the hole keeps those pages mapped as normal memory. */
  {"UEFI Stack",        0x9FF90000, 0x00067000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer",        0x9FFF7000, 0x00008000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"Info Blk",          0x9FFFF000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  /* 256 MB: the BDS pool runs dry at 60 MB, and the crash we chase is not this
     window (see build-stab1/stab2: shrinking it to 128 MB stops the boot before
     the loader ever runs). */
  {"DXE Heap",          0xA0000000, 0x08000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv,   WRITE_BACK_XN},
  {"DBI Dump",          0xC5100000, 0x01100000, NoHob,  MMAP_IO, INITIALIZED, Conv,   UNCACHED_UNBUFFERED_XN},
  {"HYP reserved",      0xD0000000, 0x00800000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"TrustedVM",         0xD0800000, 0x076F7000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"QRTR shbuf",        0xD7EF7000, 0x00009000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Glink chan0 shbuf", 0xD7F00000, 0x00080000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Glink chan1 shbuf", 0xD7F80000, 0x00080000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Removed (QTEE, TZApps)", 0xD8800000, 0x0A000000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Display Reserved",  0xEA600000, 0x02400000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"XNU Payload",       0xF0000000, 0x04000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},

  /* The other half of this phone's 8 GB: /proc/iomem on the running phone says
     "e2800000-27fffffff : System RAM", and odin's device tree reserves nothing above the
     4 GB line.  The XnuLoader picks the largest free block for the resident RAM disk
     (RESIDENT_RD_OFFSET 0x08000000 + RESIDENT_RD_RESERVE 0x30000000 must fit, and the real
     Darwin system image is 2.5 GB), so this one 6 GB conventional region is what makes
     `fastboot oem ramdisk` possible at all.  Without it the largest block is the 128 MB left
     of the DXE heap and oem ramdisk answers "no memory window". */
  {"High RAM",          0x100000000, 0x180000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv,  WRITE_BACK_XN},

  // Other Memory Regions
  {"IMEM Base",         0x14680000, 0x00040000, NoHob,  MMAP_IO, INITIALIZED, Conv,   NS_DEVICE},
  {"IMEM Cookie Base",  0x146BF000, 0x00001000, AddDev, MMAP_IO, INITIALIZED, Conv,   NS_DEVICE},

  // Register Regions
  {"IPC_ROUTER_TOP",    0x00400000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"SECURITY CONTROL",  0x00780000, 0x00007000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"QUP",               0x00800000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PRNG_CFG_PRNG",     0x010D0000, 0x00010000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_4_AHB",        0x01C00000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3B_AHB",       0x01C08000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3A_AHB",       0x01C10000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2B_AHB",       0x01C18000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2A_AHB",       0x01C20000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_1_AHB",        0x01C28000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_0_AHB",        0x01C30000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"CRYPTO0 CRYPTO",    0x01DC0000, 0x00040000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TCSR_TCSR_REGS",    0x01F00000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PERIPH_SS",         0x08800000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"USB",               0x0A600000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"AOSS",              0x0B000000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_WEST",         0x0F100000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_SOUTH",        0x0F500000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_NORTH",        0x0F900000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"SMMU",              0x15000000, 0x000D0000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"USB4",              0x15600000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"APSS_HM",           0x17800000, 0x00D99000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_4_AXI",        0x30000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3B_AXI",       0x32000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3A_AXI",       0x34000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2B_AXI",       0x38000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2A_AXI",       0x3C000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_1_AXI",        0x40000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_0_AXI",        0x60000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE}
};

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount
)
{
  // Pass Data
  *MemoryDescriptor      = gMemoryDescriptor;
  *MemoryDescriptorCount = ARRAY_SIZE (gMemoryDescriptor);
}
