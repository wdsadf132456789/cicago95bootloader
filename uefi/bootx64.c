/*
 * Minimal Chicago-95 UEFI loader.
 *
 * This is a freestanding PE32+ EFI application with no gnu-efi dependency.
 * The kernel ELF and boot modules are embedded into the application as binary
 * objects, so the loader does not depend on UEFI file-system protocols.  It
 * builds the shared boot_info_t ABI, installs identity/high-half page tables,
 * exits boot services, and jumps to the same kernel entry point as the BIOS
 * path.
 */

#include <stdint.h>
#include "boot/bootinfo.h"
#include "embedded_modules.h"

typedef unsigned long efi_uintn;
typedef uint64_t efi_status;

typedef struct {
    uint32_t data1;
    uint16_t data2;
    uint16_t data3;
    uint8_t data4[8];
} efi_guid_t;

static efi_guid_t gEfiConsoleControlProtocolGuid = {
    0xF42F7782U, 0x085E, 0x4F31,
    { 0x8A, 0x1A, 0xB6, 0x63, 0x49, 0xF2, 0x96, 0x0C }
};

/* ACPI configuration-table GUIDs published by the firmware. */
static efi_guid_t gEfiAcpi20TableGuid = {
    0x8868E871U, 0xE4F1, 0x11D3,
    { 0xBC, 0x22, 0x00, 0x80, 0xC7, 0x3C, 0x88, 0x81 }
};
static efi_guid_t gEfiAcpi10TableGuid = {
    0xEB9D2D30U, 0x2D88, 0x11D3,
    { 0x9A, 0x16, 0x00, 0x90, 0x27, 0x3F, 0xC1, 0x4D }
};

#define EFI_SUCCESS            0ULL
#define EFI_ERROR_MASK         0x8000000000000000ULL
#define EFI_LOAD_ERROR         (EFI_ERROR_MASK | 1ULL)
#define EFI_INVALID_PARAMETER  (EFI_ERROR_MASK | 2ULL)
#define EFI_BUFFER_TOO_SMALL   (EFI_ERROR_MASK | 5ULL)

#define EFI_ALLOCATE_ANY       0U
#define EFI_ALLOCATE_MAX       1U
#define EFI_ALLOCATE_ADDRESS   2U
#define EFI_LOADER_DATA        2U

#define E820_MAP_PHYS          0x8000ULL
#define BOOT_INFO_PAGES        3U      /* boot_info_t at 0x7000 + E820 at 0x8000..0x9808 */
#define KERNEL_RESERVE_BASE    0x200000ULL
#define KERNEL_RESERVE_SIZE    0x460000ULL
#define KERNEL_RESERVE_PAGES   ((KERNEL_RESERVE_SIZE + 4095ULL) / 4096ULL)
#define UEFI_LOAD_ADDR         0x700000ULL
#define UEFI_LOAD_STRIDE       0x2000ULL
#define UEFI_STACK_BASE        0x170000ULL
#define UEFI_STACK_TOP         0x180000ULL
/* kernel_main is entered with a jmp, not a call.  Leave RSP % 16 == 8 so the
 * compiler's SysV ABI assumptions (aligned SSE stack stores) remain valid.
 * Use the higher-half alias of UEFI_STACK_TOP: process page tables copy only
 * higher-half PML4 entries, so a low physical stack would disappear on the
 * first context switch. */
#define UEFI_STACK_VIRT_TOP    0xFFFFFFFF80180000ULL
#define UEFI_KERNEL_RSP        (UEFI_STACK_VIRT_TOP - 8ULL)
#define UEFI_PAGE_TABLE_PHYS   0x08000000ULL
#define UEFI_PAGE_TABLE_PAGES  6U
#define UEFI_MODULE_PAGES      2U

extern const uint8_t _binary_kernel_elf_start[];
extern const uint8_t _binary_kernel_elf_end[];

typedef struct {
    uint64_t signature;
    uint32_t revision;
    uint32_t header_size;
    uint32_t crc32;
    uint32_t reserved;
} efi_table_header_t;

typedef struct {
    efi_table_header_t header;
    uint16_t *firmware_vendor;
    uint32_t firmware_revision;
    uint32_t pad0;
    void *console_in_handle;
    void *con_in;
    void *console_out_handle;
    void *con_out;
    void *stderr_handle;
    void *stderr;
    void *runtime_services;
    void *boot_services;
    efi_uintn number_of_table_entries;
    void *configuration_table;
} efi_system_table_t;

