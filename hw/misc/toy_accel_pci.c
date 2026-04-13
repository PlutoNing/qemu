#include "qemu/osdep.h"
#include "hw/pci/pci_device.h"
#include "hw/irq.h"
#include "exec/address-spaces.h"
#include "qemu/module.h"

#define TYPE_TOY_ACCEL_PCI "toy-accel-pci"
OBJECT_DECLARE_SIMPLE_TYPE(ToyAccelPCIState, TOY_ACCEL_PCI)

#define TOY_MMIO_SIZE   0x1000

#define REG_BUF_ADDR    0x00
#define REG_LEN         0x08
#define REG_DOORBELL    0x10
#define REG_STATUS      0x18

struct ToyAccelPCIState {
    PCIDevice parent_obj;
    MemoryRegion mmio;
    uint64_t buf_addr;
    uint64_t len;
    uint32_t status;
};

static void toy_exec(ToyAccelPCIState *s)
{
    uint64_t i, val;

    for (i = 0; i < s->len; i++) {
        cpu_physical_memory_read(s->buf_addr + i * 8, &val, sizeof(val));
        val *= 2;
        cpu_physical_memory_write(s->buf_addr + i * 8, &val, sizeof(val));
    }

    s->status = 1;
}

static uint64_t toy_mmio_read(void *opaque, hwaddr addr, unsigned size)
{
    ToyAccelPCIState *s = opaque;

    switch (addr) {
    case REG_BUF_ADDR:
        return s->buf_addr;
    case REG_LEN:
        return s->len;
    case REG_STATUS:
        return s->status;
    default:
        return 0;
    }
}

static void toy_mmio_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    ToyAccelPCIState *s = opaque;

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

static const MemoryRegionOps toy_mmio_ops = {
    .read = toy_mmio_read,
    .write = toy_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

static void toy_accel_pci_realize(PCIDevice *pdev, Error **errp)
{
    ToyAccelPCIState *s = TOY_ACCEL_PCI(pdev);

    memory_region_init_io(&s->mmio, OBJECT(s), &toy_mmio_ops, s,
                          TYPE_TOY_ACCEL_PCI, TOY_MMIO_SIZE);

    pci_register_bar(pdev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);
}

static void toy_accel_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

    k->realize = toy_accel_pci_realize;
    k->vendor_id = 0x1b36;
    k->device_id = 0x1234;
    k->revision = 0x00;
    k->class_id = 0xff;

    dc->desc = "Toy Accelerator PCI Device";
}

static InterfaceInfo toy_accel_pci_interfaces[] = {
    { INTERFACE_CONVENTIONAL_PCI_DEVICE },
    { }
};

static const TypeInfo toy_accel_pci_info = {
    .name          = TYPE_TOY_ACCEL_PCI,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(ToyAccelPCIState),
    .class_init    = toy_accel_pci_class_init,
    .interfaces    = toy_accel_pci_interfaces,
};

static void toy_accel_pci_register_types(void)
{
    type_register_static(&toy_accel_pci_info);
}

type_init(toy_accel_pci_register_types);