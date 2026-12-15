/*
 * BrailleNote Apex display shift register on CSPI3 CS3.
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level QEMU directory.
 */
#include "qemu/osdep.h"
#include "chardev/char-fe.h"
#include "hw/core/qdev-properties-system.h"
#include "hw/ssi/ssi.h"
#include "qemu/module.h"

#define TYPE_EVEREST_BRAILLE "everest.braille"
OBJECT_DECLARE_SIMPLE_TYPE(EverestBrailleState, EVEREST_BRAILLE)

struct EverestBrailleState {
    SSIPeripheral parent_obj;
    CharFrontend chr;
    uint32_t words[8];
    unsigned count;
    uint8_t inverse[256];
};

/* Inverse of braille_display.dll's BT32 cell-to-FPGA wiring permutation. */
static uint8_t braille_fpga_byte(uint8_t cell)
{
    unsigned b = cell ^ 0xd2;
    unsigned r0 = (b & 0x87) | ((b & 0x40) >> 3);
    unsigned r2 = (b & 1) | ((b & 0xf8) << 1);
    unsigned r1 = (b & 0x10) | (r2 << 1);
    unsigned r3;

    r0 = (b & 4) | (r0 >> 2);
    r3 = (((b & 2) | (r1 << 1)) << 1) & 0xff;
    return (r3 | (r0 >> 1) | (b & 0x20)) & 0xff;
}

static uint32_t everest_braille_transfer(SSIPeripheral *dev, uint32_t value)
{
    EverestBrailleState *s = EVEREST_BRAILLE(dev);
    uint8_t cells[32];
    unsigned i;

    s->words[s->count++] = value;
    if (s->count != 8) {
        return 0;
    }
    s->count = 0;
    /* The FPGA receives word groups in the reverse order to the cells. */
    for (i = 0; i < 8; i++) {
        uint32_t word = s->words[7 - i];
        for (unsigned byte = 0; byte < 4; byte++) {
            cells[i * 4 + byte] = s->inverse[(word >> (8 * byte)) & 0xff];
        }
    }
    if (qemu_chr_fe_backend_open(&s->chr)) {
        qemu_chr_fe_write(&s->chr, cells, sizeof(cells));
    }
    return 0;
}

static void everest_braille_realize(SSIPeripheral *dev, Error **errp)
{
    EverestBrailleState *s = EVEREST_BRAILLE(dev);
    for (unsigned cell = 0; cell < 256; cell++) {
        s->inverse[braille_fpga_byte(cell)] = cell;
    }
}

static const Property everest_braille_properties[] = {
    DEFINE_PROP_CHR("chardev", EverestBrailleState, chr),
};

static void everest_braille_class_init(ObjectClass *klass, const void *data)
{
    SSIPeripheralClass *spc = SSI_PERIPHERAL_CLASS(klass);
    DeviceClass *dc = DEVICE_CLASS(klass);
    spc->transfer = everest_braille_transfer;
    spc->realize = everest_braille_realize;
    spc->cs_polarity = SSI_CS_LOW;
    device_class_set_props(dc, everest_braille_properties);
    dc->desc = "BrailleNote Apex display shift register";
}

static const TypeInfo everest_braille_info = {
    .name = TYPE_EVEREST_BRAILLE,
    .parent = TYPE_SSI_PERIPHERAL,
    .instance_size = sizeof(EverestBrailleState),
    .class_init = everest_braille_class_init,
};

static void everest_braille_register_types(void)
{
    type_register_static(&everest_braille_info);
}

type_init(everest_braille_register_types)