typedef struct {
    efi_table_header_t header;
    void *raise_tpl;
    void *restore_tpl;
    efi_status (*allocate_pages)(uint32_t, uint32_t, efi_uintn, uint64_t *);
    efi_status (*free_pages)(uint64_t, efi_uintn);
    efi_status (*get_memory_map)(efi_uintn *, void *, efi_uintn *,
                                 efi_uintn *, uint32_t *);
    efi_status (*allocate_pool)(uint32_t, efi_uintn, void **);
    void (*free_pool)(void *);
    void *create_event;
    void *set_timer;
    void *wait_for_event;
    void *signal_event;
    void *close_event;
    void *check_event;
    void *install_protocol_interface;
    void *reinstall_protocol_interface;
    void *uninstall_protocol_interface;
    void *handle_protocol;
    void *reserved;
    void *register_protocol_notify;
    void *locate_handle;
    void *locate_device_path;
    void *install_configuration_table;
    void *load_image;
    void *start_image;
    void *exit;
    void *unload_image;
    efi_status (*exit_boot_services)(void *, efi_uintn);
    void *get_next_monotonic_count;
    void *stall;
    void *set_watchdog_timer;
    void *connect_controller;
    void *disconnect_controller;
    void *open_protocol;
    void *close_protocol;
    void *open_protocol_information;
    void *protocols_per_handle;
    void *locate_handle_buffer;
    efi_status (*locate_protocol)(efi_guid_t *, void *, void **);
} efi_boot_services_t;

typedef struct {
    void *reset;
    efi_status (*output_string)(void *, uint16_t *);
} efi_text_out_t;

typedef struct {
    uint32_t type;
    uint32_t pad;
    uint64_t physical_start;
    uint64_t virtual_start;
    uint64_t number_of_pages;
    uint64_t attribute;
} efi_memory_descriptor_t;

typedef struct {
    efi_guid_t vendor_guid;
    void *vendor_table;
} efi_configuration_table_t;

typedef struct {
    uint64_t base;
    uint64_t len;
    uint32_t type;
    uint32_t acpi_ext;
} __attribute__((packed)) efi_e820_entry_t;

typedef struct {
    uint8_t ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
} __attribute__((packed)) efi_elf64_ehdr_t;

typedef struct {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t align;
} __attribute__((packed)) efi_elf64_phdr_t;

_Static_assert(sizeof(efi_table_header_t) == 24, "UEFI table header ABI changed");
_Static_assert(sizeof(efi_system_table_t) == 120, "UEFI system table ABI changed");
_Static_assert(sizeof(efi_text_out_t) == 16, "UEFI text output ABI changed");
_Static_assert(sizeof(efi_memory_descriptor_t) == 40, "UEFI memory descriptor ABI changed");
_Static_assert(sizeof(efi_configuration_table_t) == 24, "UEFI configuration table ABI changed");
_Static_assert(sizeof(efi_e820_entry_t) == 24, "E820 entry ABI changed");

static void efi_memset(void *dst, uint8_t value, efi_uintn len) {
    uint8_t *p = (uint8_t *)dst;
    for (efi_uintn i = 0; i < len; i++) p[i] = value;
}

static void efi_memcpy(void *dst, const void *src, efi_uintn len) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (efi_uintn i = 0; i < len; i++) d[i] = s[i];
}

static void efi_puts(efi_text_out_t *con, const uint16_t *text) {
    if (con && con->output_string) con->output_string(con, (uint16_t *)text);
}

typedef struct {
    void *get_mode;
    efi_status (*set_mode)(void *, uint32_t);
    void *lock_std_in;
} efi_console_control_t;

/* OVMF may leave the firmware console in a graphics mode where the kernel's
 * VGA text console at 0xB8000 is not visible.  Ask Boot Services for text mode
 * while they are still available; ignore firmware that lacks the protocol. */
static void efi_request_text_mode(efi_boot_services_t *bs) {
    void *iface = 0;
    if (!bs->locate_protocol) return;
    if (bs->locate_protocol(&gEfiConsoleControlProtocolGuid, 0, &iface) != EFI_SUCCESS)
        return;
    if (!iface) return;

    efi_console_control_t *cc = (efi_console_control_t *)iface;
    if (cc->set_mode)
        (void)cc->set_mode(iface, 0);  /* EfiConsoleControlScreenText */
}

