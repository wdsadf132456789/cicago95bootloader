#include "irq.h"
#include "kernel.h"

irq_handler_t irq_handlers[16] = {0};

/* Stage 2 enables the local APIC but masks LINT0/LINT1.  With the LAPIC left
 * enabled the 8259A's output is routed into the masked LINT0 pin, so PIC
 * interrupts pile up in IRR and never reach the CPU.  The kernel uses the
 * legacy PIC, so return the LAPIC to the disabled state before reprogramming
 * the 8259A. */
static void lapic_disable(void) {
    uint32_t lo, hi;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(0x1B));
    lo &= ~(1u << 11);   /* IA32_APIC_BASE.EN = 0 */
    lo &= ~(1u << 10);   /* IA32_APIC_BASE.X2APIC_EN = 0 */
    __asm__ volatile("wrmsr" : : "a"(lo), "d"(hi), "c"(0x1B));
}

void irq_init(void) {
    lapic_disable();

    outb(0x20, 0x11);
    io_wait();
    outb(0xA0, 0x11);
    io_wait();
    outb(0x21, 0x20);
    io_wait();
    outb(0xA1, 0x28);
    io_wait();
    outb(0x21, 0x04);
    io_wait();
    outb(0xA1, 0x02);
    io_wait();
    outb(0x21, 0x01);
    io_wait();
    outb(0xA1, 0x01);
    io_wait();
    /* Only IRQ0 (timer) and IRQ1 (keyboard) have kernel handlers.  Leave the
     * remaining lines masked so unhandled devices cannot raise spurious IRQs. */
    outb(0x21, 0xFC);
    io_wait();
    outb(0xA1, 0xFF);
    io_wait();
}

void irq_register_handler(int irq, irq_handler_t handler) {
    if (irq >= 0 && irq < 16) {
        irq_handlers[irq] = handler;
    }
}

void irq_unregister_handler(int irq) {
    if (irq >= 0 && irq < 16) {
        irq_handlers[irq] = 0;
    }
}

void irq_enable(int irq) {
    if (irq < 8) {
        outb(0x21, inb(0x21) & ~(1 << irq));
    } else {
        outb(0xA1, inb(0xA1) & ~(1 << (irq - 8)));
        outb(0x21, inb(0x21) & ~2);
    }
}

void irq_disable(int irq) {
    if (irq < 8) {
        outb(0x21, inb(0x21) | (1 << irq));
    } else {
        outb(0xA1, inb(0xA1) | (1 << (irq - 8)));
    }
}

void irq_send_eoi(int irq) {
    if (irq >= 8) {
        outb(0xA0, 0x20);
    }
    outb(0x20, 0x20);
}
