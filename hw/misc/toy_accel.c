#include "qemu/osdep.h"
#include "hw/sysbus.h"
#include "hw/irq.h"
#include "exec/address-spaces.h"
#include "qemu/module.h"

#define TYPE_TOY_ACCEL "toy-accel"
OBJECT_DECLARE_SIMPLE_TYPE(ToyAccelState, TOY_ACCEL)

#define REG_BUF_ADDR   0x00
#define REG_LEN        0x08
#define REG_DOORBELL   0x10
#define REG_STATUS     0x18

struct ToyAccelState {
    SysBusDevice parent_obj;

    MemoryRegion mmio;
    qemu_irq irq;

    uint64_t buf_addr;
    uint64_t len;
    uint32_t status;
};

static void toy_exec(ToyAccelState *s)
{
    uint64_t i;
    uint64_t val;

    for (i = 0; i < s->len; i++) {
        cpu_physical_memory_read(s->buf_addr + i * 8, &val, sizeof(val));
        val *= 2;
        cpu_physical_memory_write(s->buf_addr + i * 8, &val, sizeof(val));
    }

    s->status = 1;
    qemu_irq_pulse(s->irq);
}

static void toy_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    ToyAccelState *s = opaque;

    switch (addr) {
    case REG_BUF_ADDR:
        s->buf_addr = val;
        break;
    case REG_LEN:
        s->len = val;
        break;
    case REG_DOORBELL:
        s->status = 0;
        toy_exec(s);
        break;
    default:
        break;
    }
}

static uint64_t toy_read(void *opaque, hwaddr addr, unsigned size)
{
    ToyAccelState *s = opaque;

    switch (addr) {
    case REG_STATUS:
        return s->status;
    case REG_BUF_ADDR:
        return s->buf_addr;
    case REG_LEN:
        return s->len;
    default:
        return 0;
    }
}

static const MemoryRegionOps toy_ops = {
    .read = toy_read,
    .write = toy_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static void toy_init(Object *obj)
{
    ToyAccelState *s = TOY_ACCEL(obj);

    memory_region_init_io(&s->mmio, obj, &toy_ops, s, TYPE_TOY_ACCEL, 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->mmio);
    sysbus_init_irq(SYS_BUS_DEVICE(obj), &s->irq);
}

static void toy_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    dc->desc = "Toy accelerator";
}

static const TypeInfo toy_info = {
    .name          = TYPE_TOY_ACCEL,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(ToyAccelState),
    .instance_init = toy_init,
    .class_init    = toy_class_init,
};

static void toy_register_types(void)
{
    type_register_static(&toy_info);
}

type_init(toy_register_types);