static uint64_t efi_rdtsc(void) {
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

static uint32_t efi_crc32(const uint8_t *data, efi_uintn len) {
    uint32_t crc = 0xFFFFFFFFU;
    for (efi_uintn i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320U & (uint32_t)(-(int32_t)(crc & 1)));
    }
    return ~crc;
}

static uint32_t cmd_append(char *dst, uint32_t pos, const char *src) {
    while (*src && pos + 1 < BOOT_CMDLINE_LEN) dst[pos++] = *src++;
    dst[pos] = 0;
    return pos;
}

static uint32_t cmd_append_u64(char *dst, uint32_t pos, uint64_t value) {
    char tmp[21];
    uint32_t n = 0;
    if (value == 0) {
        tmp[n++] = '0';
    } else {
        while (value && n < 20) {
            tmp[n++] = '0' + (uint32_t)(value % 10);
            value /= 10;
        }
    }
    for (uint32_t i = 0; i < n && pos + 1 < BOOT_CMDLINE_LEN; i++)
        dst[pos++] = tmp[n - 1 - i];
    dst[pos] = 0;
    return pos;
}

static uint32_t cmd_append_hex32(char *dst, uint32_t pos, uint32_t value) {
    static const char hex[] = "0123456789ABCDEF";
    char tmp[9];
    for (uint32_t i = 0; i < 8; i++)
        tmp[i] = hex[(value >> (28 - i * 4)) & 0xF];
    tmp[8] = 0;
    return cmd_append(dst, pos, tmp);
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4) << 32);
}

static int efi_guid_eq(const efi_guid_t *a, const efi_guid_t *b) {
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    for (efi_uintn i = 0; i < sizeof(*a); i++)
        if (pa[i] != pb[i]) return 0;
    return 1;
}

static int efi_rsdp_valid(const uint8_t *rsdp, efi_uintn available) {
    static const uint8_t sig[8] = { 'R', 'S', 'D', ' ', 'P', 'T', 'R', ' ' };
    efi_uintn i;
    uint8_t sum = 0;
    uint32_t length;

    if (available < 20) return 0;
    for (i = 0; i < sizeof(sig); i++)
        if (rsdp[i] != sig[i]) return 0;

    for (i = 0; i < 20; i++) sum = (uint8_t)(sum + rsdp[i]);
    if (sum) return 0;

    /* Revision 2+ adds the XSDT pointer and a longer, separately checksummed
     * record.  Only trust the extended fields when the full record is present. */
    if (rsdp[15] < 2) return 1;
    if (available < 36) return 0;
    length = read_le32(rsdp + 20);
    if (length < 36 || length > available) return 0;
    sum = 0;
    for (i = 0; i < length; i++) sum = (uint8_t)(sum + rsdp[i]);
    return sum == 0;
}

static uint64_t efi_find_rsdp(efi_system_table_t *st) {
    efi_configuration_table_t *tables;
    uint64_t fallback = 0;

    if (!st || !st->configuration_table) return 0;
    tables = (efi_configuration_table_t *)st->configuration_table;

    for (efi_uintn i = 0; i < st->number_of_table_entries; i++) {
        if (!tables[i].vendor_table) continue;
        if (efi_guid_eq(&tables[i].vendor_guid, &gEfiAcpi20TableGuid)) {
            if (efi_rsdp_valid((const uint8_t *)tables[i].vendor_table, 128))
                return (uint64_t)(unsigned long)tables[i].vendor_table;
            continue;
        }
        if (efi_guid_eq(&tables[i].vendor_guid, &gEfiAcpi10TableGuid)) {
            if (efi_rsdp_valid((const uint8_t *)tables[i].vendor_table, 20))
                fallback = (uint64_t)(unsigned long)tables[i].vendor_table;
        }
    }
    return fallback;
}

static int load_kernel_elf(const uint8_t *elf, uint64_t elf_size,
                           uint64_t *entry_out, uint32_t *crc_out) {
    if (elf_size < sizeof(efi_elf64_ehdr_t)) return -1;
    if (elf[0] != 0x7F || elf[1] != 'E' || elf[2] != 'L' || elf[3] != 'F') return -1;
    if (elf[4] != 2 || elf[5] != 1) return -1;

    efi_elf64_ehdr_t ehdr;
    efi_memcpy(&ehdr, elf, sizeof(ehdr));
    if (ehdr.type != 2 || ehdr.machine != 0x3E || ehdr.phnum == 0) return -1;
    if (ehdr.phentsize < sizeof(efi_elf64_phdr_t)) return -1;
    if (ehdr.phoff > elf_size) return -1;
    if ((uint64_t)ehdr.phnum > (elf_size - ehdr.phoff) / ehdr.phentsize)
        return -1;
    /* The loader switches to higher-half page tables before jumping. */
    if (ehdr.entry < 0xFFFFFFFF80000000ULL) return -1;

    for (uint16_t i = 0; i < ehdr.phnum; i++) {
        const uint8_t *raw = elf + ehdr.phoff + (uint64_t)i * ehdr.phentsize;
        efi_elf64_phdr_t phdr;
        efi_memcpy(&phdr, raw, sizeof(phdr));
        if (phdr.type != 1) continue;
        if (phdr.offset > elf_size || phdr.filesz > elf_size - phdr.offset)
            return -1;
        if (phdr.memsz < phdr.filesz) return -1;

        uint64_t destination = phdr.paddr;
        if (destination == 0) {
            destination = phdr.vaddr >= 0xFFFFFFFF80000000ULL
                ? phdr.vaddr - 0xFFFFFFFF80000000ULL
                : phdr.vaddr;
        }
        if (destination < KERNEL_RESERVE_BASE) return -1;
        if (phdr.memsz > 0x660000ULL - destination) return -1;

        efi_memcpy((void *)(unsigned long)destination, elf + phdr.offset,
                   (efi_uintn)phdr.filesz);
        if (phdr.memsz > phdr.filesz)
            efi_memset((void *)(unsigned long)(destination + phdr.filesz), 0,
                       (efi_uintn)(phdr.memsz - phdr.filesz));
    }

    *entry_out = ehdr.entry;
    *crc_out = efi_crc32(elf, elf_size < 512 ? elf_size : 512);
    return 0;
}

static uint32_t load_modules(efi_boot_services_t *bs, boot_info_t *bi) {
    uint32_t count = 0;

    for (uint32_t index = 0; index < EMBEDDED_MODULE_COUNT; index++) {
        const uint8_t *src = embedded_modules[index].start;
        uint64_t size = (uint64_t)(embedded_modules[index].end -
                                   embedded_modules[index].start);
        uint64_t address = UEFI_LOAD_ADDR + index * UEFI_LOAD_STRIDE;
        boot_module_t *desc;

        if (count >= BOOT_MODULE_MAX) break;
        if (size < 56 || size > UEFI_MODULE_PAGES * 4096ULL) continue;
        if (read_le32(src) != MODULE_IMAGE_MAGIC ||
            read_le32(src + 4) != MODULE_IMAGE_VERSION)
            continue;

        if (bs->allocate_pages(EFI_ALLOCATE_ADDRESS, EFI_LOADER_DATA,
                               UEFI_MODULE_PAGES, &address) != EFI_SUCCESS)
            continue;

        efi_memcpy((void *)(unsigned long)address, src, (efi_uintn)size);

        desc = &bi->modules[count];
        for (uint32_t i = 0; i < BOOT_MODULE_NAME_LEN - 1; i++) {
            desc->name[i] = (char)src[8 + i];
            if (!desc->name[i]) break;
        }
        desc->name[BOOT_MODULE_NAME_LEN - 1] = 0;
        desc->address = address;
        desc->size = size;
        desc->entry = read_le64(src + 40);
        desc->flags = read_le32(src + 48);
        desc->reserved = 0;
        count++;
    }

    return count;
}

typedef struct {
    uint64_t base;
    uint64_t len;
} efi_reserved_range_t;

static void e820_emit(efi_e820_entry_t *out, uint32_t *count,
                      uint64_t base, uint64_t len, uint32_t type) {
    if (!len || *count >= 256) return;
    out[*count].base = base;
    out[*count].len = len;
    out[*count].type = type;
    out[*count].acpi_ext = 0;
    (*count)++;
}

/* Firmware reports loader-owned memory as conventional RAM.  Clip those
 * ranges out of usable entries so the kernel PMM cannot hand them back to
 * drivers; a reserved entry appended later is not enough because PMM only
 * clears bits for type-1 entries. */
static void e820_emit_usable(efi_e820_entry_t *out, uint32_t *count,
                             uint64_t base, uint64_t len,
                             const efi_reserved_range_t *reserved,
                             uint32_t reserved_count) {
    uint64_t start = base;
    uint64_t end = base + len;

    for (uint32_t i = 0; i < reserved_count && start < end; i++) {
        uint64_t rstart = reserved[i].base;
        uint64_t rend = rstart + reserved[i].len;
        if (rend <= start || rstart >= end) continue;
        if (rstart > start)
            e820_emit(out, count, start, rstart - start, 1U);
        if (rend >= end) {
            start = end;
            break;
        }
        start = rend;
    }
    if (start < end)
        e820_emit(out, count, start, end - start, 1U);
}

static uint32_t build_e820_map(efi_boot_services_t *bs,
                               uint64_t page_tables_phys) {
    efi_uintn map_size = 0;
    efi_uintn map_key = 0;
    efi_uintn desc_size = 0;
    uint32_t desc_version = 0;
    void *map = 0;
    volatile uint32_t *hdr = (volatile uint32_t *)(unsigned long)E820_MAP_PHYS;
    efi_e820_entry_t *out =
        (efi_e820_entry_t *)(unsigned long)(E820_MAP_PHYS + E820_MAP_HDR_SIZE);
    uint32_t count = 0;
    const efi_reserved_range_t reserved[] = {
        { BOOT_INFO_ADDR, BOOT_INFO_PAGES * 4096ULL },
        { UEFI_STACK_BASE, UEFI_STACK_TOP - UEFI_STACK_BASE },
        { page_tables_phys, UEFI_PAGE_TABLE_PAGES * 4096ULL },
    };
    const uint32_t reserved_count =
        sizeof(reserved) / sizeof(reserved[0]);

    efi_status status = bs->get_memory_map(&map_size, 0, &map_key,
                                           &desc_size, &desc_version);
    if (status != EFI_BUFFER_TOO_SMALL && status != EFI_SUCCESS)
        return 0;
    map_size += 4096U;  /* allocating the buffer can grow the map */
    if (bs->allocate_pool(EFI_LOADER_DATA, map_size, &map) != EFI_SUCCESS)
        return 0;
    if (bs->get_memory_map(&map_size, map, &map_key, &desc_size,
                           &desc_version) != EFI_SUCCESS) {
        bs->free_pool(map);
        return 0;
    }
    if (desc_size == 0) desc_size = sizeof(efi_memory_descriptor_t);

    efi_memset((void *)(unsigned long)E820_MAP_PHYS, 0,
               E820_MAP_HDR_SIZE + 256 * sizeof(*out));
    for (efi_uintn offset = 0; offset + desc_size <= map_size && count < 256;
         offset += desc_size) {
        efi_memory_descriptor_t *entry =
            (efi_memory_descriptor_t *)((uint8_t *)map + offset);
        if (entry->number_of_pages == 0) continue;

        if (entry->type == 7)
            e820_emit_usable(out, &count, entry->physical_start,
                             entry->number_of_pages * 4096ULL,
                             reserved, reserved_count);
        else
            e820_emit(out, &count, entry->physical_start,
                      entry->number_of_pages * 4096ULL, 2U);
    }

    for (uint32_t i = 0; i < reserved_count; i++)
        e820_emit(out, &count, reserved[i].base, reserved[i].len, 2U);

    bs->free_pool(map);

    hdr[0] = E820_MAP_MAGIC;
    hdr[1] = count;
    return count;
}

/*
 * Return a map key for ExitBootServices.  The map buffer is deliberately left
 * allocated: freeing it would change the map and invalidate the key.
 */
static efi_uintn final_memory_map_key(efi_boot_services_t *bs) {
    efi_uintn map_size = 0;
    efi_uintn map_key = 0;
    efi_uintn desc_size = 0;
    uint32_t desc_version = 0;
    void *map = 0;

    efi_status status = bs->get_memory_map(&map_size, 0, &map_key,
                                           &desc_size, &desc_version);
    if (status != EFI_BUFFER_TOO_SMALL && status != EFI_SUCCESS)
        return 0;
    map_size += 4096U;
    if (bs->allocate_pool(EFI_LOADER_DATA, map_size, &map) != EFI_SUCCESS)
        return 0;
    if (bs->get_memory_map(&map_size, map, &map_key, &desc_size,
                           &desc_version) != EFI_SUCCESS)
        return 0;
    return map_key;
}

static void setup_page_tables(uint64_t pml4_phys) {
    uint64_t pdpt_phys = pml4_phys + 0x1000U;
    uint64_t pd_phys_base = pml4_phys + 0x2000U;
    uint64_t *pml4 = (uint64_t *)(unsigned long)pml4_phys;
    uint64_t *pdpt = (uint64_t *)(unsigned long)pdpt_phys;

    /* The pages come from AllocatePages so we never overwrite firmware page
     * tables that may live at fixed low addresses such as 0x90000. */
    efi_memset((void *)(unsigned long)pml4_phys, 0,
               UEFI_PAGE_TABLE_PAGES * 4096U);

    pml4[0] = pdpt_phys | 3U;     /* identity map low 4 GiB */
    pml4[511] = pdpt_phys | 3U;   /* higher-half map to the same memory */

    for (uint64_t i = 0; i < 4; i++) {
        uint64_t *pd = (uint64_t *)(unsigned long)(pd_phys_base + i * 4096);

        pdpt[i] = (pd_phys_base + i * 4096) | 3U;
        for (uint64_t j = 0; j < 512; j++)
            pd[j] = ((i << 30) | (j << 21)) | 0x183U;
    }

    /* A PDPT page has only 512 entries.  Use the two valid high-half slots,
     * 510 and 511, instead of writing past the page into the page directory.
     * Slot 510 aliases the same 0-1 GiB directory as identity slot 0, so the
     * kernel's 0xffffffff80200000 entry resolves to physical 0x200000. */
    pdpt[510] = pd_phys_base | 3U;
    pdpt[511] = (pd_phys_base + 4096U) | 3U;
}

efi_status efi_main(void *image_handle, void *system_table_ptr) {
    efi_system_table_t *system_table = (efi_system_table_t *)system_table_ptr;
    efi_boot_services_t *bs;
    efi_text_out_t *con;
    const uint8_t *elf;
    uint64_t elf_size;
    uint64_t kernel_entry = 0;
    uint32_t kernel_crc = 0;
    uint64_t kernel_phys = KERNEL_RESERVE_BASE;
    uint64_t boot_info_phys = BOOT_INFO_ADDR;
    uint64_t page_tables_phys = UEFI_PAGE_TABLE_PHYS;
    boot_info_t *bi;
    uint32_t module_count;
    uint32_t e820_count;
    efi_uintn map_key;
    uint64_t boot_ticks;
    uint64_t rsdp_addr;
    uint32_t pos = 0;

    (void)image_handle;
    if (!system_table) return EFI_INVALID_PARAMETER;
    bs = (efi_boot_services_t *)system_table->boot_services;
    con = (efi_text_out_t *)system_table->con_out;
    if (!bs) return EFI_INVALID_PARAMETER;

    boot_ticks = efi_rdtsc();
    rsdp_addr = efi_find_rsdp(system_table);
    efi_puts(con, u"Chicago-95 UEFI loader (embedded payload)\r\n");

    /* Reserve every physical range the kernel will occupy before asking
     * firmware for page-table pages, otherwise AllocatePages can hand us the
     * same memory and setup_page_tables() would zero the kernel image. */
    if (bs->allocate_pages(EFI_ALLOCATE_ADDRESS, EFI_LOADER_DATA,
                           KERNEL_RESERVE_PAGES,
                           &kernel_phys) != EFI_SUCCESS ||
        kernel_phys != KERNEL_RESERVE_BASE) {
        efi_puts(con, u"Cannot reserve kernel image pages\r\n");
        return EFI_LOAD_ERROR;
    }

    elf = _binary_kernel_elf_start;
    elf_size = (uint64_t)(_binary_kernel_elf_end - _binary_kernel_elf_start);
    if (load_kernel_elf(elf, elf_size, &kernel_entry, &kernel_crc) != 0) {
        efi_puts(con, u"Embedded kernel ELF is invalid\r\n");
        return EFI_LOAD_ERROR;
    }

    if (bs->allocate_pages(EFI_ALLOCATE_ADDRESS, EFI_LOADER_DATA,
                           BOOT_INFO_PAGES,
                           &boot_info_phys) != EFI_SUCCESS ||
        boot_info_phys != BOOT_INFO_ADDR) {
        efi_puts(con, u"Cannot reserve boot info and E820 pages\r\n");
        return EFI_LOAD_ERROR;
    }

    bi = (boot_info_t *)(unsigned long)boot_info_phys;
    efi_memset(bi, 0, sizeof(*bi));

    module_count = load_modules(bs, bi);

    /* Use a fixed high physical range that is above all boot payloads and
     * below the firmware-loaded application image. */
    if (bs->allocate_pages(EFI_ALLOCATE_ADDRESS, EFI_LOADER_DATA,
                           UEFI_PAGE_TABLE_PAGES,
                           &page_tables_phys) != EFI_SUCCESS ||
        page_tables_phys != UEFI_PAGE_TABLE_PHYS) {
        efi_puts(con, u"Cannot reserve UEFI page tables\r\n");
        return EFI_LOAD_ERROR;
    }
    e820_count = build_e820_map(bs, page_tables_phys);

    bi->magic = BOOT_INFO_MAGIC;
    bi->version = BOOT_INFO_VERSION;
    bi->flags = BOOT_FLAG_KERNEL_VALID | BOOT_FLAG_E820;
    if (module_count) bi->flags |= BOOT_FLAG_MODULES;
    if (rsdp_addr) bi->flags |= BOOT_FLAG_ACPI;
    bi->e820_addr = E820_MAP_PHYS;
    bi->e820_count = e820_count;
    bi->kernel_entry = kernel_entry;
    bi->kernel_crc = kernel_crc;
    bi->module_count = module_count;
    bi->module_list = (uint64_t)(unsigned long)&bi->modules;
    bi->rsdp_addr = rsdp_addr;
    bi->boot_ticks = efi_rdtsc() - boot_ticks;

    {
        const char id[] = "Chicago-95/UEFI v1.1";
        for (uint32_t i = 0; i < sizeof(id) - 1; i++) bi->boot_loader[i] = id[i];
    }

    pos = cmd_append(bi->kernel_cmdline, pos, "loader=Chicago95/UEFI");
    pos = cmd_append(bi->kernel_cmdline, pos, " modules=");
    pos = cmd_append_u64(bi->kernel_cmdline, pos, module_count);
    pos = cmd_append(bi->kernel_cmdline, pos, " crc=0x");
    pos = cmd_append_hex32(bi->kernel_cmdline, pos, kernel_crc);
    pos = cmd_append(bi->kernel_cmdline, pos, " ticks=");
    pos = cmd_append_u64(bi->kernel_cmdline, pos, bi->boot_ticks);
    pos = cmd_append(bi->kernel_cmdline, pos, " names=");
    for (uint32_t i = 0; i < module_count; i++) {
        if (i) pos = cmd_append(bi->kernel_cmdline, pos, ",");
        pos = cmd_append(bi->kernel_cmdline, pos, bi->modules[i].name);
    }

    efi_request_text_mode(bs);
    efi_puts(con, u"Starting Chicago-95 kernel...\r\n");
    /* No boot-service or protocol calls may happen between the final
     * GetMemoryMap and ExitBootServices or the map key becomes stale.  A
     * failed ExitBootServices can mean firmware changed the map, so fetch a
     * fresh key and retry a bounded number of times. */
    {
        efi_status status = EFI_LOAD_ERROR;
        for (uint32_t attempt = 0; attempt < 4; attempt++) {
            map_key = final_memory_map_key(bs);
            status = bs->exit_boot_services(image_handle, map_key);
            if (status == EFI_SUCCESS) break;
        }
        if (status != EFI_SUCCESS) {
            efi_puts(con, u"ExitBootServices failed\r\n");
            return status;
        }
    }

    setup_page_tables(page_tables_phys);

    __asm__ volatile(
        "cli\n"
        "mov %0, %%cr3\n"
        "mov %1, %%rsp\n"
        "xor %%rbp, %%rbp\n"
        "mov %2, %%rdi\n"
        "jmp *%3\n"
        :
        : "r"(page_tables_phys), "r"((uint64_t)UEFI_KERNEL_RSP),
          "r"((uint64_t)boot_info_phys), "r"(kernel_entry)
        : "rbp", "rdi", "memory"
    );

    return EFI_LOAD_ERROR;
}
